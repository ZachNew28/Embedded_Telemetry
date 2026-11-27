# Version 2 — System Requirements

## Overview

Version 2 extends the STM32 Embedded Telemetry System into a multitasking embedded application using C++, FreeRTOS, and multiple sensors.

Hardware platform: STM32 NUCLEO-F446RE.

## Functional Requirements

| ID | Requirement |
|---|---|
| FR-01 | Acquire MPU-6050 accelerometer and gyroscope measurements at approximately 100 Hz. |
| FR-02 | Acquire BME280 temperature, humidity, and pressure measurements at approximately 2 Hz using SPI2. |
| FR-03 | Transmit telemetry over USART2 at approximately 20 Hz. |
| FR-04 | Use FreeRTOS tasks to separate sensor acquisition, telemetry, and system monitoring. |
| FR-05 | Implement reusable C++ interfaces for sensor operations. |
| FR-06 | Support MPU-6050 data-ready interrupt signaling. |
| FR-07 | Include timestamps, sequence numbers, and CRC protection in binary telemetry packets. |
| FR-08 | Detect and report sensor communication failures without unnecessarily stopping unrelated tasks. |
| FR-09 | Provide periodic runtime performance and health statistics. |
| FR-10 | Verify telemetry decoding and communication integrity using automated Python tests. |

## Timing Requirements

| Operation | Target |
|---|---|
| MPU-6050 acquisition | 100 Hz (10 ms nominal period) |
| BME280 acquisition | 2 Hz (500 ms nominal period) |
| UART telemetry | 20 Hz (50 ms nominal period) |
| Health monitoring | 1 Hz (1000 ms nominal period) |

## Verification Criteria

- IMU and UART average rates remain within 2% of their configured targets during a stable 60-second test.
- MPU-6050 measurements respond correctly to physical movement.
- BME280 temperature, pressure, and humidity produce plausible measurements.
- Normal operation produces no persistent I²C or SPI communication errors.
- Binary packets successfully pass CRC verification.
- Deliberately corrupted packets are rejected by the receiver.
- A disconnected sensor produces a detectable fault without indefinitely blocking the application.
- FreeRTOS stack usage and scheduling behavior are measured and documented.

## Hardware Constraints

- Preserve the existing STM32 NUCLEO-F446RE.
- Preserve MPU-6050 I²C1 connectivity on PB8 and PB9.
- Preserve USART2 communication through the ST-LINK virtual COM port.
- Use SPI2 for the BME280.
- Reserve PA10 for the MPU-6050 data-ready interrupt.
- Reserve SPI1 for the Version 3 W5500 Ethernet controller.

## Development Constraints

- Keep STM32CubeMX-generated C files compatible with code regeneration.
- Implement application-specific firmware in separate source files.
- Avoid unnecessary dynamic allocation in application code.
- Maintain a working Git history with testable development milestones.
- Retain a usable Version 1 release as a fallback.
