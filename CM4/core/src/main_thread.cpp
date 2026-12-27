/**
 ******************************************************************************
 * @file           main_thread.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          CM4 main thread class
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

#include <carbon/main_thread.hpp>
#include <carbon/pin.hpp>
#include <carbon/urpc.hpp>

#include <cmsis_os.h>

MainThread::MainThread()
    : Thread("main_thread", osPriorityNormal, configMINIMAL_STACK_SIZE * 5) {}

void MainThread::run() {
    auto &uRPC = CARBON::getURPC();

    if (!uRPC.init()) {
        DIAG(uRPC_DIAG "uRPC instance not initialized");
    } else {
        DIAG(uRPC_DIAG "uRPC instance, initialized, starting");
        uRPC.start();
    }

    while (1) {
        BSP_LED_Toggle(LED_BLUE);
        osDelay(500);
    }
}
