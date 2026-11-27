/*
 * mpu6050_cpp.cpp
 *
 *  Created on: Nov 27, 2026
 *      Author: ZachNew28
 */

#include "mpu6050_cpp.hpp"

// MPU-6050 I2C address for STM32 HAL
#define MPU6050_ADDR      (0x68U << 1)

// Register addresses
#define REG_SMPLRT_DIV    0x19
#define REG_CONFIG        0x1A
#define REG_GYRO_CONFIG   0x1B
#define REG_ACCEL_CONFIG  0x1C
#define REG_ACCEL_XOUT_H  0x3B
#define REG_PWR_MGMT_1    0x6B
#define REG_WHO_AM_I      0x75

// Sensor sensitivity factors
#define ACCEL_SCALE       16384.0f
#define GYRO_SCALE        131.0f

HAL_StatusTypeDef Mpu6050::writeRegister(
		uint8_t reg,
		uint8_t value)
{
	if (i2c_ == nullptr)
	{
		return HAL_ERROR;
	}

	return HAL_I2C_Mem_Write(
			i2c_,
			MPU6050_ADDR,
			reg,
			I2C_MEMADD_SIZE_8BIT,
			&value,
			1,
			100
	);
}

HAL_StatusTypeDef Mpu6050::initialize(
		I2C_HandleTypeDef* i2c)
{
	if (i2c == nullptr)
	{
		return HAL_ERROR;
	}

	i2c_ = i2c;
	initialized_ = false;

	uint8_t device_id = 0;

	// Verify sensor identity
	HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
			i2c_,
			MPU6050_ADDR,
			REG_WHO_AM_I,
			I2C_MEMADD_SIZE_8BIT,
			&device_id,
			1,
			100
	);

	if (status != HAL_OK) {
		return status;
	}

	if (device_id != 0x68) {
		return HAL_ERROR;
	}

	// Wake sensor and select gyro PLL clock
	status = writeRegister(REG_PWR_MGMT_1, 0x01);
	if (status != HAL_OK) {
		return status;
	}

	HAL_Delay(100);

	// Configure digital low-pass filter
	status = writeRegister(REG_CONFIG, 0x03);
	if (status != HAL_OK)
	{
		return status;
	}

	// 100 Hz internal sample rate
	status = writeRegister(REG_SMPLRT_DIV, 9);
	if (status != HAL_OK)
	{
		return status;
	}

	// Gyroscope: +/- 250 degrees/second
	status = writeRegister(REG_GYRO_CONFIG, 0x00);
	if (status != HAL_OK)
	{
		return status;
	}

	// Accelerometer: +/- 2 g
	status = writeRegister(REG_ACCEL_CONFIG, 0x00);
	if (status != HAL_OK)
	{
		return status;
	}

	initialized_ = true;

	return HAL_OK;
}

HAL_StatusTypeDef Mpu6050::readSample(
		MPU6050_Sample* sample)
{
	if (!initialized_ || sample == nullptr)
	{
		return HAL_ERROR;
	}

	uint8_t data[14];

	HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
			i2c_,
			MPU6050_ADDR,
			REG_ACCEL_XOUT_H,
			I2C_MEMADD_SIZE_8BIT,
			data,
			sizeof(data),
			100
	);

	if (status != HAL_OK)
	{
		return status;
	}

	// Combine high and low bytes
	int16_t ax = static_cast<int16_t>(
			(static_cast<uint16_t>(data[0]) << 8) | data[1]
	);
	int16_t ay = static_cast<int16_t>(
			(static_cast<uint16_t>(data[2]) << 8) | data[3]
	);
	int16_t az = static_cast<int16_t>(
			(static_cast<uint16_t>(data[4]) << 8) | data[5]
	);

	// Bytes 6-7 contain temperature so we skip to 8
	int16_t gx = static_cast<int16_t>(
			(static_cast<uint16_t>(data[8]) << 8) | data[9]
	);
	int16_t gy = static_cast<int16_t>(
			(static_cast<uint16_t>(data[10]) << 8) | data[11]
	);
	int16_t gz = static_cast<int16_t>(
			(static_cast<uint16_t>(data[12]) << 8) | data[13]
	);

	// Convert into physical units
	sample->accel_x_g = ax / ACCEL_SCALE;
	sample->accel_y_g = ay / ACCEL_SCALE;
	sample->accel_z_g = az / ACCEL_SCALE;

	sample->gyro_x_dps = gx / GYRO_SCALE;
	sample->gyro_y_dps = gy / GYRO_SCALE;
	sample->gyro_z_dps = gz / GYRO_SCALE;

	return HAL_OK;
}
