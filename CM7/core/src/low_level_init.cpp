/**
 ******************************************************************************
 * @file           low_level_init.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2022
 * @brief          DISCO-STM32H747 low level initialization for CM7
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
#include <carbon/error.hpp>
#include <carbon/hsem.hpp>
#include <carbon/pin.hpp>
#include <carbon/rand.hpp>
#include <carbon/sd_card.hpp>
#include <carbon/sdram.hpp>
#include <carbon/shared_memory.hpp>
#include <carbon/systime.hpp>
#include <carbon/uart.hpp>

#include <stm32h7xx_hal.h>

#include <printf.h>

#include <py/mpconfig.h> /*only to retrieve the version*/

#include <lwip/init.h> /*only to retrieve the version*/

#include <ff.h> /*only to retrieve the version*/

#include <FreeRTOS.h>
#include <task.h>

#define GET_HAL_VERSION_MAIN ((HAL_GetHalVersion() >> 24) & 0xFFUL)
#define GET_HAL_VERSION_SUB1 ((HAL_GetHalVersion() >> 16) & 0xFFUL)
#define GET_HAL_VERSION_SUB2 ((HAL_GetHalVersion() >> 8) & 0xFFUL)
#define GET_HAL_VERSION_RC (HAL_GetHalVersion() & 0xFFUL)

#define GET_CMSIS_VERSION_MAIN ((osCMSIS >> 16) & 0xFFUL)
#define GET_CMSIS_VERSION_SUB (osCMSIS & 0xFFUL)

#define i2c_write(x, y, z) HAL_I2C_Master_Transmit(&hi2c1, x, y, z, 0xFFFF)

using namespace CARBON;

I2C_HandleTypeDef hi2c1;

extern "C" {

static void MX_I2C1_Init(void);

void putchar_(char ch);

static void SystemClock_Config(void);

#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
extern int __bss_end__;
extern int _sdram_heap_start;
extern int _sdram_heap_end;

#define SDRAM_HEAP_REGION_SIZE 0x1400000UL /*"20 MB SDRAM Heap Region"*/

#if SDRAM_TEST
uint8_t AXI_RAM_Heap_Region[configTOTAL_HEAP_SIZE] __attribute__((aligned(4)));
static const HeapRegion_t xHeapRegions[] = {
    {(uint8_t *)&AXI_RAM_Heap_Region[0], configTOTAL_HEAP_SIZE},
    {NULL, 0} /* Terminates the array. */
};
#else
/*Heap Regions*/
uint8_t AXI_RAM_Heap_Region[configTOTAL_HEAP_SIZE] __attribute__((aligned(4)));
size_t SD_RAM_Heap_Region_Size = SDRAM_HEAP_REGION_SIZE;
uint8_t SD_RAM_Heap_Region[SDRAM_HEAP_REGION_SIZE]
    __attribute__((aligned(32), section(".sdram_bank2_heap")));
static const HeapRegion_t xHeapRegions[] = {
    {(uint8_t *)&AXI_RAM_Heap_Region[0], configTOTAL_HEAP_SIZE},
    {(uint8_t *)&SD_RAM_Heap_Region[0], SDRAM_HEAP_REGION_SIZE},
    {NULL, 0} /* Terminates the array. */
};
#endif
#endif

void low_level_init() {
#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    int32_t timeout;
    /* Wait until CPU2 boots and enters in stop mode or timeout*/
    timeout = 0xFFFF;
    while ((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) != RESET) && (timeout-- > 0))
        ;

    if (timeout < 0) {
        Error_Handler();
    }
#endif

    /* activate cache */
    SCB_EnableICache();

    SCB_EnableDCache();

    /* HAL low level init */
    HAL_Init();

#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")
    __HAL_RCC_GPIOK_CLK_ENABLE();
    __HAL_RCC_GPIOJ_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct{};
    GPIO_InitStruct.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOK, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_1;
    HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOH, GPIO_PIN_1, GPIO_PIN_SET);

    MX_I2C1_Init();

    uint8_t data[2];

    // LDO2 to 1.8V
    data[0] = 0x4F;
    data[1] = 0x0;
    i2c_write(8 << 1, data, sizeof(data));
    data[0] = 0x50;
    data[1] = 0xF;
    i2c_write(8 << 1, data, sizeof(data));

    // LDO1 to 1.0V
    data[0] = 0x4c;
    data[1] = 0x5;
    i2c_write(8 << 1, data, sizeof(data));
    data[0] = 0x4d;
    data[1] = 0x3;
    i2c_write(8 << 1, data, sizeof(data));

    // LDO3 to 1.2V
    data[0] = 0x52;
    data[1] = 0x9;
    i2c_write(8 << 1, data, sizeof(data));
    data[0] = 0x53;
    data[1] = 0xF;
    i2c_write(8 << 1, data, sizeof(data));

    HAL_Delay(10);

    data[0] = 0x9C;
    data[1] = (1 << 7);
    i2c_write(8 << 1, data, sizeof(data));

    // Disable charger led
    data[0] = 0x9E;
    data[1] = (1 << 5);
    i2c_write(8 << 1, data, sizeof(data));

    HAL_Delay(10);

    // SW3: set 2A as current limit
    // Helps keeping the rail up at wifi startup
    data[0] = 0x42;
    data[1] = (2);
    i2c_write(8 << 1, data, sizeof(data));

    HAL_Delay(10);

    // Change VBUS INPUT CURRENT LIMIT to 1.5A
    data[0] = 0x94;
    data[1] = (20 << 3);
    i2c_write(8 << 1, data, sizeof(data));

    // SW2 to 3.3V (SW2_VOLT)
    data[0] = 0x3B;
    data[1] = 0xF;
    i2c_write(8 << 1, data, sizeof(data));

    // SW1 to 3.0V (SW1_VOLT)
    data[0] = 0x35;
    data[1] = 0xF;
    i2c_write(8 << 1, data, sizeof(data));

// data[0]=0x36;
// data[1]=(2);
// i2c.write(8 << 1, data, sizeof(data));

// GPIO_InitStruct.Pin = GPIO_PIN_4;
// HAL_GPIO_Init(GPIOJ, &GPIO_InitStruct);
#endif

    /* Configure the system clock */
    SystemClock_Config();

    /* When system initialization is finished, Cortex-M7 will release Cortex-M4
     * by means of HSEM notification */
    /*init hardware semaphore*/
    hsemInit();
    /*Take HSEM */
    hSemInitSync.get();
    /*Release HSEM in order to notify the CPU2(CM4)*/
    hSemInitSync.release();
#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    /* wait until CPU2 wakes up from stop mode */
    timeout = 0xFFFF;
    while ((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) == RESET) && (timeout-- > 0))
        ;
    if (timeout < 0) {
        Error_Handler();
    }
#endif

    /* init timer */
    low_level_system_time();

    /* init DIAG*/
    init_uart();

    printf_("\r\n\nBooting\r\n");

    printf_("Newlib version %d.%d.%d\r\n", __NEWLIB__, __NEWLIB_MINOR__,
            __NEWLIB_PATCHLEVEL__);
    printf_("HAL version %lu.%lu.%lu.%lu\r\n", GET_HAL_VERSION_MAIN,
            GET_HAL_VERSION_SUB1, GET_HAL_VERSION_SUB2, GET_HAL_VERSION_RC);
    printf_("FreeRTOS version %d.%d.%d\r\n", tskKERNEL_VERSION_MAJOR,
            tskKERNEL_VERSION_MINOR, tskKERNEL_VERSION_BUILD);
    printf_("CMSIS Version %lu.%lu\r\n", GET_CMSIS_VERSION_MAIN,
            GET_CMSIS_VERSION_SUB);
    printf_("LwIP version %d.%d.%d\r\n", LWIP_VERSION_MAJOR, LWIP_VERSION_MINOR,
            LWIP_VERSION_REVISION);
    printf_("Micropython version %d.%d.%d\r\n", MICROPY_VERSION_MAJOR,
            MICROPY_VERSION_MINOR, MICROPY_VERSION_MICRO);
    printf_("FAT File System revision ID %d\r\n", _FATFS);

#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    /* init SDRAM */
    init_sdram();
    RAW_DIAG(SYSTEM_DIAG "SD RAM initialized");
#endif

#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
#if SDRAM_TEST
#else
    /*Init Heap*/
    vPortDefineHeapRegions(xHeapRegions);

    RAW_DIAG(SYSTEM_DIAG "AXI RAM Heap %p, size %u bytes",
             &AXI_RAM_Heap_Region[0], configTOTAL_HEAP_SIZE);
    RAW_DIAG(SYSTEM_DIAG "SDRAM Heap %p, size %u bytes", SD_RAM_Heap_Region,
             (unsigned)&_sdram_heap_end - (unsigned)&_sdram_heap_start);

    if (((unsigned)&_sdram_heap_end - (unsigned)&_sdram_heap_start) !=
        SDRAM_HEAP_REGION_SIZE) {
        RAW_DIAG(SYSTEM_DIAG "ERROR SDRAM Heap is %u Byte",
                 (unsigned)&_sdram_heap_end - (unsigned)&_sdram_heap_start);
        while (1) {
        };
    }

    RAW_DIAG(SYSTEM_DIAG "Heap initialized");
#endif

    /* true random generator init */
    carbon_rand_init();

    RAW_DIAG(SYSTEM_DIAG "Random generator initialized");

    /* Initialize Pin needed by CM7 */
    BSP_LED_Init(LED_GREEN);
    BSP_LED_Init(LED_ORANGE);

    /* Initialize Pin needed by CM4 */
    BSP_LED_Init(LED_BLUE);
    BSP_LED_Init(LED_RED);

    RAW_DIAG(SYSTEM_DIAG "LED pins initialized");

    /*init fifos*/

    /*DIAG FIFO*/
    FIFO_INIT(diag)

    RAW_DIAG(SYSTEM_DIAG "Diag FIFO initialized");

#ifdef FREERTOS_USE_TRACE
    /*DIAG TRACE*/
    FIFO_INIT(trace)

    RAW_DIAG(SYSTEM_DIAG "Trace FIFO initialized");
#endif

    if (BSP_SD_DetectITConfig(0) < 0) {
        RAW_DIAG(SYSTEM_DIAG "SD detection not set");
    } else {
        RAW_DIAG(SYSTEM_DIAG "SD detection set");
    }

    RAW_DIAG(SYSTEM_DIAG "Initialization complete, synchronizing with CM4");

    setSyncFlag(SyncFlagBit::PeripherySync);
#endif
}

/**
 * @brief  System Clock Configuration
 *         The system Clock is configured as follow :
 *            System Clock source            = PLL (HSE)
 *            SYSCLK(Hz)                     = 400000000 (Cortex-M7 CPU Clock)
 *            HCLK(Hz)                       = 200000000 (Cortex-M4 CPU, Bus
 * matrix Clocks) AHB Prescaler                  = 2 D1 APB3 Prescaler = 2 (APB3
 * Clock  100MHz) D2 APB1 Prescaler              = 2 (APB1 Clock  100MHz) D2
 * APB2 Prescaler              = 2 (APB2 Clock  100MHz) D3 APB4 Prescaler = 2
 * (APB4 Clock  100MHz) HSE Frequency(Hz)              = 25000000 PLL_M = 4
 *            PLL_N                          = 128
 *            PLL_P                          = 2
 *            PLL_Q                          = 8
 *            PLL_R                          = 2
 *            PLL3_M                         = 5
 *            PLL3_N                         = 48
 *            PLL3_P                         = 2
 *            PLL3_Q                         = 5
 *            PLL3_R                         = 2
 *            VDD(V)                         = 3.3
 *            Flash Latency(WS)              = 4
 * @param  None
 * @retval None
 */
static void SystemClock_Config(void) {
    RCC_ClkInitTypeDef RCC_ClkInitStruct{};
    RCC_OscInitTypeDef RCC_OscInitStruct{};
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct{};

#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")

    /** Supply configuration update enable
     */
    HAL_PWREx_ConfigSupply(PWR_SMPS_1V8_SUPPLIES_LDO);

    /** Configure the main internal regulator output voltage
     */
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
#elifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")

    /*!< Supply configuration update enable */
    HAL_PWREx_ConfigSupply(PWR_DIRECT_SMPS_SUPPLY);

    /* The voltage scaling allows optimizing the power consumption when the
       device is clocked below the maximum system frequency, to update the
       voltage scaling value regarding system frequency refer to product
       datasheet.  */
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
#endif

    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {
    }

    // Enable HSE Oscillator and activate PLL with HSE as source
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
    RCC_OscInitStruct.HSIState = RCC_HSI_OFF;
    RCC_OscInitStruct.CSIState = RCC_CSI_OFF;

    // PLL1 for system clock
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 4;
    RCC_OscInitStruct.PLL.PLLN = 128;
    RCC_OscInitStruct.PLL.PLLP = 2;
    RCC_OscInitStruct.PLL.PLLR = 2;
    RCC_OscInitStruct.PLL.PLLQ = 8;
    RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
    RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
    RCC_OscInitStruct.PLL.PLLFRACN = 0;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        assert_param(0);
    }

    // Select PLL as system clock source and configure bus clocks dividers
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2 |
                                  RCC_CLOCKTYPE_D1PCLK1 | RCC_CLOCKTYPE_D3PCLK1;

    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
    RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
        assert_param(0);
    }

    // PLL3
    PeriphClkInitStruct.PLL3.PLL3M = 5;
    PeriphClkInitStruct.PLL3.PLL3N = 48;
    PeriphClkInitStruct.PLL3.PLL3P = 2;
    PeriphClkInitStruct.PLL3.PLL3R = 2;
    PeriphClkInitStruct.PLL3.PLL3Q = 5;
    PeriphClkInitStruct.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_2;
    PeriphClkInitStruct.PLL3.PLL3VCOSEL = RCC_PLL3VCOWIDE;
    PeriphClkInitStruct.PLL3.PLL3FRACN = 0;

    // PLL1Q 100MHZ for RNG
    PeriphClkInitStruct.PeriphClockSelection |= RCC_PERIPHCLK_RNG;
    PeriphClkInitStruct.RngClockSelection = RCC_RNGCLKSOURCE_PLL;

    // PLL1Q 100MHZ for SD
    PeriphClkInitStruct.PeriphClockSelection |= RCC_PERIPHCLK_SDMMC;
    PeriphClkInitStruct.SdmmcClockSelection = RCC_SDMMCCLKSOURCE_PLL;

    // PLL3R 120MHZ for SPI2
    PeriphClkInitStruct.PeriphClockSelection |= RCC_PERIPHCLK_SPI123;
    PeriphClkInitStruct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL3;

    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK) {
        assert_param(0);
    }

    /*
Note : The activation of the I/O Compensation Cell is recommended with
communication  interfaces (GPIO, SPI, FMC, QSPI ...)  when  operating at
high frequencies(please refer to product datasheet) The I/O Compensation
Cell activation  procedure requires :
  - The activation of the CSI clock
  - The activation of the SYSCFG clock
  - Enabling the I/O Compensation Cell : setting bit[0] of register
SYSCFG_CCCSR

    To do this please uncomment the following code
     */

    __HAL_RCC_CSI_ENABLE();

    __HAL_RCC_SYSCFG_CLK_ENABLE();

    HAL_EnableCompensationCell();
}

void MX_I2C1_Init(void) {

    /* USER CODE BEGIN I2C1_Init 0 */

    /* USER CODE END I2C1_Init 0 */

    /* USER CODE BEGIN I2C1_Init 1 */

    /* USER CODE END I2C1_Init 1 */
    hi2c1.Instance = I2C1;
    hi2c1.Init.Timing = 0x10C0ECFF;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }

    /** Configure Analogue filter
     */
    if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) !=
        HAL_OK) {
        Error_Handler();
    }

    /** Configure Digital filter
     */
    if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK) {
        Error_Handler();
    }
    /* USER CODE BEGIN I2C1_Init 2 */

    /* USER CODE END I2C1_Init 2 */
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
}
