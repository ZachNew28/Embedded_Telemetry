/*
 * telemetry_protocol.h
 *
 *  Created on: Nov 29, 2026
 *      Author: ZachNew28
 */

#ifndef INC_TELEMETRY_PROTOCOL_H_
#define INC_TELEMETRY_PROTOCOL_H_

#include <stdint.h>
#include "mpu6050.h"

#define TELEMETRY_FRAME_SIZE 55U

#ifdef __cplusplus
extern "C" {
#endif

// Encode one complete binary telemetry frame
// Returns the frame length, or 0 on failure
uint16_t Telemetry_EncodeFrame(
		uint8_t *output,
		uint16_t capacity,
		uint32_t sequence,
		uint32_t timestamp_ms,
		uint32_t sample_count,
		const MPU6050_Sample *sample,
		uint32_t i2c_errors,
		uint32_t deadline_misses,
		uint32_t health_flags
);

#ifdef __cplusplus
}
#endif

#endif /* INC_TELEMETRY_PROTOCOL_H_ */
