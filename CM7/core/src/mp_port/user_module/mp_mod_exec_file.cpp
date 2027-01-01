/**
 ******************************************************************************
 * @file           mp_mod_urpc.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          micropython file execution implementation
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

#include <carbon/urpc.hpp>

#include <carbon/mp_port/load_script.hpp>
#include <carbon/mp_port/mpcarbon.h>

using namespace CARBON;

extern "C" {

bool execFile(const char *str) {
    auto result = load_script(str);

    if (!result.hasValue() || !result.value()) {
        DIAG(MP "loading script %s failed", str);
        return false;
    }

    DIAG(MP "executing %s script", str);
    bool success = mp_carbon_exec_str(
        reinterpret_cast<const char *>(result.value().data()));
    if (!success) {
        DIAG(MP "execution of script %s failed", str);
        return false;
    }
    DIAG(MP "script %s execution successfully terminated", str);
    return true;
}
}