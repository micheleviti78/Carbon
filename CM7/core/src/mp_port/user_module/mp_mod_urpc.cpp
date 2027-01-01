/**
 ******************************************************************************
 * @file           mp_mod_urpc.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026 
 * @brief          micropython uprc module implementation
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

using namespace CARBON;

extern "C" {

bool uprcEcho(const char *str, uint32_t size, char *str_res) {
    auto future = getURPC().request(
        uRPC_FUNCTION_ID::ECHO,
        const_cast<uint8_t *>(reinterpret_cast<const uint8_t *>(str)),
        static_cast<uint32_t>(size));
    if (!future.hasValue()) {
        DIAG(uRPC_DIAG "uRPC request failed");
        return false;
    }

    future.value().wait();

    auto buffer = future.value().get();

    if (!buffer.data() || buffer.getSize() != size) {
        DIAG(uRPC_DIAG "uRPC returned an empty buffer or of wrong size");
        return false;
    }

    for (uint32_t i = 0; i < size; i++) {
        str_res[i] = buffer[i];
    }

    return true;
}
}