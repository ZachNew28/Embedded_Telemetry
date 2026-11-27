/*
 * v2_cpp_bridge.cpp
 *
 *  Created on: Nov 27, 2026
 *      Author: ZachNew28
 */

#include "v2_cpp_bridge.h"
#include "mpu6050_cpp.hpp"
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

// One reusable driver instance
static Mpu6050 imu;

extern "C" HAL_StatusTypeDef V2_MPU_Init(
		I2C_HandleTypeDef* i2c)
{
	return imu.initialize(i2c);
}

extern "C" HAL_StatusTypeDef V2_MPU_Read(
		MPU6050_Sample* sample)
{
	return imu.readSample(sample);
}
