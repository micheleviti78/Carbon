/**
 ******************************************************************************
 * @file           sd_card.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Feb. 2024
 * @brief          SD Card Interface
 ******************************************************************************
 * @attention
 * Copyright (c) 2024 Michele Viti.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/**
  ******************************************************************************
  * @file    stm32h747i_discovery_sd.c
  * @author  MCD Application Team
  * @brief   This file includes the uSD card driver mounted on STM32H747I_DISCO
  *          boards.
  @verbatim
  How To use this driver:
  -----------------------
   - This driver is used to drive the micro SD external cards mounted on
  STM32H747I_DISCO board.
   - This driver does not need a specific component driver for the micro SD
  device to be included with.

  Driver description:
  ------------------
  + Initialization steps:
     o Initialize the micro SD card using the BSP_SD_Init() function. This
       function includes the MSP layer hardware resources initialization and the
       SDIO interface configuration to interface with the external micro SD. It
           also includes the micro SD initialization sequence.

     o To check the SD card presence you can use the function
  BSP_SD_IsDetected() which returns the detection status.

     o If SD presence detection interrupt mode is desired, you must configure
  the SD detection interrupt mode by calling the function
  BSP_SD_DetectITConfig(). The interrupt is generated as an external interrupt
  whenever the micro SD card is plugged/unplugged in/from the evaluation board.
       The SD detection is managed by MFX, so the SD detection interrupt has to
  be treated by MFX_IRQOUT gpio pin IRQ handler. BSP_SD_DetectCallback() is
  called when SD is detected.

     o The function BSP_SD_GetCardInfo()are used to get the micro SD card
  information which is stored in the structure "HAL_SD_CardInfoTypedef".

  + Micro SD card operations
     o The micro SD card can be accessed with read/write block(s) operations
  once it is ready for access. The access can be performed whether using the
  polling mode by calling the functions
  BSP_SD_ReadBlocks()/BSP_SD_WriteBlocks(), using the interrupt mode by calling
  the functions BSP_SD_ReadBlocks_IT()/BSP_SD_WriteBlocks_IT(), or by DMA
  transfer using the functions BSP_SD_ReadBlocks_DMA()/BSP_SD_WriteBlocks_DMA().
     o The DMA transfer complete is used with interrupt mode. Once the SD
  transfer is complete, the SD interrupt is handled using the function
  BSP_SDMMC1_IRQHandler() The DMA Tx/Rx transfer complete are handled using the
  functions SD_SDMMC1_DMA_Tx_IRQHandler(), SD_SDMMC1_DMA_Rx_IRQHandler().The
  corresponding user callbacks are implemented by the user at application level.
     o The SD erase block(s) is performed using the functions BSP_SD_Erase()
  with specifying the number of blocks to erase. o The SD runtime status is
  returned when calling the function BSP_SD_GetCardState().

  @endverbatim
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2018 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/

#include <carbon/diag.hpp>
#include <carbon/error.hpp>
#include <carbon/sd_card.hpp>
#include <carbon/semaphore.hpp>
#include <stm32h7xx_ll_tim.h>

#include <cmsis_os.h>

#define PIN_DETECT_TIM TIM6
#define PIN_DETECT_PERIOD 10000UL
#define PIN_DETECT_IRQ TIM6_DAC_IRQn
#define PIN_DETECT_CLK_EN() __HAL_RCC_TIM6_CLK_ENABLE();

#define BLOCK_SIZE 512U

enum class DetectPinStatus { STABLE, CHECKING_STABILITY, SUPPRESSED };

static DetectPinStatus detectPinStatus{DetectPinStatus::STABLE};

typedef void (*BSP_EXTI_LineCallback)(void);

SD_HandleTypeDef hsd_sdmmc[SD_INSTANCES_NBR];
EXTI_HandleTypeDef hsd_exti[SD_INSTANCES_NBR];

static uint32_t PinDetect[SD_INSTANCES_NBR] = {SD_DETECT_PIN};

static BinarySemaphore semDMATX;
static BinarySemaphore semDMARX;

static BinarySemaphore semDetect;

static TIM_HandleTypeDef pin_detect_tim_handle{};
static RCC_ClkInitTypeDef clkConfig{};

#define DMA_TIMEOUT 10000UL

extern "C" {

static Error init_detect_pin_tim();
static void stop_counter();
static void dummy_callback(TIM_HandleTypeDef *handle);
static void start_detect_pin_suppression();
static void detect_pin_suppression_callback(TIM_HandleTypeDef *handle);
static void detect_pin_check_stability();
static void detect_pin_check_stability_callback(TIM_HandleTypeDef *handle);

static void SD_MspInit(SD_HandleTypeDef *hsd);
static void SD_MspDeInit(SD_HandleTypeDef *hsd);
static void SD_EXTI_Callback(void);
/**
 * @}
 */

/** @defgroup STM32H747I_DISCO_SD_Exported_Functions Exported Functions
 * @{
 */

/**
 * @brief  Initializes the SD card device.
 * @param  Instance      SD Instance
 * @retval BSP status
 */
int32_t BSP_SD_Init(uint32_t Instance) {
#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    semDetect.acquire();

    GPIO_InitTypeDef gpio_init_structure;

    if (Instance >= SD_INSTANCES_NBR) {
        return BSP_ERROR_WRONG_PARAM;
    }
    /* Configure Input mode for SD detection pin */
    SD_DETECT_GPIO_CLK_ENABLE();
    gpio_init_structure.Pin = SD_DETECT_PIN;
    gpio_init_structure.Pull = GPIO_PULLUP;
    gpio_init_structure.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio_init_structure.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(SD_DETECT_GPIO_PORT, &gpio_init_structure);

#endif

    if (BSP_SD_IsDetected(Instance) != SD_PRESENT) {
        return BSP_ERROR_UNKNOWN_COMPONENT;
    }

    SD_MspInit(&hsd_sdmmc[Instance]);

    /* HAL SD initialization and Enable wide operation   */
    if (MX_SDMMC_SD_Init(&hsd_sdmmc[Instance]) != HAL_OK) {
        return BSP_ERROR_PERIPH_FAILURE;
    }
    RAW_DIAG("madonna somara");

    semDMARX.init();
    semDMATX.init();

    return HAL_OK;
}

/**
 * @brief  DeInitializes the SD card device.
 * @param Instance      SD Instance
 * @retval SD status
 */
int32_t BSP_SD_DeInit(uint32_t Instance) {
    semDetect.acquire();
    int32_t ret = BSP_ERROR_NONE;
    // GPIO_InitTypeDef gpio_init_structure;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        if (HAL_SD_DeInit(&hsd_sdmmc[Instance]) !=
            HAL_OK) /* HAL SD de-initialization */
        {
            ret = BSP_ERROR_PERIPH_FAILURE;
        } else {
            /* SD detection pin configuration */
            // gpio_init_structure.Pin = SD_DETECT_PIN;
            // HAL_GPIO_DeInit(SD_DETECT_GPIO_PORT,
            // gpio_init_structure.Pin);
            /* Msp SD de-initialization */
#if (USE_HAL_SD_REGISTER_CALLBACKS == 0)
            SD_MspDeInit(&hsd_sdmmc[Instance]);
#endif /* (USE_HAL_SD_REGISTER_CALLBACKS == 0) */
        }
    }

    return ret;
}

/**
 * @brief  Initializes the SDMMC1 peripheral.
 * @param  hsd SD handle
 * @retval HAL status
 */
HAL_StatusTypeDef MX_SDMMC_SD_Init(SD_HandleTypeDef *hsd) {
    HAL_StatusTypeDef ret = HAL_OK;
#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    /* uSD device interface configuration */
    hsd->Instance = SDMMC1;
    hsd->Init.ClockEdge = SDMMC_CLOCK_EDGE_RISING;
    hsd->Init.ClockPowerSave = SDMMC_CLOCK_POWER_SAVE_DISABLE;
    hsd->Init.BusWide = SDMMC_BUS_WIDE_4B;
    hsd->Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_ENABLE;
    hsd->Init.ClockDiv = SDMMC_HSpeed_CLK_DIV;
#endif
#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")
    /* uSD device interface configuration */
    hsd->Instance = SDMMC2;

    /* if CLKDIV = 0 then SDMMC Clock frequency = SDMMC Kernel Clock
       else SDMMC Clock frequency = SDMMC Kernel Clock / [2 * CLKDIV].
    */
    /* Code for high performance */
    hsd->Init.ClockDiv = SDMMC_HSpeed_CLK_DIV;
    hsd->Init.ClockPowerSave = SDMMC_CLOCK_POWER_SAVE_DISABLE;
    hsd->Init.ClockEdge = SDMMC_CLOCK_EDGE_RISING;
    hsd->Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_ENABLE;
    hsd->Init.BusWide = SDMMC_BUS_WIDE_4B;
#endif

    /* HAL SD initialization   */
    if (HAL_SD_Init(hsd) != HAL_OK) {
        ret = HAL_ERROR;
    }

    return ret;
}

/**
 * @brief  Configures Interrupt mode for SD detection pin.
 * @param  Instance      SD Instance
 * @retval BSP status
 */
int32_t BSP_SD_DetectITConfig(uint32_t Instance) {
    int32_t ret = BSP_ERROR_NONE;
    GPIO_InitTypeDef gpio_init_structure;
    const uint32_t SD_EXTI_LINE[SD_INSTANCES_NBR] = {SD_DETECT_EXTI_LINE};
    static BSP_EXTI_LineCallback SdCallback[SD_INSTANCES_NBR] = {
        SD_EXTI_Callback};

    if (Instance > SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        gpio_init_structure.Pin = PinDetect[Instance];
        gpio_init_structure.Pull = GPIO_PULLUP;
        gpio_init_structure.Speed = GPIO_SPEED_FREQ_HIGH;
        gpio_init_structure.Mode = GPIO_MODE_IT_RISING_FALLING;
        HAL_GPIO_Init(SD_DETECT_GPIO_PORT, &gpio_init_structure);

        ret = BSP_SD_Init_Detect_Notify(Instance);

        if (ret != BSP_ERROR_NONE) {
            return ret;
        }

        /* Enable and set SD detect EXTI Interrupt to the lowest priority */
        HAL_NVIC_SetPriority((IRQn_Type)(SD_DETECT_EXTI_IRQn), 0x0F, 0x00);
        HAL_NVIC_EnableIRQ((IRQn_Type)(SD_DETECT_EXTI_IRQn));
        HAL_EXTI_GetHandle(&hsd_exti[Instance], SD_EXTI_LINE[Instance]);

        if (HAL_EXTI_RegisterCallback(&hsd_exti[Instance],
                                      HAL_EXTI_COMMON_CB_ID,
                                      SdCallback[Instance]) != HAL_OK) {
            ret = BSP_ERROR_PERIPH_FAILURE;
        } else {
            ret = BSP_ERROR_NONE;
        }
        if (init_detect_pin_tim()) {
            DIAG(SD "detect pin tim init error");
        }
    }
    /* Return BSP status */
    return ret;
}

/**
 * @brief  Init SD Detect Notification.
 * @param  Instance SD Instance
 * @retval None.
 */
int32_t BSP_SD_Init_Detect_Notify(uint32_t Instance) {
    semDetect.init();
    if (BSP_SD_IsDetected(Instance) == SD_PRESENT) {
        semDetect.release();
    }
    return BSP_ERROR_NONE;
}

/**
 * @brief  BSP SD Callback.
 * @param  Instance SD Instance
 * @retval None.
 */
void BSP_SD_DetectCallback(uint32_t Instance) {
    int32_t status = BSP_SD_IsDetected(Instance);
    switch (detectPinStatus) {
    case DetectPinStatus::STABLE:
        if (status == (int32_t)SD_PRESENT) {
            detect_pin_check_stability();
            detectPinStatus = DetectPinStatus::CHECKING_STABILITY;
        } else if (status == (int32_t)SD_NOT_PRESENT) {
            detectPinStatus = DetectPinStatus::SUPPRESSED;
            HAL_NVIC_DisableIRQ((IRQn_Type)(SD_DETECT_EXTI_IRQn));
            HAL_NVIC_ClearPendingIRQ((IRQn_Type)(SD_DETECT_EXTI_IRQn));
            DIAG(SD "SD Removed");
            start_detect_pin_suppression();
            semDetect.release();
        }
        break;
    case DetectPinStatus::CHECKING_STABILITY:
        __HAL_TIM_SET_COUNTER(&pin_detect_tim_handle, 0);
    case DetectPinStatus::SUPPRESSED:
        break;
    }
}

/**
 * @brief  Detects if SD card is correctly plugged in the memory slot or
 * not.
 * @param Instance  SD Instance
 * @retval Returns if SD is detected or not
 */
int32_t BSP_SD_IsDetected(uint32_t Instance) {
#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    int32_t ret = BSP_ERROR_UNKNOWN_FAILURE;

    if (Instance >= SD_INSTANCES_NBR) {
        return BSP_ERROR_WRONG_PARAM;
    } else {
        ret = (uint32_t)HAL_GPIO_ReadPin(SD_DETECT_GPIO_PORT,
                                         GPIO_PIN_8); /*PinDetect[Instance]*/
        /* Check SD card detect pin */
        if (ret != GPIO_PIN_RESET) {
            ret = (int32_t)SD_NOT_PRESENT;
        } else {
            ret = (int32_t)SD_PRESENT;
        }
    }

    return ret;
#endif
#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")
    return (int32_t)SD_PRESENT;
#endif
}

/**
 * @brief  Reads block(s) from a specified address in an SD card, in polling
 * mode.
 * @param  Instance   SD Instance
 * @param  pData      Pointer to the buffer that will contain the data to
 * transmit
 * @param  BlockIdx   Block index from where data is to be read
 * @param  BlocksNbr  Number of SD blocks to read
 * @retval BSP status
 */
int32_t BSP_SD_ReadBlocks(uint32_t Instance, uint32_t *pData, uint32_t BlockIdx,
                          uint32_t BlocksNbr) {
    int32_t ret = BSP_ERROR_NONE;
    uint32_t timeout = SD_READ_TIMEOUT * BlocksNbr;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        while (BSP_SD_GetCardState(0)) {
            osDelay(3);
        }

        if (HAL_SD_ReadBlocks(&hsd_sdmmc[Instance], (uint8_t *)pData, BlockIdx,
                              BlocksNbr, timeout) != HAL_OK) {
            ret = BSP_ERROR_PERIPH_FAILURE;
        }

        while (BSP_SD_GetCardState(0)) {
            osDelay(3);
        }
    }

    /* Return BSP status   */
    return ret;
}

/**
 * @brief  Writes block(s) to a specified address in an SD card, in polling
 * mode.
 * @param  Instance   SD Instance
 * @param  pData      Pointer to the buffer that will contain the data to
 * transmit
 * @param  BlockIdx   Block index from where data is to be written
 * @param  BlocksNbr  Number of SD blocks to write
 * @retval BSP status
 */
int32_t BSP_SD_WriteBlocks(uint32_t Instance, uint32_t *pData,
                           uint32_t BlockIdx, uint32_t BlocksNbr) {
    int32_t ret = BSP_ERROR_NONE;
    uint32_t timeout = SD_READ_TIMEOUT * BlocksNbr;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        while (BSP_SD_GetCardState(0)) {
            osDelay(3);
        }

        if (HAL_SD_WriteBlocks(&hsd_sdmmc[Instance], (uint8_t *)pData, BlockIdx,
                               BlocksNbr, timeout) != HAL_OK) {
            ret = BSP_ERROR_PERIPH_FAILURE;
        }

        while (BSP_SD_GetCardState(0)) {
            osDelay(3);
        }
    }

    /* Return BSP status   */
    return ret;
}

/**
 * @brief  Reads block(s) from a specified address in an SD card, in DMA
 * mode.
 * @param  Instance   SD Instance
 * @param  pData      Pointer to the buffer that will contain the data to
 * transmit
 * @param  BlockIdx   Block index from where data is to be read
 * @param  BlocksNbr  Number of SD blocks to read
 * @retval BSP status
 */
int32_t BSP_SD_ReadBlocks_DMA(uint32_t Instance, uint32_t *pData,
                              uint32_t BlockIdx, uint32_t BlocksNbr) {
    int32_t ret = BSP_ERROR_NONE;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        while (BSP_SD_GetCardState(0)) {
            osDelay(3);
        }

        SCB_InvalidateDCache_by_Addr(pData, BLOCK_SIZE * BlocksNbr);

        HAL_StatusTypeDef status = HAL_SD_ReadBlocks_DMA(
            &hsd_sdmmc[Instance], (uint8_t *)pData, BlockIdx, BlocksNbr);

        if (status != HAL_OK) {
            DIAG(SD "error reading SD %lu, status %lu, block %lu",
                 hsd_sdmmc[Instance].ErrorCode, status, BlockIdx);
            ret = BSP_ERROR_PERIPH_FAILURE;
            return ret;
        }

        if (!semDMARX.acquire(DMA_TIMEOUT)) {
            DIAG(SD "time out waiting RX DMA");
            ret = BSP_ERROR_PERIPH_FAILURE;
        }

        while (BSP_SD_GetCardState(0)) {
            osDelay(3);
        }
    }

    /* Return BSP status   */
    return ret;
}

/**
 * @brief  Writes block(s) to a specified address in an SD card, in DMA
 * mode.
 * @param  Instance   SD Instance
 * @param  pData      Pointer to the buffer that will contain the data to
 * transmit
 * @param  BlockIdx   Block index from where data is to be written
 * @param  BlocksNbr  Number of SD blocks to write
 * @retval BSP status
 */
int32_t BSP_SD_WriteBlocks_DMA(uint32_t Instance, uint32_t *pData,
                               uint32_t BlockIdx, uint32_t BlocksNbr) {
    int32_t ret = BSP_ERROR_NONE;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        while (BSP_SD_GetCardState(0)) {
            osDelay(3);
        }

        SCB_CleanDCache_by_Addr(pData, BLOCK_SIZE * BlocksNbr);

        HAL_StatusTypeDef status = HAL_SD_WriteBlocks_DMA(
            &hsd_sdmmc[Instance], (uint8_t *)pData, BlockIdx, BlocksNbr);

        if (status != HAL_OK) {
            DIAG(SD "error writing SD %lu, status %lu, block %lu",
                 hsd_sdmmc[Instance].ErrorCode, status, BlockIdx);
            ret = BSP_ERROR_PERIPH_FAILURE;
            return ret;
        }
        if (!semDMATX.acquire(DMA_TIMEOUT)) {
            DIAG(SD "time out waiting TX DMA");
            ret = BSP_ERROR_PERIPH_FAILURE;
        }

        while (BSP_SD_GetCardState(0)) {
            osDelay(3);
        }
    }

    /* Return BSP status   */
    return ret;
}

/**
 * @brief  Reads block(s) from a specified address in an SD card, in DMA
 * mode.
 * @param  Instance   SD Instance
 * @param  pData      Pointer to the buffer that will contain the data to
 * transmit
 * @param  BlockIdx   Block index from where data is to be read
 * @param  BlocksNbr  Number of SD blocks to read
 * @retval SD status
 */
int32_t BSP_SD_ReadBlocks_IT(uint32_t Instance, uint32_t *pData,
                             uint32_t BlockIdx, uint32_t BlocksNbr) {
    int32_t ret = BSP_ERROR_NONE;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        if (HAL_SD_ReadBlocks_IT(&hsd_sdmmc[Instance], (uint8_t *)pData,
                                 BlockIdx, BlocksNbr) != HAL_OK) {
            ret = BSP_ERROR_PERIPH_FAILURE;
        }
    }

    /* Return BSP status   */
    return ret;
}

/**
 * @brief  Writes block(s) to a specified address in an SD card, in DMA
 * mode.
 * @param  Instance   SD Instance
 * @param  pData      Pointer to the buffer that will contain the data to
 * transmit
 * @param  BlockIdx   Block index from where data is to be written
 * @param  BlocksNbr  Number of SD blocks to write
 * @retval SD status
 */
int32_t BSP_SD_WriteBlocks_IT(uint32_t Instance, uint32_t *pData,
                              uint32_t BlockIdx, uint32_t BlocksNbr) {
    int32_t ret = BSP_ERROR_NONE;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        if (HAL_SD_WriteBlocks_IT(&hsd_sdmmc[Instance], (uint8_t *)pData,
                                  BlockIdx, BlocksNbr) != HAL_OK) {
            ret = BSP_ERROR_PERIPH_FAILURE;
        }
    }

    /* Return BSP status   */
    return ret;
}

/**
 * @brief  Erases the specified memory area of the given SD card.
 * @param  Instance   SD Instance
 * @param  BlockIdx   Block index from where data is to be
 * @param  BlocksNbr  Number of SD blocks to erase
 * @retval SD status
 */
int32_t BSP_SD_Erase(uint32_t Instance, uint32_t BlockIdx, uint32_t BlocksNbr) {
    int32_t ret = BSP_ERROR_NONE;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        if (HAL_SD_Erase(&hsd_sdmmc[Instance], BlockIdx,
                         BlockIdx + BlocksNbr) != HAL_OK) {
            ret = BSP_ERROR_PERIPH_FAILURE;
        }
    }

    /* Return BSP status   */
    return ret;
}

/**
 * @brief  Gets the current SD card data status.
 * @param  Instance  SD Instance
 * @retval Data transfer state.
 *          This value can be one of the following values:
 *            @arg  SD_TRANSFER_OK: No data transfer is acting
 *            @arg  SD_TRANSFER_BUSY: Data transfer is acting
 */
int32_t BSP_SD_GetCardState(uint32_t Instance) {
    return (int32_t)((HAL_SD_GetCardState(&hsd_sdmmc[Instance]) ==
                      HAL_SD_CARD_TRANSFER)
                         ? SD_TRANSFER_OK
                         : SD_TRANSFER_BUSY);
}

/**
 * @brief  Get SD information about specific SD card.
 * @param  Instance  SD Instance
 * @param  CardInfo  Pointer to HAL_SD_CardInfoTypedef structure
 * @retval BSP status
 */
int32_t BSP_SD_GetCardInfo(uint32_t Instance, BSP_SD_CardInfo *CardInfo) {
    int32_t ret = BSP_ERROR_NONE;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        if (HAL_SD_GetCardInfo(&hsd_sdmmc[Instance], CardInfo) != HAL_OK) {
            ret = BSP_ERROR_PERIPH_FAILURE;
        }
    }
    /* Return BSP status */
    return ret;
}

/**
 * @brief  Get SD CID about specific SD card.
 * @param  Instance  SD Instance
 * @param  CardInfo  Pointer to HAL_SD_CardCIDTypeDef structure
 * @retval BSP status
 */
int32_t BSP_SD_GetCardCID(uint32_t Instance, BSP_SD_CardCID *CardCID) {
    int32_t ret = BSP_ERROR_NONE;

    if (Instance >= SD_INSTANCES_NBR) {
        ret = BSP_ERROR_WRONG_PARAM;
    } else {
        if (HAL_SD_GetCardCID(&hsd_sdmmc[Instance], CardCID) != HAL_OK) {
            ret = BSP_ERROR_PERIPH_FAILURE;
        }
    }
    /* Return BSP status */
    return ret;
}

#if !defined(USE_HAL_SD_REGISTER_CALLBACKS) ||                                 \
    (USE_HAL_SD_REGISTER_CALLBACKS == 0)
/**
 * @brief SD Abort callbacks
 * @param hsd  SD handle
 * @retval None
 */
void HAL_SD_AbortCallback(SD_HandleTypeDef *hsd) {
    BSP_SD_AbortCallback((hsd == &hsd_sdmmc[0]) ? 0UL : 1UL);
}

/**
 * @brief Tx Transfer completed callbacks
 * @param hsd  SD handle
 * @retval None
 */
void HAL_SD_TxCpltCallback(SD_HandleTypeDef *hsd) {
    BSP_SD_WriteCpltCallback((hsd == &hsd_sdmmc[0]) ? 0UL : 1UL);
}

/**
 * @brief Rx Transfer completed callbacks
 * @param hsd  SD handle
 * @retval None
 */
void HAL_SD_RxCpltCallback(SD_HandleTypeDef *hsd) {
    BSP_SD_ReadCpltCallback((hsd == &hsd_sdmmc[0]) ? 0UL : 1UL);
}

#if (USE_SD_TRANSCEIVER != 0U)
/**
 * @brief  Enable the SD Transceiver 1.8V Mode Callback.
 */
void HAL_SD_DriveTransciver_1_8V_Callback(FlagStatus status) {
#if (USE_BSP_IO_CLASS > 0U)
    if (status == SET) {
        BSP_IO_WritePin(0, SD_LDO_SEL_PIN, IO_PIN_SET);
    } else {
        BSP_IO_WritePin(0, SD_LDO_SEL_PIN, IO_PIN_RESET);
    }
#endif
}
#endif
#endif /* !defined (USE_HAL_SD_REGISTER_CALLBACKS) ||                          \
          (USE_HAL_SD_REGISTER_CALLBACKS == 0)   */

/**
 * @brief  This function handles pin detection interrupt request.
 * @param  Instance  SD Instance
 * @retval None
 */
void BSP_SD_DETECT_IRQHandler(uint32_t Instance) {
    HAL_EXTI_IRQHandler(&hsd_exti[Instance]);
}

/**
 * @brief  This function handles SDMMC interrupt requests.
 * @param  Instance  SD Instance
 * @retval None
 */
void BSP_SD_IRQHandler(uint32_t Instance) {
    HAL_SD_IRQHandler(&hsd_sdmmc[Instance]);
}

/**
 * @brief BSP SD Abort callbacks
 * @param  Instance     SD Instance
 * @retval None
 */
__weak void BSP_SD_AbortCallback(uint32_t Instance) {
    /* Prevent unused argument(s) compilation warning */
    UNUSED(Instance);
}

/**
 * @brief BSP Tx Transfer completed callbacks
 * @param  Instance     SD Instance
 * @retval None
 */
__weak void BSP_SD_WriteCpltCallback(uint32_t Instance) { semDMATX.release(); }

/**
 * @brief BSP Rx Transfer completed callbacks
 * @param  Instance     SD Instance
 * @retval None
 */
__weak void BSP_SD_ReadCpltCallback(uint32_t Instance) { semDMARX.release(); }

/**
 * @}
 */

/** @defgroup STM32H747I_DISCO_SD_Private_Functions Private Functions
 * @{
 */
#if (USE_HAL_SD_REGISTER_CALLBACKS == 1)
/**
 * @brief SD Abort callbacks
 * @param hsd  SD handle
 * @retval None
 */
static void SD_AbortCallback(SD_HandleTypeDef *hsd) {
    BSP_SD_AbortCallback((hsd == &hsd_sdmmc[0]) ? 0UL : 1UL);
}

/**
 * @brief Tx Transfer completed callbacks
 * @param hsd  SD handle
 * @retval None
 */
static void SD_TxCpltCallback(SD_HandleTypeDef *hsd) {
    BSP_SD_WriteCpltCallback((hsd == &hsd_sdmmc[0]) ? 0UL : 1UL);
}

/**
 * @brief Rx Transfer completed callbacks
 * @param hsd  SD handle
 * @retval None
 */
static void SD_RxCpltCallback(SD_HandleTypeDef *hsd) {
    BSP_SD_ReadCpltCallback((hsd == &hsd_sdmmc[0]) ? 0UL : 1UL);
}
#endif

/**
 * @brief  SD EXTI line detection callbacks.
 * @retval None
 */
static void SD_EXTI_Callback(void) { BSP_SD_DetectCallback(0); }

/**
 * @brief  Initializes the SD MSP.
 * @param  hsd  SD handle
 * @retval None
 */
static void SD_MspInit(SD_HandleTypeDef *hsd) {
    GPIO_InitTypeDef gpio_init_structure;
#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")

    /* SD pins are in conflict with Camera pins on the Disco board
    therefore Camera must be power down before using the BSP SD
    To power down the camera , Set GPIOJ pin 14 to high
    */

    /* Enable GPIO J clock */
    __HAL_RCC_GPIOJ_CLK_ENABLE();

    gpio_init_structure.Pin = GPIO_PIN_14;
    gpio_init_structure.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init_structure.Pull = GPIO_NOPULL;
    gpio_init_structure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOJ, &gpio_init_structure);

    /* Set the camera POWER_DOWN pin (active high) */
    HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_14, GPIO_PIN_SET);

    /* Enable SDIO clock */
    __HAL_RCC_SDMMC1_CLK_ENABLE();

    /* Enable GPIOs clock */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    /* Common GPIO configuration */
    gpio_init_structure.Mode = GPIO_MODE_AF_PP;
    gpio_init_structure.Pull = GPIO_PULLUP;
    gpio_init_structure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio_init_structure.Alternate = GPIO_AF12_SDIO1;

    /**SDMMC1 GPIO Configuration
     PC10     ------> SDMMC1_D2
     PC11     ------> SDMMC1_D3
     PC12     ------> SDMMC1_CK
     PD2     ------> SDMMC1_CMD
     PC8     ------> SDMMC1_D0
     PC9     ------> SDMMC1_D1
     */
    gpio_init_structure.Pin =
        GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12;

    HAL_GPIO_Init(GPIOC, &gpio_init_structure);

    /* GPIOD configuration */
    gpio_init_structure.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOD, &gpio_init_structure);

    /* NVIC configuration for SDIO interrupts */
    HAL_NVIC_SetPriority(SDMMC1_IRQn, BSP_SD_IT_PRIORITY, 0);
    HAL_NVIC_EnableIRQ(SDMMC1_IRQn);
#endif
#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")
    /* Peripheral clock enable */
    __HAL_RCC_SDMMC2_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    /**SDMMC2 GPIO Configuration
    PB4 (NJTRST)     ------> SDMMC2_D3
    PD6     ------> SDMMC2_CK
    PB3 (JTDO/TRACESWO)     ------> SDMMC2_D2
    PD7     ------> SDMMC2_CMD
    PB15     ------> SDMMC2_D1
    PB14     ------> SDMMC2_D0
    */
    gpio_init_structure.Pin =
        GPIO_PIN_4 | GPIO_PIN_3 | GPIO_PIN_15 | GPIO_PIN_14;
    gpio_init_structure.Mode = GPIO_MODE_AF_PP;
    gpio_init_structure.Pull = GPIO_NOPULL;
    gpio_init_structure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio_init_structure.Alternate = GPIO_AF9_SDIO2;
    HAL_GPIO_Init(GPIOB, &gpio_init_structure);

    gpio_init_structure.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    gpio_init_structure.Mode = GPIO_MODE_AF_PP;
    gpio_init_structure.Pull = GPIO_NOPULL;
    gpio_init_structure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio_init_structure.Alternate = GPIO_AF11_SDIO2;
    HAL_GPIO_Init(GPIOD, &gpio_init_structure);

    HAL_NVIC_SetPriority(SDMMC2_IRQn, 12, 0);
    HAL_NVIC_EnableIRQ(SDMMC2_IRQn);
#endif
}

/**
 * @brief  DeInitializes the SD MSP.
 * @param  hsd  SD handle
 * @retval None
 */
static void SD_MspDeInit(SD_HandleTypeDef *hsd) {
    GPIO_InitTypeDef gpio_init_structure;

    if (hsd == &hsd_sdmmc[0]) {
        HAL_NVIC_DisableIRQ(SDMMC1_IRQn);

        /* DeInit GPIO pins can be done in the application
        (by surcharging this __weak function) */

        /* Disable SDMMC1 clock */
        __HAL_RCC_SDMMC1_CLK_DISABLE();

        /* GPIOJ configuration */
        gpio_init_structure.Pin = GPIO_PIN_14;
        HAL_GPIO_DeInit(GPIOJ, gpio_init_structure.Pin);

        /* GPIOC configuration */
        gpio_init_structure.Pin =
            GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12;

        HAL_GPIO_DeInit(GPIOC, gpio_init_structure.Pin);

        /* GPIOD configuration */
        gpio_init_structure.Pin = GPIO_PIN_2;
        HAL_GPIO_DeInit(GPIOD, gpio_init_structure.Pin);
    }
}

Error init_detect_pin_tim() {
    uint32_t latency;
    HAL_RCC_GetClockConfig(&clkConfig, &latency);

    auto apb1Prescaler = clkConfig.APB1CLKDivider;

    auto pclk1Freq = HAL_RCC_GetPCLK1Freq();

    uint32_t timClk;
    switch (apb1Prescaler) {
    case RCC_APB1_DIV1:
        timClk = pclk1Freq;
        break;
    case RCC_APB1_DIV2:
        timClk = 2 * pclk1Freq;
        break;
    default:
        return InternalHardwareError;
    }

    auto timPrescaler =
        static_cast<uint32_t>((timClk / 10000) - 1); // 10 kHz clock

    PIN_DETECT_CLK_EN();

    pin_detect_tim_handle.Instance = PIN_DETECT_TIM;
    pin_detect_tim_handle.Init.Period = PIN_DETECT_PERIOD;
    pin_detect_tim_handle.Init.Prescaler = timPrescaler;
    pin_detect_tim_handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    pin_detect_tim_handle.Init.CounterMode = TIM_COUNTERMODE_UP;
    if (HAL_TIM_Base_Init(&pin_detect_tim_handle) != HAL_OK) {
        return InternalHardwareError;
    }

    __HAL_TIM_UIFREMAP_DISABLE(&pin_detect_tim_handle);

    HAL_NVIC_SetPriority(PIN_DETECT_IRQ, 15, 0);

    for (unsigned char i = 0; i < 28; i++) {
        HAL_TIM_RegisterCallback(&pin_detect_tim_handle,
                                 static_cast<HAL_TIM_CallbackIDTypeDef>(i),
                                 &dummy_callback);
    }

    return Success;
}

void start_detect_pin_suppression() {
    HAL_TIM_RegisterCallback(&pin_detect_tim_handle,
                             HAL_TIM_PERIOD_ELAPSED_CB_ID,
                             &detect_pin_suppression_callback);
    __HAL_TIM_ENABLE_IT(&pin_detect_tim_handle, TIM_IT_UPDATE);

    HAL_NVIC_EnableIRQ(PIN_DETECT_IRQ);

    __HAL_TIM_SET_COUNTER(&pin_detect_tim_handle, 0);

    HAL_TIM_Base_Start(&pin_detect_tim_handle);
}

void dummy_callback(TIM_HandleTypeDef * /*handle*/) {}

void detect_pin_suppression_callback(TIM_HandleTypeDef * /*handle*/) {
    stop_counter();
    HAL_NVIC_EnableIRQ((IRQn_Type)(SD_DETECT_EXTI_IRQn));
    detectPinStatus = DetectPinStatus::STABLE;
    DIAG(SD "detect pin enabled again");
}

void detect_pin_check_stability() {
    HAL_TIM_RegisterCallback(&pin_detect_tim_handle,
                             HAL_TIM_PERIOD_ELAPSED_CB_ID,
                             &detect_pin_check_stability_callback);
    __HAL_TIM_ENABLE_IT(&pin_detect_tim_handle, TIM_IT_UPDATE);

    HAL_NVIC_EnableIRQ(PIN_DETECT_IRQ);

    __HAL_TIM_SET_COUNTER(&pin_detect_tim_handle, 0);

    HAL_TIM_Base_Start(&pin_detect_tim_handle);
}

void detect_pin_check_stability_callback(TIM_HandleTypeDef * /*handle*/) {
    stop_counter();
    detectPinStatus = DetectPinStatus::STABLE;
    semDetect.release();
    DIAG(SD "SD Inserted");
}

void carbon_hw_us_pin_detect_tim_isr() {
    HAL_TIM_IRQHandler(&pin_detect_tim_handle);
}

void stop_counter() {
    __HAL_TIM_DISABLE_IT(&pin_detect_tim_handle, TIM_IT_UPDATE);
    HAL_NVIC_DisableIRQ(PIN_DETECT_IRQ);
    HAL_NVIC_ClearPendingIRQ(PIN_DETECT_IRQ);
    HAL_TIM_Base_Stop(&pin_detect_tim_handle);
}
}
