/*
 * bme280_cpp.hpp
 *
 *  Created on: Dec 2, 2026
 *      Author: ZachNew28
 */

#ifndef INC_BME280_CPP_HPP_
#define INC_BME280_CPP_HPP_

#include "stm32f4xx_hal.h"
#include <stdint.h>

class Bme280
{
public:
	HAL_StatusTypeDef probe(
			SPI_HandleTypeDef* spi,
			GPIO_TypeDef* csPorrt,
			uint16_t csPin,
			uint8_t* chipId
	);

private:
	void select();
	void deselect();

	HAL_StatusTypeDef readRegisters(
			uint8_t reg,
			uint8_t* data,
			uint16_t length
	);

	HAL_StatusTypeDef writeRegister(
			uint8_t reg,
			uint8_t value
	);

	SPI_HandleTypeDef* spi_ = nullptr;

	GPIO_TypeDef* csPort_ = nullptr;

	uint16_t csPin_ = 0;
};

#endif /* INC_BME280_CPP_HPP_ */
