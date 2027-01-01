/**
 ******************************************************************************
 * @file           i2c.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          I2C driver driver
 ******************************************************************************
 * @attention
 * Copyright (c) 2022-2027 Michele Viti.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#pragma once

#include <stm32h7xx_hal.h>

#ifdef __cplusplus
extern "C" {
#endif

HAL_StatusTypeDef i2c1_init(void);

HAL_StatusTypeDef i2c1_write(uint16_t devAddress, uint8_t *pData, uint16_t size);

#ifdef __cplusplus
}
#endif