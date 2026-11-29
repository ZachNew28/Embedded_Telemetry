/*
 * telemetry_protocol.cpp
 *
 *  Created on: Nov 29, 2026
 *      Author: ZachNew28
 */

#include "telemetry_protocol.h"

#include <cstddef>
#include <cstring>
#include <limits>

static_assert(
    sizeof(float) == 4 &&
    std::numeric_limits<float>::is_iec559,
    "Protocol requires IEEE-754 32-bit floats"
);

namespace
{

// Store a 32-bit integer in little-endian order.
void writeU32(
    uint8_t *buffer,
    std::size_t &offset,
    uint32_t value)
{
    for (uint32_t i = 0; i < 4; i++)
    {
        buffer[offset++] =
            static_cast<uint8_t>(
                (value >> (8U * i)) & 0xFFU
            );
    }
}

// Store a float as its IEEE-754 bit representation.
void writeFloat(
    uint8_t *buffer,
    std::size_t &offset,
    float value)
{
    uint32_t bits = 0;

    std::memcpy(&bits, &value, sizeof(bits));

    writeU32(buffer, offset, bits);
}

// CRC-16/CCITT-FALSE
// Polynomial: 0x1021
// Initial value: 0xFFFF
uint16_t calculateCRC(
    const uint8_t *data,
    std::size_t length)
{
    uint16_t crc = 0xFFFFU;

    for (std::size_t i = 0; i < length; i++)
    {
        crc ^= static_cast<uint16_t>(
            static_cast<uint16_t>(data[i]) << 8
        );

        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (crc & 0x8000U)
            {
                crc = static_cast<uint16_t>(
                    (crc << 1) ^ 0x1021U
                );
            }
            else
            {
                crc = static_cast<uint16_t>(
                    crc << 1
                );
            }
        }
    }

    return crc;
}

} // namespace


extern "C" uint16_t Telemetry_EncodeFrame(
    uint8_t *output,
    uint16_t capacity,
    uint32_t sequence,
    uint32_t timestamp_ms,
    uint32_t sample_count,
    const MPU6050_Sample *sample,
    uint32_t i2c_errors,
    uint32_t deadline_misses,
    uint32_t health_flags)
{
    if (output == nullptr ||
        sample == nullptr ||
        capacity < TELEMETRY_FRAME_SIZE)
    {
        return 0;
    }

    std::size_t offset = 0;

    // Frame header
    output[offset++] = 0xA5;
    output[offset++] = 0x5A;
    output[offset++] = 1;  // Protocol version
    output[offset++] = 1;  // Message type: IMU
    output[offset++] = TELEMETRY_FRAME_SIZE;

    // Packet identifiers and timing
    writeU32(output, offset, sequence);
    writeU32(output, offset, timestamp_ms);
    writeU32(output, offset, sample_count);

    // Six sensor measurements
    writeFloat(output, offset, sample->accel_x_g);
    writeFloat(output, offset, sample->accel_y_g);
    writeFloat(output, offset, sample->accel_z_g);

    writeFloat(output, offset, sample->gyro_x_dps);
    writeFloat(output, offset, sample->gyro_y_dps);
    writeFloat(output, offset, sample->gyro_z_dps);

    // Health statistics
    writeU32(output, offset, i2c_errors);
    writeU32(output, offset, deadline_misses);
    writeU32(output, offset, health_flags);

    // CRC covers all previous bytes, including header.
    uint16_t crc = calculateCRC(output, offset);

    // Append CRC in little-endian order.
    output[offset++] =
        static_cast<uint8_t>(crc & 0xFFU);

    output[offset++] =
        static_cast<uint8_t>((crc >> 8) & 0xFFU);

    return static_cast<uint16_t>(offset);
}
