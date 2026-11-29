
import argparse
import struct

SYNC = b"\xA5\x5A"
FRAME_SIZE = 55

# Little-endian:
# 3 unsigned integers
# 6 floats
# 3 unsigned integers
PAYLOAD = struct.Struct("<III6fIII")

assert PAYLOAD.size == 48


def crc16(data):
    """CRC-16/CCITT-FALSE."""
    crc = 0xFFFF

    for byte in data:
        crc ^= byte << 8

        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF

    return crc


def decode_frame(frame):
    """Decode one validated 55-byte frame."""
    if len(frame) != FRAME_SIZE:
        return None

    if frame[:2] != SYNC:
        return None

    if frame[2:5] != bytes([1, 1, FRAME_SIZE]):
        return None

    expected_crc = struct.unpack_from("<H", frame, 53)[0]

    if crc16(frame[:53]) != expected_crc:
        return None

    values = PAYLOAD.unpack_from(frame, 5)

    return {
        "sequence": values[0],
        "timestamp_ms": values[1],
        "sample_count": values[2],
        "accel": values[3:6],
        "gyro": values[6:9],
        "i2c_errors": values[9],
        "deadline_misses": values[10],
        "health_flags": values[11],
    }


def extract_frames(buffer):
    """Find valid frames in a stream of arbitrary bytes."""
    while True:
        start = buffer.find(SYNC)

        if start < 0:
            # Preserve a possible partial sync marker.
            if buffer[-1:] == SYNC[:1]:
                buffer[:] = SYNC[:1]
            else:
                buffer.clear()
            return

        if start > 0:
            del buffer[:start]

        if len(buffer) < FRAME_SIZE:
            return

        candidate = bytes(buffer[:FRAME_SIZE])
        packet = decode_frame(candidate)

        if packet is None:
            # Invalid frame: shift one byte and resynchronize.
            del buffer[:1]
            continue

        del buffer[:FRAME_SIZE]
        yield packet


def self_test():
    """Verify CRC, decoding, corruption detection and sync."""
    assert crc16(b"123456789") == 0x29B1

    payload = PAYLOAD.pack(
        7,       # Sequence
        1234,    # Timestamp
        100,     # IMU sample count
        0.0, 0.0, 1.0,   # Acceleration
        0.0, 0.0, 0.0,   # Gyroscope
        0, 0, 0         # Health counters and flags
    )

    frame = bytearray(
        SYNC + bytes([1, 1, FRAME_SIZE]) + payload
    )

    frame += struct.pack("<H", crc16(frame))

    assert len(frame) == FRAME_SIZE
    assert decode_frame(frame)["sequence"] == 7

    # Corrupt one byte. CRC should reject the packet.
    corrupted = bytearray(frame)
    corrupted[20] ^= 0x01

    assert decode_frame(corrupted) is None

    # Confirm recovery after unrelated bytes and corruption.
    stream = bytearray(
        b"STARTUP\r\n" + corrupted + frame
    )

    recovered = list(extract_frames(stream))

    assert len(recovered) == 1
    assert recovered[0]["sequence"] == 7

    print("PASS: CRC test vector")
    print("PASS: Packet decoding")
    print("PASS: Corruption detection")
    print("PASS: Stream resynchronization")


def receive(port):
    import serial

    buffer = bytearray()
    previous_sequence = None

    print(f"Listening on {port} at 115200 baud")
    print("Press Ctrl+C to stop.\n")

    with serial.Serial(
        port=port,
        baudrate=115200,
        timeout=0.2
    ) as connection:

        while True:
            chunk = connection.read(128)

            if not chunk:
                continue

            buffer.extend(chunk)

            for packet in extract_frames(buffer):
                sequence = packet["sequence"]

                if previous_sequence is not None:
                    expected = (
                        previous_sequence + 1
                    ) & 0xFFFFFFFF

                    if sequence != expected:
                        gap = (
                            sequence - expected
                        ) & 0xFFFFFFFF

                        if gap <= 1000:
                            print(
                                f"WARNING: {gap} missing packet(s)"
                            )
                        else:
                            print(
                                "NOTICE: Sequence reset or jump"
                            )

                previous_sequence = sequence

                ax, ay, az = packet["accel"]
                gx, gy, gz = packet["gyro"]

                print(
                    f"Seq={sequence:6d} "
                    f"Time={packet['timestamp_ms']:8d} ms "
                    f"Samples={packet['sample_count']:6d} "
                    f"Accel=({ax:.3f},{ay:.3f},{az:.3f}) g "
                    f"Gyro=({gx:.2f},{gy:.2f},{gz:.2f}) dps "
                    f"Health={packet['health_flags']} "
                    f"I2C={packet['i2c_errors']} "
                    f"Misses={packet['deadline_misses']}"
                )


def main():
    parser = argparse.ArgumentParser()

    parser.add_argument("--port", default="COM3")
    parser.add_argument(
        "--self-test",
        action="store_true"
    )

    args = parser.parse_args()

    if args.self_test:
        self_test()
    else:
        try:
            receive(args.port)
        except KeyboardInterrupt:
            print("\nReceiver stopped.")


if __name__ == "__main__":
    main()
