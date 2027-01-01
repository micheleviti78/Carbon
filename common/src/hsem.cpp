/**
 ******************************************************************************
 * @file           hsem.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Oct. 2022
 * @brief          DISCO-STM32H747 hardware semaphore for IPC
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
#include <carbon/hsem.hpp>

namespace CARBON {

HSEMSpinLock<HSEM_ID::InitSync> hSemInitSync;
HSEMSpinLock<HSEM_ID::Trace> hsemTrace;
HSEMSpinLock<HSEM_ID::uRPCCM7Notification> hsemURPCCM7Notification;
HSEMSpinLock<HSEM_ID::uRPCCM4Notification> hsemURPCCM4Notification;
HSEMSpinLock<HSEM_ID::uRPCCM7Buffer> hsemURPCCM7Buffer;
HSEMSpinLock<HSEM_ID::uRPCCM4Buffer> hsemURPCCM4Buffer;

} // namespace CARBON

using namespace CARBON;

extern "C" {

__weak void hsem_notify_isr(uint32_t /*mask*/) {}

void hsem_isr(void) {
    auto semMask = uint32_t{HSEM_COMMON->MISR};
    HSEM_COMMON->ICR = semMask;
    hsem_notify_isr(semMask);
}

void hsemNVIC(void);

void hsemInit() {
    __HAL_RCC_HSEM_CLK_ENABLE();
    hsemNVIC();
}
}
