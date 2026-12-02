/*
 * bme280_cpp.cpp
 *
 *  Created on: Dec 2, 2026
 *      Author: ZachNew28
 */

#include "bme280_cpp.hpp"

#define REG_CHIP_ID      0xD0U   // BME280 identification register
#define BME280_CHIP_ID   0x60U   // Expected BME280 identification value
#define SPI_READ_MASK    0x80U
#define SPI_WRITE_MASK   0x7FU
#define SPI_TIMEOUT_MS   10U
#define MAX_READ_LENGTH  32U

void Bme280::select()
{
	HAL_GPIO_WritePin(
			csPort_,
			csPin_,
			GPIO_PIN_RESET
	);
}

void Bme280::deselect()
{
	HAL_GPIO_WritePin(
			csPort_,
			csPin_,
			GPIO_PIN_SET
	);
}

HAL_StatusTypeDef Bme280::readRegisters(
		uint8_t reg,
		uint8_t* data,
		uint16_t length)
{
	if (spi_ == nullptr ||
		csPort_ == nullptr ||
		data == nullptr ||
		length == 0 ||
		length > MAX_READ_LENGTH)
	{
		return HAL_ERROR;
	}

	uint8_t tx[MAX_READ_LENGTH + 1] = {0};
	uint8_t rx [MAX_READ_LENGTH + 1] = {0};

	// Set the read bit in the command byte
	tx[0] = reg | SPI_READ_MASK;

	// Begin SPI transaction
	select();

	HAL_StatusTypeDef status =
			HAL_SPI_TransmitReceive(
					spi_,
					tx,
					rx,
					length + 1,
					SPI_TIMEOUT_MS
			);

	// Always release chip select
	deselect();

	if (status != HAL_OK)
	{
		return status;
	}

	// Discard the byte received during the command
	for (uint16_t i = 0; i < length; i++)
	{
		data[i] = rx[i + 1];
	}

	return HAL_OK;
}

HAL_StatusTypeDef Bme280::writeRegister(
		uint8_t reg,
		uint8_t value)
{
	if (spi_ == nullptr ||
		csPort_ == nullptr)
	{
		return HAL_ERROR;
	}

	uint8_t tx[2] =
	{
			static_cast<uint8_t>(
				reg & SPI_WRITE_MASK
			),
			value
	};

	uint8_t rx[2] = {0};

	select();

	HAL_StatusTypeDef status =
			HAL_SPI_TransmitReceive(
					spi_,
					tx,
					rx,
					sizeof(tx),
					SPI_TIMEOUT_MS
			);

	deselect();

	return status;
}

HAL_StatusTypeDef Bme280::probe(
		SPI_HandleTypeDef* spi,
		GPIO_TypeDef* csPort,
		uint16_t csPin,
		uint8_t* chipId)
{
	if (spi == nullptr ||
		csPort == nullptr ||
		csPin == 0 ||
		chipId == nullptr)
	{
		return HAL_ERROR;
	}

	spi_ = spi;
	csPort_ = csPort;
	csPin_ = csPin;

	*chipId = 0;

	// Ensure the sensor is initially deselected
	deselect();

	HAL_StatusTypeDef status =
			readRegisters(
				REG_CHIP_ID,
				chipId,
				1
			);

	if (status != HAL_OK)
	{
		return status;
	}

	if (*chipId != BME280_CHIP_ID)
	{
		return HAL_ERROR;
	}

	return HAL_OK;
}
