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

#pragma once

#include <carbon/thread.hpp>
class WebServer : public Thread {
public:
    WebServer();
    ~WebServer() = default;

protected:
    void run() override;
};