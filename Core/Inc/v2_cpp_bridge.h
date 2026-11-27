#ifndef INC_V2_CPP_BRIDGE_H
#define INC_V2_CPP_BRIDGE_H

#include <stdbool.h>
#include "stm32f4xx_hal.h"
#include "mpu6050.h"

#ifdef __cplusplus
extern "C" {
#endif

// C++ conversion test
bool V2_CppSelfTest(void);

HAL_StatusTypeDef V2_MPU_Init(
		I2C_HandleTypeDef* i2c
);

HAL_StatusTypeDef V2_MPU_Read(
		MPU6050_Sample* sample
);

#ifdef __cplusplus
}
#endif

#endif /* INC_V2_CPP_BRIDGE_H */
