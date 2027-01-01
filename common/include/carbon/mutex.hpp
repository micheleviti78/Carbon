/**
 ******************************************************************************
 * @file           semaphore
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          c++ wrapper for mutex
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

#include <carbon/common.hpp>
#include <carbon/diag.hpp>
#include <carbon/irq.hpp>

#include <cmsis_os.h>

#include <stm32h7xx.h>

class Mutex {
public:
    Mutex() : isInit_(false) {}

    virtual ~Mutex() = default;

    PREVENT_COPY(Mutex)

    virtual void init() {
        CARBON::IRQ::lockRecursive();
        if (!isInit_) {
            osMutexDef(mutex_);
            mutex_ = osMutexCreate(osMutex(mutex_));
            ASSERT(mutex_ != NULL);
            isInit_ = true;
        }
        CARBON::IRQ::unLockRecursive();
    };

    bool get(uint32_t timeout = osWaitForever) {
        ASSERT(isInit_);
        return osMutexWait(mutex_, timeout) == osOK;
    }

    bool release() {
        ASSERT(isInit_);
        return osMutexRelease(mutex_) == osOK;
    }

    virtual void deinit() {
        CARBON::IRQ::lockRecursive();
        if (isInit_ && mutex_) {
            osMutexDelete(mutex_);
            mutex_ = nullptr;
            isInit_ = false;
        }
        CARBON::IRQ::unLockRecursive();
    }

protected:
    bool isInit_;
    osMutexId mutex_;
};