/**
 ******************************************************************************
 * @file           pmic.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          PMIC initilization for the Portenta H7
 ******************************************************************************
 * @attention
 * Copyright (c) 2022 Michele Viti.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#include <carbon/pmic.hpp>

#ifdef __cplusplus
extern "C" {
#endif

#define pmic_init_write_to_i2c(x, y, z)                                        \
    res = i2c1_write(x, y, z);                                                 \
    if (res != HAL_OK)                                                         \
        return res;

HAL_StatusTypeDef pmic_init(void) {
    __HAL_RCC_GPIOJ_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct{};

    /* drive STANDBY low to enable = RUN mode*/
    HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_0, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOJ, &GPIO_InitStruct);

    /* USB RESETB signal */
    HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_4, GPIO_PIN_SET);
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOJ, &GPIO_InitStruct);

    uint8_t data[2];
    HAL_StatusTypeDef res;

    // LDO2 to 1.8V
    data[0] = 0x4F;
    data[1] = 0x0;
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));
    data[0] = 0x50;
    data[1] = 0xF;
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    // LDO1 to 1.0V
    data[0] = 0x4c;
    data[1] = 0x5;
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));
    data[0] = 0x4d;
    data[1] = 0x3;
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    // LDO3 to 1.2V
    data[0] = 0x52;
    data[1] = 0x9;
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));
    data[0] = 0x53;
    data[1] = 0xF;
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    for (auto i = 0; i < 100000; i++)
        __NOP();

    data[0] = 0x9C;
    data[1] = (1 << 7);
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    // Disable charger led
    data[0] = 0x9E;
    data[1] = (1 << 5);
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    for (auto i = 0; i < 100000; i++)
        __NOP();

    // SW3: set 2A as current limit
    // Helps keeping the rail up at wifi startup
    data[0] = 0x42;
    data[1] = (2);
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    for (auto i = 0; i < 100000; i++)
        __NOP();

    // Change VBUS INPUT CURRENT LIMIT to 1.5A
    data[0] = 0x94;
    data[1] = (20 << 3);
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    // SW2 to 3.3V (SW2_VOLT)
    data[0] = 0x3B;
    data[1] = 0xF;
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    // SW1 to 3.0V (SW1_VOLT)
    data[0] = 0x35;
    data[1] = 0xF;
    pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    // data[0]=0x36;
    // data[1]=(2);
    // i2c.pmic_init_write_to_i2c(8 << 1, data, sizeof(data));

    HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_4, GPIO_PIN_SET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_4, GPIO_PIN_SET);
    HAL_Delay(10);

    return HAL_OK;
}

#ifdef __cplusplus
}
#endif