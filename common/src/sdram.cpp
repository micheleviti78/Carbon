/**
 ******************************************************************************
 * @file           sdram.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Feb. 2022
 * @brief          DISCO-STM32H747 FMC, source file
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

#include <carbon/diag.hpp>
#include <carbon/error.hpp>
#include <carbon/sdram.hpp>

#include <stm32h7xx_hal.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")

#define FMC_D28_Pin GPIO_PIN_6
#define FMC_D28_GPIO_Port GPIOI
#define FMC_NBL3_Pin GPIO_PIN_5
#define FMC_NBL3_GPIO_Port GPIOI
#define FMC_NBL2_Pin GPIO_PIN_4
#define FMC_NBL2_GPIO_Port GPIOI
#define FMC_D25_Pin GPIO_PIN_1
#define FMC_D25_GPIO_Port GPIOI
#define FMC_D24_Pin GPIO_PIN_0
#define FMC_D24_GPIO_Port GPIOI
#define FMC_D29_Pin GPIO_PIN_7
#define FMC_D29_GPIO_Port GPIOI
#define FMC_NBL1_Pin GPIO_PIN_1
#define FMC_NBL1_GPIO_Port GPIOE
#define FMC_D26_Pin GPIO_PIN_2
#define FMC_D26_GPIO_Port GPIOI
#define FMC_D23_Pin GPIO_PIN_15
#define FMC_D23_GPIO_Port GPIOH
#define FMC_D22_Pin GPIO_PIN_14
#define FMC_D22_GPIO_Port GPIOH
#define FMC_NBL0_Pin GPIO_PIN_0
#define FMC_NBL0_GPIO_Port GPIOE
#define FMC_D27_Pin GPIO_PIN_3
#define FMC_D27_GPIO_Port GPIOI
#define FMC_SDCAS_Pin GPIO_PIN_15
#define FMC_SDCAS_GPIO_Port GPIOG
#define FMC_D2_Pin GPIO_PIN_0
#define FMC_D2_GPIO_Port GPIOD
#define FMC_D21_Pin GPIO_PIN_13
#define FMC_D21_GPIO_Port GPIOH
#define FMC_D30_Pin GPIO_PIN_9
#define FMC_D30_GPIO_Port GPIOI
#define FMC_D3_Pin GPIO_PIN_1
#define FMC_D3_GPIO_Port GPIOD
#define FMC_D31_Pin GPIO_PIN_10
#define FMC_D31_GPIO_Port GPIOI
#define FMC_SDCLK_Pin GPIO_PIN_8
#define FMC_SDCLK_GPIO_Port GPIOG
#define FMC_A2_Pin GPIO_PIN_2
#define FMC_A2_GPIO_Port GPIOF
#define FMC_A1_Pin GPIO_PIN_1
#define FMC_A1_GPIO_Port GPIOF
#define FMC_A0_Pin GPIO_PIN_0
#define FMC_A0_GPIO_Port GPIOF
#define FMC_A3_Pin GPIO_PIN_3
#define FMC_A3_GPIO_Port GPIOF
#define FMC_BA0_Pin GPIO_PIN_4
#define FMC_BA0_GPIO_Port GPIOG
#define FMC_BA1_Pin GPIO_PIN_5
#define FMC_BA1_GPIO_Port GPIOG
#define FMC_A12_Pin GPIO_PIN_2
#define FMC_A12_GPIO_Port GPIOG
#define FMC_A5_Pin GPIO_PIN_5
#define FMC_A5_GPIO_Port GPIOF
#define FMC_A4_Pin GPIO_PIN_4
#define FMC_A4_GPIO_Port GPIOF
#define FMC_D7_Pin GPIO_PIN_10
#define FMC_D7_GPIO_Port GPIOE
#define FMC_SDNWE_Pin GPIO_PIN_5
#define FMC_SDNWE_GPIO_Port GPIOH
#define FMC_A7_Pin GPIO_PIN_13
#define FMC_A7_GPIO_Port GPIOF
#define FMC_A8_Pin GPIO_PIN_14
#define FMC_A8_GPIO_Port GPIOF
#define FMC_D6_Pin GPIO_PIN_9
#define FMC_D6_GPIO_Port GPIOE
#define FMC_D8_Pin GPIO_PIN_11
#define FMC_D8_GPIO_Port GPIOE
#define FMC_D18_Pin GPIO_PIN_10
#define FMC_D18_GPIO_Port GPIOH
#define FMC_D19_Pin GPIO_PIN_11
#define FMC_D19_GPIO_Port GPIOH
#define FMC_D1_Pin GPIO_PIN_15
#define FMC_D1_GPIO_Port GPIOD
#define FMC_D0_Pin GPIO_PIN_14
#define FMC_D0_GPIO_Port GPIOD
#define FMC_A6_Pin GPIO_PIN_12
#define FMC_A6_GPIO_Port GPIOF
#define FMC_A9_Pin GPIO_PIN_15
#define FMC_A9_GPIO_Port GPIOF
#define FMC_D9_Pin GPIO_PIN_12
#define FMC_D9_GPIO_Port GPIOE
#define FMC_D12_Pin GPIO_PIN_15
#define FMC_D12_GPIO_Port GPIOE
#define FMC_D17_Pin GPIO_PIN_9
#define FMC_D17_GPIO_Port GPIOH
#define FMC_D20_Pin GPIO_PIN_12
#define FMC_D20_GPIO_Port GPIOH
#define FMC_SDRAS_Pin GPIO_PIN_11
#define FMC_SDRAS_GPIO_Port GPIOF
#define FMC_A10_Pin GPIO_PIN_0
#define FMC_A10_GPIO_Port GPIOG
#define FMC_D5_Pin GPIO_PIN_8
#define FMC_D5_GPIO_Port GPIOE
#define FMC_D10_Pin GPIO_PIN_13
#define FMC_D10_GPIO_Port GPIOE
#define FMC_SDNE1_Pin GPIO_PIN_6
#define FMC_SDNE1_GPIO_Port GPIOH
#define FMC_D16_Pin GPIO_PIN_8
#define FMC_D16_GPIO_Port GPIOH
#define FMC_D15_Pin GPIO_PIN_10
#define FMC_D15_GPIO_Port GPIOD
#define FMC_D14_Pin GPIO_PIN_9
#define FMC_D14_GPIO_Port GPIOD
#define FMC_A11_Pin GPIO_PIN_1
#define FMC_A11_GPIO_Port GPIOG
#define FMC_D4_Pin GPIO_PIN_7
#define FMC_D4_GPIO_Port GPIOE
#define FMC_D11_Pin GPIO_PIN_14
#define FMC_D11_GPIO_Port GPIOE
#define FMC_SDCKE1_Pin GPIO_PIN_7
#define FMC_SDCKE1_GPIO_Port GPIOH
#define FMC_D13_Pin GPIO_PIN_8
#define FMC_D13_GPIO_Port GPIOD

#define SDRAM_REFRESH_PERIOD 64.
#define SDRAM_ROWS 4096lu
#define SDRAM_CLOCK 100lu

#endif

static uint32_t FMC_Initialized = 0;
static GPIO_InitTypeDef GPIO_InitStruct;
static RCC_PeriphCLKInitTypeDef PeriphClkInitStruct;
static SDRAM_HandleTypeDef hsdram1;
static FMC_SDRAM_TimingTypeDef SdramTiming;

/* FMC initialization function */
static bool init_fmc(void) {
    /** Perform the SDRAM memory initialization sequence
     */
    hsdram1.Instance = FMC_SDRAM_DEVICE;
    /* hsdram1.Init */
#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    hsdram1.Init.SDBank = FMC_SDRAM_BANK2;
    hsdram1.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_9;
    hsdram1.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
    hsdram1.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_32;
    hsdram1.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
    hsdram1.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_2;
    hsdram1.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
    hsdram1.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;
    hsdram1.Init.ReadBurst = FMC_SDRAM_RBURST_ENABLE;
    hsdram1.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_0;
    /* SdramTiming */
    SdramTiming.LoadToActiveDelay = 2;    // from manual 2 TMRD
    SdramTiming.ExitSelfRefreshDelay = 6; // from manual 7 TXSR
    SdramTiming.SelfRefreshTime = 4;      // from manual 5 TRAS
    SdramTiming.RowCycleDelay = 6;        // from manual 2 TRCD
    SdramTiming.WriteRecoveryTime = 2;    // from manual 3 TWR
    SdramTiming.RPDelay = 2;              // from manual 2 TRP
    SdramTiming.RCDDelay = 2;             // from manual 6 TRC
#endif

#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")
    hsdram1.Init.SDBank = FMC_SDRAM_BANK1;
    hsdram1.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_8;
    hsdram1.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
    hsdram1.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;
    hsdram1.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
    hsdram1.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_2;
    hsdram1.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
    hsdram1.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;
    hsdram1.Init.ReadBurst = FMC_SDRAM_RBURST_DISABLE;
    hsdram1.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_0;
    /* SdramTiming */
    SdramTiming.LoadToActiveDelay = 2;
    SdramTiming.ExitSelfRefreshDelay = 7;
    SdramTiming.SelfRefreshTime = 4;
    SdramTiming.RowCycleDelay = 7;
    SdramTiming.WriteRecoveryTime = 2;
    SdramTiming.RPDelay = 2;
    SdramTiming.RCDDelay = 2;
#endif

    if (HAL_SDRAM_Init(&hsdram1, &SdramTiming) != HAL_OK) {
        return false;
    }

    return true;
}

void HAL_FMC_MspInit() {
    if (FMC_Initialized) {
        return;
    }
    FMC_Initialized = 1;

    /** Initializes the peripherals clock, 200 MHz kernal clock, 100 MHz SD
     * clock)
     */
    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_FMC;
    PeriphClkInitStruct.FmcClockSelection = RCC_FMCCLKSOURCE_D1HCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK) {
        Error_Handler();
    }

#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    /* Peripheral clock enable */
    __HAL_RCC_FMC_CLK_ENABLE();

    /** FMC GPIO Configuration
    PI0   ------> FMC_D24_Pin
    PI1   ------> FMC_D25_Pin
    PI2   ------> FMC_D26_Pin
    PI3   ------> FMC_D27_Pin
    PI4   ------> FMC_NBL2_Pin
    PI5   ------> FMC_NBL3_Pin
    PI6   ------> FMC_D28_Pin
    PI7   ------> FMC_D29_Pin
    PI9   ------> FMC_D30_Pin
    PI10  ------> FMC_D31_Pin
    PE0   ------> FMC_NBL0_Pin
    PE1   ------> FMC_NBL1_Pin
    PE7   ------> FMC_D4_Pin
    PE8   ------> FMC_D5_Pin
    PE9   ------> FMC_D6_Pin
    PE10  ------> FMC_D7_Pin
    PE11  ------> FMC_D8_Pin
    PE12  ------> FMC_D9_Pin
    PE13  ------> FMC_D10_Pin
    PE14  ------> FMC_D11_Pin
    PE15  ------> FMC_D12_Pin
    PH5   ------> FMC_SDNWE_Pin
    PH6   ------> FMC_SDNE1_Pin
    PH7   ------> FMC_SDCKE1_Pin
    PH8   ------> FMC_D16_Pin
    PH9   ------> FMC_D17_Pin
    PH10  ------> FMC_D18_Pin
    PH11  ------> FMC_D19_Pin
    PH12  ------> FMC_D20_Pin
    PH13  ------> FMC_D21_Pin
    PH14  ------> FMC_D22_Pin
    PH15  ------> FMC_D23_Pin
    PG0   ------> FMC_A10_Pin
    PG1   ------> FMC_A11_Pin
    PG2   ------> FMC_A12_Pin
    PG4   ------> FMC_BA0_Pin
    PG5   ------> FMC_BA1_Pin
    PG8   ------> FMC_SDCLK_Pin
    PG15  ------> FMC_SDNCAS_Pin
    PD0   ------> FMC_D2_Pin
    PD1   ------> FMC_D3_Pin
    PD8   ------> FMC_D13_Pin
    PD9   ------> FMC_D14_Pin
    PD10  ------> FMC_D15_Pin
    PD14  ------> FMC_D0_Pin
    PD15  ------> FMC_D1_Pin
    PF0   ------> FMC_A0_Pin
    PF1   ------> FMC_A1_Pin
    PF2   ------> FMC_A2_Pin
    PF3   ------> FMC_A3_Pin
    PF4   ------> FMC_A4_Pin
    PF5   ------> FMC_A5_Pin
    PF11  ------> FMC_SDNRAS_Pin
    PF12  ------> FMC_A6_Pin
    PF13  ------> FMC_A7_Pin
    PF14  ------> FMC_A8_Pin
    PF15  ------> FMC_A9_Pin
    */

    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();
    __HAL_RCC_GPIOI_CLK_ENABLE();

    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                          GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 |
                          GPIO_PIN_9 | GPIO_PIN_10;
    HAL_GPIO_Init(GPIOI, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_7 | GPIO_PIN_8 |
                          GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 |
                          GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 |
                          GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 |
                          GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_4 |
                          GPIO_PIN_5 | GPIO_PIN_8 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_8 | GPIO_PIN_9 |
                          GPIO_PIN_10 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                          GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_11 | GPIO_PIN_12 |
                          GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
#endif

#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")
    /* Enable FMC clock */
    __HAL_RCC_FMC_CLK_ENABLE();

    /* Enable GPIOs clock */
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();

    /** FMC GPIO Configuration
    PE1   ------> FMC_NBL1
    PE0   ------> FMC_NBL0
    PG15  ------> FMC_SDNCAS
    PD0   ------> FMC_D3
    PD1   ------> FMC_D2
    PG8   ------> FMC_SDCLK
    PF2   ------> FMC_A2
    PF1   ------> FMC_A1
    PF0   ------> FMC_A0
    PG5   ------> FMC_BA1
    PF3   ------> FMC_A3
    PG4   ------> FMC_BA0
    PG2   ------> FMC_A12	we have 12 address lines, A12 is n.c.
    PF5   ------> FMC_A5
    PF4   ------> FMC_A4
    PH2   ------> FMC_SDCKE0
    PE10  ------> FMC_D7
    PH3   ------> FMC_SDNE0
    PH5   ------> FMC_SDNWE
    PF13  ------> FMC_A7
    PF14  ------> FMC_A8
    PE9   ------> FMC_D6
    PE11  ------> FMC_D8
    PD15  ------> FMC_D1
    PD14  ------> FMC_D0
    PF12  ------> FMC_A6
    PF15  ------> FMC_A9
    PE12  ------> FMC_D9
    PE15  ------> FMC_D12
    PF11  ------> FMC_SDNRAS
    PG0   ------> FMC_A10
    PE8   ------> FMC_D5
    PE13  ------> FMC_D10
    PD10  ------> FMC_D15
    PD9   ------> FMC_D14
    PG1   ------> FMC_A11
    PE7   ------> FMC_D4
    PE14  ------> FMC_D11
    PD8   ------> FMC_D13
    */

    /* Common GPIO configuration */
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FMC;

    /* GPIOD configuration */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_8 | GPIO_PIN_9 |
                          GPIO_PIN_10 | GPIO_PIN_14 | GPIO_PIN_15;

    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    /* GPIOE configuration */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_7 | GPIO_PIN_8 |
                          GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 |
                          GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;

    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    /* GPIOF configuration */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                          GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_11 | GPIO_PIN_12 |
                          GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;

    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

    /* GPIOG configuration */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_4 |
                          GPIO_PIN_5 | GPIO_PIN_8 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    /* GPIOH configuration */
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_5;
    HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);
#endif
}
void HAL_SDRAM_MspInit(SDRAM_HandleTypeDef *hsdram) { HAL_FMC_MspInit(); }

#define SDRAM_AUTOREFRESH_NUM 8
#define SDRAM_BURST_LENGTH 1
#define SDRAM_CAS_LATENCY 2
/*issuing command Load Mode Register */
/*RAM configuration
    Mode Register
       M0 = M1 = M2 = 0 Burst Length 1
       M5 = 1 CAS Latency 2
       M9 = Single Location Access
*/
#define SDRAM_MODE_REGISTER 0x220UL

#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")

#define SDRAM_COMMAND_TARGET FMC_SDRAM_CMD_TARGET_BANK2
#define SDRAM_REFRESH_COUNT 0x00000603
#endif

#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")

#define SDRAM_COMMAND_TARGET FMC_SDRAM_CMD_TARGET_BANK1
/* 4096 refresh cycles / 64 ms, SDCLK = 100 MHz */
#define SDRAM_REFRESH_COUNT 1542
#endif

bool init_sdram() {
    if (!init_fmc()) {
        RAW_DIAG("error initialization FMC");
        return false;
    }

    FMC_SDRAM_CommandTypeDef command;

    /* Step 1: Enable SDRAM clock */

    command.CommandMode = FMC_SDRAM_CMD_CLK_ENABLE;
    command.CommandTarget = SDRAM_COMMAND_TARGET;
    command.AutoRefreshNumber = 1;
    command.ModeRegisterDefinition = 0;

    if (HAL_SDRAM_SendCommand(&hsdram1, &command, 0x1000) != HAL_OK)
        return false;

    /* Step 2: Wait for SDRAM clock stabilization */

    HAL_Delay(100);

    /* Step 3: Precharge all banks */

    command.CommandMode = FMC_SDRAM_CMD_PALL;
    command.CommandTarget = SDRAM_COMMAND_TARGET;
    command.AutoRefreshNumber = 1;
    command.ModeRegisterDefinition = 0;

    if (HAL_SDRAM_SendCommand(&hsdram1, &command, 0x1000) != HAL_OK)
        return false;

    /* Step 4: Perform 8 auto-refresh commands */

    command.CommandMode = FMC_SDRAM_CMD_AUTOREFRESH_MODE;
    command.CommandTarget = SDRAM_COMMAND_TARGET;
    command.AutoRefreshNumber = SDRAM_AUTOREFRESH_NUM;
    command.ModeRegisterDefinition = 0;

    if (HAL_SDRAM_SendCommand(&hsdram1, &command, 0x1000) != HAL_OK)
        return false;

    /* Step 5: Program SDRAM mode register */

    command.CommandMode = FMC_SDRAM_CMD_LOAD_MODE;
    command.CommandTarget = SDRAM_COMMAND_TARGET;
    command.AutoRefreshNumber = 1;
    command.ModeRegisterDefinition = SDRAM_MODE_REGISTER;

    if (HAL_SDRAM_SendCommand(&hsdram1, &command, 0x1000) != HAL_OK)
        return false;

    /* Step 6: Program SDRAM refresh counter */

    if (HAL_SDRAM_ProgramRefreshRate(&hsdram1, SDRAM_REFRESH_COUNT) != HAL_OK) {
        return false;
    }

    /*RES interrupt enable*/
    __FMC_SDRAM_ENABLE_IT(hsdram1.Instance, FMC_SDRTR_REIE);

    /*enable FMC interrupt*/
    HAL_NVIC_SetPriority(FMC_IRQn, 15, 0);
    HAL_NVIC_EnableIRQ(FMC_IRQn);

    __FMC_ENABLE();

    return true;
}

void fmc_isr(void) { HAL_SDRAM_IRQHandler(&hsdram1); }

#ifdef __cplusplus
}
#endif
