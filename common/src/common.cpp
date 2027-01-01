/**
 ******************************************************************************
 * @file           common.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Jul. 2024
 * @brief          DISCO-STM32H747 common macros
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

#include <carbon/common.hpp>
#include <carbon/irq.hpp>
#include <cstring>

extern "C" {
void carbon_assert(unsigned long line, const char *filename,
                   const char *message) {

    CARBON::IRQ::lockRecursive();
    RAW_DIAG("Assertion \"%s\" failed at line %lu in %s\n", message, line,
             filename);
    __asm volatile("BKPT #0\n");
    while (true) {
    }
}

bool copyOut(const uint8_t *ptr1, size_t len1, const uint8_t *ptr2, size_t len2,
             size_t offset, void *destination, size_t size) {
    const size_t totalSize = len1 + len2;

    if (offset > totalSize || size > totalSize - offset)
        return false;

    if (size == 0)
        return true;

    uint8_t *dst = static_cast<uint8_t *>(destination);

    // Requested range starts in segment 1.
    if (offset < len1) {
        size_t firstPart = len1 - offset;

        if (firstPart > size)
            firstPart = size;

        memcpy(dst, ptr1 + offset, firstPart);

        size -= firstPart;
        dst += firstPart;
        offset = 0;
    } else {
        offset -= len1;
    }

    // Remaining bytes are in segment 2.
    if (size > 0) {
        memcpy(dst, ptr2 + offset, size);
    }

    return true;
}
}