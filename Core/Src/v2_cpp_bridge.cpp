/*
 * v2_cpp_bridge.cpp
 *
 *  Created on: Nov 27, 2026
 *      Author: ZachNew28
 */

#include "v2_cpp_bridge.h"
#include <cstdint>

class SensorConverter
{
public:

	float accelerationToG(int16_t raw) const
	{
		return static_cast<float>(raw) / 16384.0f;
	}

	float gyroscopeToDps(int16_t raw) const
	{
		return static_cast<float>(raw) / 131.0f;
	}
};

extern "C" bool V2_CppSelfTest(void)
{
	SensorConverter converter;

	// Known inputs should produce exactly 1.0
	float accel = converter.accelerationToG(16384);
	float gyro = converter.gyroscopeToDps(131);

	return (accel > 0.99f && accel < 1.01f &&
			gyro > 0.99f && gyro < 1.01f);
}
