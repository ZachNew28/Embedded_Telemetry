/*
 * mpu6050_cpp.hpp
 *
 *  Created on: Nov 27, 2026
 *      Author: ZachNew28
 */

#ifndef INC_MPU6050_CPP_HPP_
#define INC_MPU6050_CPP_HPP_

#include "stm32f4xx_hal.h"
#include "mpu6050.h"

class Mpu6050
{
public:
	// Initialize sensor and configure registers
	HAL_StatusTypeDef initialize(I2C_HandleTypeDef* i2c);

	HAL_StatusTypeDef readSample(MPU6050_Sample* sample);

	bool initialized() const
	{
		return initialized_;
	}

private:
	HAL_StatusTypeDef writeRegister(uint8_t reg, uint8_t value);

	I2C_HandleTypeDef* i2c_ = nullptr;
	bool initialized_ = false;
};

#endif /* INC_MPU6050_CPP_HPP_ */
