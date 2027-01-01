/**
 ******************************************************************************
 * @file           main_thread.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Nov. 2022
 * @brief          CM7 main thread class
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

#include <carbon/diag_thread.hpp>
#include <carbon/display_matrix_spi.hpp>
#include <carbon/ftp_thread.hpp>
#include <carbon/main_thread.hpp>
#include <carbon/mp_thread.h>
#include <carbon/pin.hpp>
#include <carbon/sd_thread.hpp>
#include <carbon/tcp_test_thread.hpp>
#include <carbon/trace_thread.hpp>
#include <carbon/urpc.hpp>
#include <carbon/web_server_thread.hpp>

#include <cstring>

#include <cmsis_os.h>

constexpr const char *CM7_TO_CM4_ECHO_TEST = "CM7_TO_CM4_ECHO_TEST";

#if 0
static uint32_t buffer1 __attribute__((aligned(4))) = 0xA5A5A5A5;
static uint32_t buffer2 __attribute__((aligned(4))) = 0xAABBCCDD;
static uint32_t buffer3 __attribute__((aligned(4))) = 0xFFEEDDCC;
#endif

static DiagThread diagThread;
#ifdef FREERTOS_USE_TRACE
static TraceThread traceThread;
#endif
static SDThread sdThread;
static FTPThread ftpThread;
static TCPTestThread tcpTestThread;
static WebServer webServer;

extern "C" {
void netif_config(void);
void start_micropython();
}

MainThread::MainThread()
    : Thread("main_thread", osPriorityNormal, configMINIMAL_STACK_SIZE * 10) {}

void MainThread::run() {
    diagThread.start();

    netif_config();

#ifdef FREERTOS_USE_TRACE
    traceThread.start();
#endif
#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
    /*init matrix display spi*/
    if (getDisplayMatrixSpi().init()) {
        Error_Handler();
    }
#if 0
    if (getDisplayMatrixSpi().DMATransmit(&buffer1, 1))
        DIAG(SYSTEM_DIAG "error transmitting the data");
    if (getDisplayMatrixSpi().DMATransmit(&buffer2, 1))
        DIAG(SYSTEM_DIAG "error transmitting the data");
    if (getDisplayMatrixSpi().DMATransmit(&buffer3, 1))
        DIAG(SYSTEM_DIAG "error transmitting the data");
#endif
#endif
    sdThread.start();

    osDelay(200);

    start_micropython();

    ftpThread.start();

    {
        auto &uRPC = CARBON::getURPC();

        size_t size = strlen(CM7_TO_CM4_ECHO_TEST);

        auto future = uRPC.request(CARBON::uRPC_FUNCTION_ID::ECHO,
                                   CM7_TO_CM4_ECHO_TEST, size + 1);

        if (future.hasValue()) {
            DIAG(uRPC_DIAG "testing uRPC ECHO");
            future.value().wait();
            auto buffer = future.value().get();
            if (std::strcmp(reinterpret_cast<const char *>(buffer.data()),
                            CM7_TO_CM4_ECHO_TEST) == 0) {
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

    webServer.start();

    DIAG(SYSTEM_DIAG "HTTP server started");

#if 0
        tcpTestThread.start();
#endif
    while (1) {
        BSP_LED_Toggle(LED_GREEN);
        osDelay(1000);
    }
}
