/**
 ******************************************************************************
 * @file           usb_phy_init.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          reset usb phy for PORTENTA H7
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

void usb_phy_init(void);

void usb_phy_reset(void);

#ifdef __cplusplus
}
#endif
