/**
 ******************************************************************************
 * @file           i2c.c
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          I2C driver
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

#include <carbon/error.hpp>
#include <carbon/i2c.hpp>

#include <stm32h7xx_hal.h>

#ifdef __cplusplus
extern "C" {
#endif

I2C_HandleTypeDef hi2c1;

HAL_StatusTypeDef i2c1_write(uint16_t devAddress, uint8_t *pData,
                             uint16_t size) {
    return HAL_I2C_Master_Transmit(&hi2c1, devAddress, pData, size, 0xFFFF);
}

HAL_StatusTypeDef i2c1_init(void) {
    hi2c1.Instance = I2C1;
    hi2c1.Init.Timing = 0x10C0ECFF;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    auto halRet = HAL_I2C_Init(&hi2c1);
    if (halRet != HAL_OK) {
        return halRet;
    }

    /** Configure Analogue filter
     */
    halRet = HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE);
    if (halRet != HAL_OK) {
        return halRet;
    }

    /** Configure Digital filter
     */
    halRet = HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0);
    if (halRet != HAL_OK) {
        return halRet;
    }

    return HAL_OK;
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c) {
    GPIO_InitTypeDef GPIO_InitStruct;

    __HAL_RCC_GPIOB_CLK_ENABLE();

    if (hi2c->Instance == I2C1) {
        /** I2C1 GPIO Configuration - PMIC I2C1 (internal bus)
         * PB7     ------> I2C1_SDA
         * PB6     ------> I2C1_SCL
         */

        __HAL_RCC_GPIOB_CLK_ENABLE();

        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
        GPIO_InitStruct.Pull = GPIO_PULLUP; // GPIO_NOPULL - does not hurt to
                                            // use internal pull-up in parallel
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        /* Peripheral clock enable */
        __HAL_RCC_I2C1_CLK_ENABLE();
    }
    if (hi2c->Instance == I2C3) {
        /** I2C3 GPIO Configuration - user I2C - "Wire"
         * PH8     ------> I2C3_SDA
         * PH7     ------> I2C3_SCL
         */

        __HAL_RCC_GPIOH_CLK_ENABLE();

        GPIO_InitStruct.Pin = GPIO_PIN_7 | GPIO_PIN_8;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
        GPIO_InitStruct.Pull = GPIO_PULLUP; // GPIO_NOPULL - does not hurt to
                                            // use internal pull-up in parallel
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF4_I2C3;
        HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);

        /* Peripheral clock enable */
        __HAL_RCC_I2C3_CLK_ENABLE();
    }
}

#ifdef __cplusplus
}
#endif