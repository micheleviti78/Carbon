/**
 ******************************************************************************
 * @file           web_server_thread.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Jan. 2027
 * @brief          HTTP server thread for Carbon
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

#include <carbon/web_server.hpp>
#include <carbon/web_server_thread.hpp>

WebServer::WebServer()
    : Thread("web_server", osPriorityNormal, configMINIMAL_STACK_SIZE * 64) {}

void WebServer::run() {
    const err_t err = CARBON::webServerRun();

    if (err != ERR_OK) {
        RAW_DIAG("HTTP server stopped: %d", err);
    }
}