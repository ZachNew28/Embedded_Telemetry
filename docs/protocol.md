# Embedded Telemetry System — Binary Protocol

**Protocol version:** 1  
**Project milestone:** Version 2.8  
**Transport:** STM32F446RE USART2 → ST-LINK Virtual COM Port → Windows host  
**UART settings:** 115200 baud, 8 data bits, no parity, 1 stop bit (8N1), no flow control  
**Nominal transmission rate:** 20 frames/second (50 ms period)

## 1. Overview

This document specifies the fixed-length binary telemetry format emitted by the STM32 firmware and decoded by `tools/telemetry_receiver.py`.

Each frame contains six MPU-6050 measurements, acquisition timing and counters, and system-health information. A synchronization marker identifies candidate frame boundaries; a CRC-16 validates frame integrity. A sequence number allows the receiver to identify gaps in the accepted frame sequence.

**Wire-format rules:**

- All multibyte integers are **little-endian**.
- Sensor measurements are **IEEE-754 binary32** (`float`, 4 bytes each), serialized little-endian.
- Every version 1 telemetry frame is **exactly 55 bytes**.
- Frame indices and byte offsets are **zero-based**.
- Sequence, timestamp, and counters are unsigned 32-bit values and wrap modulo 2³².
- The protocol defines the byte stream independently of C/C++ structure packing or padding.

## 2. Frame layout

| Byte offset | Size (bytes) | Field | Type / value | Description |
|---|---:|---|---|---|
| 0–1 | 2 | Sync | `A5 5A` | Frame synchronization marker |
| 2 | 1 | Protocol version | `0x01` | Wire-format version |
| 3 | 1 | Message type | `0x01` | IMU telemetry |
| 4 | 1 | Frame length | `0x37` (55) | Total frame size, including CRC |
| 5–8 | 4 | Sequence | `uint32` | Incremented on every scheduled transmit attempt |
| 9–12 | 4 | Timestamp | `uint32` | FreeRTOS tick at the most recent successful IMU sample; interpreted as milliseconds at a 1 kHz tick |
| 13–16 | 4 | IMU sample count | `uint32` | Cumulative count of successful MPU-6050 reads |
| 17–20 | 4 | Accelerometer X | `float32` | Acceleration in g |
| 21–24 | 4 | Accelerometer Y | `float32` | Acceleration in g |
| 25–28 | 4 | Accelerometer Z | `float32` | Acceleration in g |
| 29–32 | 4 | Gyroscope X | `float32` | Angular rate in degrees/second |
| 33–36 | 4 | Gyroscope Y | `float32` | Angular rate in degrees/second |
| 37–40 | 4 | Gyroscope Z | `float32` | Angular rate in degrees/second |
| 41–44 | 4 | I²C errors | `uint32` | Cumulative MPU-6050 I²C read errors |
| 45–48 | 4 | Deadline misses | `uint32` | Cumulative IMU task scheduling deadline misses |
| 49–52 | 4 | Health flags | `uint32` | Bitmask of current health assessment |
| 53–54 | 2 | CRC-16 | `uint16` | CRC of bytes **0 through 52**, stored little-endian |

**Total:** 5-byte header + 48-byte payload + 2-byte CRC = **55 bytes**.

### Header and payload summary

```text
Offset    0      2   3   4    5        9         13       17           41          53
          |------|---|---|----|--------|---------|--------|------------|-----------|---|
Field     SYNC   VER TYP LEN  SEQUENCE TIMESTAMP COUNT    SIX FLOATS   HEALTH INFO CRC
Bytes       2     1   1   1      4         4        4       24           12         2
```

## 3. Field semantics

### Sequence number

- The telemetry task increments the `uint32` sequence counter **on each scheduled attempt**, even if a frame is not sent because there is no valid sample or the snapshot cannot be acquired.
- A normal successful stream increments by one per frame (modulo 2³²).
- Missing sequence numbers indicate that one or more scheduled frames were not accepted by the receiver; the gap alone does **not** determine whether the cause was a skipped transmit, UART error, physical data loss, or corrupted frame.
- The host's first received sequence number need not be zero; the receiver may connect after the board starts.

### Timestamp

- Represents `imu_last_success_tick`, the FreeRTOS tick value recorded after the most recent successful acquisition.
- At the configured **1,000 Hz** kernel tick, one tick corresponds nominally to **1 ms since kernel start**.
- It is **not** a Unix timestamp, wall-clock time, or the time of UART transmission.
- If acquisition stops but old data remains valid, the timestamp can stop advancing even while telemetry frames continue. This is useful for detecting stale sensor readings.
- The counter wraps modulo 2³² (about 49.7 days at 1 ms/tick).

### MPU-6050 measurements

The six values represent the latest successfully acquired readings in this order:

`accel_x_g, accel_y_g, accel_z_g, gyro_x_dps, gyro_y_dps, gyro_z_dps`

The firmware converts raw MPU-6050 readings using the configured ranges:

- Accelerometer: ±2 g, conversion **raw / 16384.0**.
- Gyroscope: ±250 degrees/second, conversion **raw / 131.0**.

Sensor offset calibration is not currently applied; measurements may contain bias and noise.

### Status and diagnostics

`i2c_errors` and `deadline_misses` are cumulative counters, not counts per frame. `health_flags` is the latest assessment published by the 1 Hz health-monitoring task, so it can lag behind a newly occurring fault by up to approximately one reporting interval plus scheduling delays.

| Bit | Mask | Name | Interpretation when set |
|---|---|---|---|
| 0 | `0x00000001` | `HEALTH_NO_SAMPLE` | No successful IMU sample has been marked valid |
| 1 | `0x00000002` | `HEALTH_IMU_STALE` | Most recent valid sample was older than 100 ms at health-check time |
| 2 | `0x00000004` | `HEALTH_I2C_ERROR` | At least one new I²C error was observed since the preceding health check |
| 3 | `0x00000008` | `HEALTH_MISSED_DEADLINE` | At least one new IMU deadline miss was observed since the preceding health check |
| 4–31 | — | Reserved | Must be treated as unknown/reserved in version 1 |

A status of `0` means none of the currently defined fault conditions were detected at the last health check. Flags can be combined by bitwise OR; for example, `0x06` means `HEALTH_IMU_STALE` and `HEALTH_I2C_ERROR` are both set.

The error/deadline bits are based on **new changes since the previous health assessment**, so they can clear on a later healthy interval even though the cumulative counters remain nonzero.

## 4. CRC-16 specification

The CRC variant is **CRC-16/CCITT-FALSE**:

| Parameter | Value |
|---|---|
| Width | 16 bits |
| Polynomial | `0x1021` |
| Initial register | `0xFFFF` |
| Input reflected (`RefIn`) | False |
| Output reflected (`RefOut`) | False |
| Final XOR (`XorOut`) | `0x0000` |
| Test input | ASCII `123456789` |
| Expected test CRC | `0x29B1` |

Compute the CRC over frame bytes **0–52 inclusive** (53 bytes). Append the resulting 16-bit value in **little-endian** at offsets 53–54 (least-significant byte first).

The CRC detects accidental transmission corruption; it is **not** cryptographic authentication and provides no protection against deliberate packet forgery.

Reference implementation in Python:

```python
def crc16_ccitt_false(data: bytes) -> int:
    crc = 0xFFFF
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc

assert crc16_ccitt_false(b"123456789") == 0x29B1
```

## 5. Decoder and synchronization behavior

The host treats UART as a **continuous byte stream**, not a stream of pre-separated 55-byte messages. Serial reads may return partial frames, multiple frames, or unrelated startup text.

Recommended receive algorithm (implemented in `tools/telemetry_receiver.py`):

1. Accumulate incoming bytes in a buffer.
2. Search for the two-byte sync sequence `A5 5A`. Discard bytes preceding it.
3. Wait until at least **55 bytes** are available, while preserving a trailing `A5` that could be the first byte of a split sync sequence.
4. Check protocol version (`1`), message type (`1`), and frame length (`55`).
5. Calculate CRC-16 over bytes 0–52 and compare with the little-endian CRC at bytes 53–54.
6. If invalid, discard **one byte** and search again to resynchronize.
7. If valid, decode the fields, consume exactly **55 bytes**, and continue processing buffered data.
8. Compare the new sequence with `(previous_sequence + 1) & 0xFFFFFFFF` to identify gaps or resets.

Python's unpacking format for the 48-byte payload beginning at offset **5** is:

```python
import struct

PAYLOAD = struct.Struct("<III6fIII")
assert PAYLOAD.size == 48

sequence, timestamp_ms, sample_count, ax, ay, az, gx, gy, gz, \
    i2c_errors, deadline_misses, health_flags = PAYLOAD.unpack_from(frame, 5)
```

## 6. Throughput

At the planned 20 Hz telemetry rate:

- Payload on the UART line: **55 bytes/frame × 20 frames/s = 1,100 bytes/s**.
- With 8N1 serial framing (10 bits per byte): **11,000 bits/s**.
- Approximate line utilization at 115200 baud: **9.55%**.
- Approximate transmission time for one 55-byte frame: **4.77 ms**.

These numbers exclude any startup diagnostics or other text sent over the port and do not account for operating-system receive latency. The 20 Hz rate is a target; observed jitter and loss should be measured.

## 7. Current firmware behavior and limitations

- The firmware uses a blocking `HAL_UART_Transmit()` call from the **Telemetry Task**. Its return status is not currently included in the transmitted frame.
- Only a previously acquired valid sample is encoded and sent. Until the first valid sample is available, scheduled attempts may transmit nothing, but still advance the sequence counter.
- The sensor snapshot is copied while holding the existing `imuMutexHandle`; encoding and UART transmission take place **after** releasing the mutex.
- The firmware still emits text startup messages **before** binary telemetry starts. The receiver discards unrelated bytes while searching for frames. Avoid mixing arbitrary text into the binary stream after startup.
- This format currently carries only **MPU-6050** telemetry. Version 2 environmental measurements from the BME280 will require a separately specified extension or new message type/version.
- The sync marker may appear inside the payload. The parser therefore validates version/type/length/CRC and resynchronizes byte-by-byte after invalid candidates.
- A valid CRC does not guarantee physical plausibility, data freshness, or that every frame reached the receiver.
- The protocol provides no encryption, authentication, or retransmission.

## 8. Verification procedure

### Receiver self-test (no hardware required)

From the repository root:

```powershell
py tools\telemetry_receiver.py --self-test
```

Expected checks:

- Standard CRC vector produces `0x29B1`.
- Known binary frame decodes correctly.
- Deliberately corrupted frame is rejected.
- Stream parser resynchronizes and recovers the next valid frame.

### Live serial test

1. Program and run the STM32 firmware.
2. Close Tera Term or any application already using COM3.
3. Run:

   ```powershell
   py -m pip install pyserial
   py tools\telemetry_receiver.py --port COM3
   ```

4. Confirm that valid frames are decoded continuously.
5. Check that sequence values usually increase by 1, acquisition timestamps by about 50 ms, and successful IMU sample counts by about 5 per frame.
6. Move or rotate the MPU-6050 and confirm decoded values respond to movement.
7. Under normal conditions, expect `health_flags = 0`, no new I²C errors, and no new deadline misses.

**Evidence to retain:** Python self-test output, a short live receiver log, and a note documenting any observed sequence gaps, stale samples, CRC failures, or scheduler overruns.

## 9. Versioning policy

Protocol version `1`, message type `1`, and frame length `55` together define this wire format. A receiver should reject unknown versions, message types, or unsupported lengths instead of interpreting them using an incompatible layout. Future changes must be documented before release; compatibility should be explicitly tested across firmware and receiver implementations.

---

**Implementation references:** `Core/Inc/telemetry_protocol.h`, `Core/Src/telemetry_protocol.cpp`, `Core/Src/main.c`, and `tools/telemetry_receiver.py`.
