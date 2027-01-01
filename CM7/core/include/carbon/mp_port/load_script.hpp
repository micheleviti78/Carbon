/**
 ******************************************************************************
 * @file           load_script.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          load python script into ram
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

#include <carbon/result.hpp>
#include <carbon/unique_buffer.hpp>

Result<CARBON::UniqueBuffer> load_script(const char *filename);
