/**
 ******************************************************************************
 * @file           web_server.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Jan. 2027
 * @brief          HTTP server for Carbon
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

#include <lwip/err.h>

namespace CARBON {

/**
 * @brief Runs the HTTP server on TCP port 80.
 *
 * Blocking function. Run in a dedicated thread.
 */
err_t webServerRun();

} // namespace CARBON
