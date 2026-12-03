#include "telemetry_protocol.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>

int main()
{
    // Known sensor measurements
    const MPU6050_Sample sample = {
        1.0f, -2.0f, 0.5f,
        10.0f, -20.0f, 0.25f
    };

    // Independently calculated reference frame
    const std::array<uint8_t, 55> expected = {{
        0xA5, 0x5A, 0x01, 0x01, 0x37, 0x78, 0x56, 0x34,
        0x12, 0xD2, 0x04, 0x00, 0x00, 0x64, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00,
        0xC0, 0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x20,
        0x41, 0x00, 0x00, 0xA0, 0xC1, 0x00, 0x00, 0x80,
        0x3E, 0x03, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
        0x00, 0x05, 0x00, 0x00, 0x00, 0x21, 0x77
    }};

    std::array<uint8_t, TELEMETRY_FRAME_SIZE> output{};

    // Test 1: Verify frame length
    auto length = Telemetry_EncodeFrame(
        output.data(),
        output.size(),
        0x12345678U,
        1234U,
        100U,
        &sample,
        3U,
        4U,
        5U
    );

    assert(length == expected.size());

    std::cout << "PASS: Frame length\n";

    // Test 2: Verify every byte of the encoded frame
    assert(output == expected);

    std::cout
        << "PASS: Golden frame (serialization and CRC)\n";

    // Test 3: Reject null output pointer
    assert(Telemetry_EncodeFrame(
        nullptr,
        output.size(),
        0, 0, 0,
        &sample,
        0, 0, 0
    ) == 0);

    std::cout << "PASS: Null output rejection\n";

    // Prepare a known buffer state
    output.fill(0xCC);
    const auto untouched = output;

    // Test 4: Reject null sample pointer
    assert(Telemetry_EncodeFrame(
        output.data(),
        output.size(),
        0, 0, 0,
        nullptr,
        0, 0, 0
    ) == 0);

    assert(output == untouched);

    std::cout << "PASS: Null sample rejection\n";

    // Test 5: Reject insufficient buffer capacity
    assert(Telemetry_EncodeFrame(
        output.data(),
        output.size() - 1,
        0, 0, 0,
        &sample,
        0, 0, 0
    ) == 0);

    assert(output == untouched);

    std::cout
        << "PASS: Insufficient capacity rejection\n";

    // Test 6: Verify buffer boundary protection
    std::array<uint8_t, TELEMETRY_FRAME_SIZE + 2> guarded;

    guarded.fill(0xCC);

    length = Telemetry_EncodeFrame(
        guarded.data() + 1,
        TELEMETRY_FRAME_SIZE,
        0x12345678U,
        1234U,
        100U,
        &sample,
        3U,
        4U,
        5U
    );

    assert(length == TELEMETRY_FRAME_SIZE);

    assert(guarded.front() == 0xCC);
    assert(guarded.back() == 0xCC);

    assert(std::equal(
        expected.begin(),
        expected.end(),
        guarded.begin() + 1
    ));

    std::cout << "PASS: Buffer boundary protection\n";

    return 0;
}
