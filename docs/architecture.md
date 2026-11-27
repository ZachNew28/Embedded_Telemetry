# Version 2 — Firmware Architecture

## System Overview

The STM32F446RE executes a FreeRTOS-based application with separate sensor, telemetry, and monitoring tasks.

STM32CubeMX-generated C code remains responsible for low-level hardware initialization. Application-specific C++ components provide sensor abstractions and higher-level behavior.

## Planned Tasks

| Task | Priority | Frequency | Responsibility |
|---|---|---|---|
| IMU Task | High | ~100 Hz | Acquire MPU-6050 measurements |
| Telemetry Task | Normal | 20 Hz | Encode and transmit sensor data |
| Environment Task | Low | 2 Hz | Acquire BME280 measurements |
| Health Task | Low | 1 Hz | Monitor faults, task activity, and performance |

Priorities are initial design choices and will be evaluated during testing.

## Communication

- The IMU Task publishes its latest successful measurement.
- The Environment Task publishes its latest successful measurement.
- The Telemetry Task reads the latest available sensor snapshots and transmits a combined packet.
- The Health Task monitors sensor health, communication errors, and runtime counters.
- Shared sensor data must be protected against concurrent access.
- Only the Telemetry Task owns normal UART transmission.

We will initially use periodic scheduling, then introduce an interrupt-driven notification for the MPU-6050.

## Binary Protocol

The telemetry packet will include:

- Protocol version
- Sequence number
- Timestamp
- Sensor measurements
- Sensor health/status flags
- CRC for data integrity

The precise byte layout, encoding, endianness, and CRC specification will be defined before implementation.

## Software Architecture

- STM32 HAL: Peripheral drivers and hardware initialization
- C++ Sensor Drivers: MPU-6050 and BME280 interfaces
- FreeRTOS: Task scheduling and synchronization
- Telemetry Encoder: Structured binary packet construction
- UART Transport: Communication with the Windows host
- Python Verification Tools: Packet parsing, validation, and performance tests

## Future Extension

Version 3 will add the W5500 Ethernet controller on SPI1, enabling UDP transmission without requiring major changes to the sensor acquisition architecture.
