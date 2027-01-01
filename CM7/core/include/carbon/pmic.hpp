/**
 ******************************************************************************
 * @file           pmic.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          PMIC initilization for the Portenta H7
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

#include<carbon/i2c.hpp>

#ifdef __cplusplus
extern "C" {
#endif

HAL_StatusTypeDef pmic_init(void);

#ifdef __cplusplus
}
#endif