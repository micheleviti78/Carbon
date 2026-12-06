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

#include<carbon/pmic.hpp> 

#ifdef __cplusplus
extern "C" {
#endif

#define write(x, y, z)                                                         \
    res = i2c1_write(x, y, z);                                                 \
    if (res != HAL_OK)                                                         \
        return res;

HAL_StatusTypeDef pmic_init(void) {
    uint8_t data[2];
    HAL_StatusTypeDef res;

    // LDO2 to 1.8V
    data[0] = 0x4F;
    data[1] = 0x0;
    write(8 << 1, data, sizeof(data));
    data[0] = 0x50;
    data[1] = 0xF;
    write(8 << 1, data, sizeof(data));

    // LDO1 to 1.0V
    data[0] = 0x4c;
    data[1] = 0x5;
    write(8 << 1, data, sizeof(data));
    data[0] = 0x4d;
    data[1] = 0x3;
    write(8 << 1, data, sizeof(data));

    // LDO3 to 1.2V
    data[0] = 0x52;
    data[1] = 0x9;
    write(8 << 1, data, sizeof(data));
    data[0] = 0x53;
    data[1] = 0xF;
    write(8 << 1, data, sizeof(data));

    HAL_Delay(10);

    data[0] = 0x9C;
    data[1] = (1 << 7);
    write(8 << 1, data, sizeof(data));

    // Disable charger led
    data[0] = 0x9E;
    data[1] = (1 << 5);
    write(8 << 1, data, sizeof(data));

    HAL_Delay(10);

    // SW3: set 2A as current limit
    // Helps keeping the rail up at wifi startup
    data[0] = 0x42;
    data[1] = (2);
    write(8 << 1, data, sizeof(data));

    HAL_Delay(10);

    // Change VBUS INPUT CURRENT LIMIT to 1.5A
    data[0] = 0x94;
    data[1] = (20 << 3);
    write(8 << 1, data, sizeof(data));

    // SW2 to 3.3V (SW2_VOLT)
    data[0] = 0x3B;
    data[1] = 0xF;
    write(8 << 1, data, sizeof(data));

    // SW1 to 3.0V (SW1_VOLT)
    data[0] = 0x35;
    data[1] = 0xF;
    write(8 << 1, data, sizeof(data));

    // data[0]=0x36;
    // data[1]=(2);
    // i2c.write(8 << 1, data, sizeof(data));

    return HAL_OK;
}

#ifdef __cplusplus
}
#endif