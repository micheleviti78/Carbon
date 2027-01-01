/**
 ******************************************************************************
 * @file           main_thread.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          CM4 main thread class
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

#include <carbon/main_thread.hpp>
#include <carbon/pin.hpp>
#include <carbon/urpc.hpp>

#include <cstring>

#include <cmsis_os.h>

constexpr const char *CM4_TO_CM7_ECHO_TEST = "CM4_TO_CM7_ECHO_TEST";

MainThread::MainThread()
    : Thread("main_thread", osPriorityNormal, configMINIMAL_STACK_SIZE * 5) {}

void MainThread::run() {
    {
        auto &uRPC = CARBON::getURPC();

        size_t size = strlen(CM4_TO_CM7_ECHO_TEST);

        auto future = uRPC.request(CARBON::uRPC_FUNCTION_ID::ECHO,
                                   CM4_TO_CM7_ECHO_TEST, size + 1);

        if (future.hasValue()) {
            DIAG(uRPC_DIAG "testing uRPC ECHO");
            future.value().wait();
            auto buffer = future.value().get();
            if (std::strcmp(reinterpret_cast<const char *>(buffer.data()),
                            CM4_TO_CM7_ECHO_TEST) == 0) {
                DIAG(uRPC_DIAG "uRPC ECHO successfully tested");
            } else {
                DIAG(uRPC_DIAG "uRPC ECHO error: strings do not match %s",
                     reinterpret_cast<const char *>(buffer.data()));
                DIAG(uRPC_DIAG "string length %lu", buffer.getSize());
            }
        } else {
            DIAG(uRPC_DIAG "uRPC ECHO error");
        }
    }

    while (1) {
        BSP_LED_Toggle(LED_BLUE);
        osDelay(500);
    }
}
