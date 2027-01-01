/**
 ******************************************************************************
 * @file           main.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Jan. 2022
 * @brief          CM7 main program body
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

/* Includes ------------------------------------------------------------------*/
#include <carbon/diag.hpp>
#include <carbon/pin.hpp>

#include <stm32h7xx_hal.h>

#ifdef STM32H747_DISCO
#pragma message(">>> Building for STM32H747-DISCO <<<")
#define SDRAM_SIZE_BYTES (32UL * 1024UL * 1024UL)
#endif

#ifdef PORTENTA_H7
#pragma message(">>> Building for PORTENTA H7 <<<")
#define SDRAM_SIZE_BYTES (8UL * 1024UL * 1024UL)
#endif

#define SDRAM_SIZE_WORDS (SDRAM_SIZE_BYTES / sizeof(uint32_t))

static uint32_t testBuf[SDRAM_SIZE_WORDS]
    __attribute__((aligned(32), section(".sdram_test")));

extern "C" {

static bool SDRAM_TestWalkingBits(volatile uint32_t *mem, size_t words) {
    const size_t locations[] = {0, words / 2, words - 1};

    for (size_t loc : locations) {
        for (uint32_t bit = 0; bit < 32; bit++) {
            uint32_t pattern = 1UL << bit;

            mem[loc] = pattern;
            __DSB();

            if (mem[loc] != pattern) {
                RAW_DIAG(
                    "Walking 1 failed: address=%p expected=%08lx got=%08lx",
                    (void *)&mem[loc], (unsigned long)pattern,
                    (unsigned long)mem[loc]);
                return false;
            }

            pattern = ~pattern;

            mem[loc] = pattern;
            __DSB();

            if (mem[loc] != pattern) {
                RAW_DIAG("Walking 0 failed: address=%p", (void *)&mem[loc]);
                return false;
            }
        }
    }

    return true;
}

static bool SDRAM_TestPattern(volatile uint32_t *mem, size_t words,
                              uint32_t pattern) {
    // Write pass
    for (size_t i = 0; i < words; i++) {
        mem[i] = pattern;
    }

    __DSB();

    // Read/verify pass
    for (size_t i = 0; i < words; i++) {
        uint32_t value = mem[i];

        if (value != pattern) {
            RAW_DIAG("Pattern test failed at %p: expected=%08lx got=%08lx",
                     (void *)&mem[i], (unsigned long)pattern,
                     (unsigned long)value);
            return false;
        }
    }

    return true;
}

static bool SDRAM_TestAddress(volatile uint32_t *mem, size_t words) {
    // Write address-dependent pattern
    for (size_t i = 0; i < words; i++) {
        mem[i] = (uint32_t)i ^ 0xA5A55A5AUL;
    }

    __DSB();

    // Verify
    for (size_t i = 0; i < words; i++) {
        uint32_t expected = (uint32_t)i ^ 0xA5A55A5AUL;
        uint32_t value = mem[i];

        if (value != expected) {
            RAW_DIAG("Address test failed at %p: expected=%08lx got=%08lx",
                     (void *)&mem[i], (unsigned long)expected,
                     (unsigned long)value);
            return false;
        }
    }

    // Repeat with inverted address-dependent pattern
    for (size_t i = 0; i < words; i++) {
        mem[i] = ~((uint32_t)i ^ 0xA5A55A5AUL);
    }

    __DSB();

    for (size_t i = 0; i < words; i++) {
        uint32_t expected = ~((uint32_t)i ^ 0xA5A55A5AUL);
        uint32_t value = mem[i];

        if (value != expected) {
            RAW_DIAG("Inverted address test failed at %p", (void *)&mem[i]);
            return false;
        }
    }

    return true;
}

#include <stddef.h>
#include <stdint.h>

static uint32_t SDRAM_Random(uint32_t x) {
    // Deterministic integer hash
    x ^= x >> 16;
    x *= 0x7FEB352DUL;
    x ^= x >> 15;
    x *= 0x846CA68BUL;
    x ^= x >> 16;
    return x;
}

static uint32_t SDRAM_Pattern(size_t index, uint32_t seed) {
    return SDRAM_Random((uint32_t)index ^ seed);
}

static bool SDRAM_TestRandom(volatile uint32_t *mem, size_t words,
                             uint32_t seed, bool inverted) {
    for (size_t i = 0; i < words; i++) {
        uint32_t value = SDRAM_Pattern(i, seed);

        if (inverted)
            value = ~value;

        mem[i] = value;
    }

    __DSB();

    for (size_t i = 0; i < words; i++) {
        uint32_t expected = SDRAM_Pattern(i, seed);

        if (inverted)
            expected = ~expected;

        uint32_t actual = mem[i];

        if (actual != expected) {
            RAW_DIAG("SDRAM ERROR: addr=%p expected=%08lX actual=%08lX\r\n",
                     (void *)&mem[i], (unsigned long)expected,
                     (unsigned long)actual);

            return false;
        }
    }

    return true;
}

#define SDRAM_STRESS_DURATION_MS (60UL * 60UL * 1000UL)

static bool SDRAM_StressTest(volatile uint32_t *mem, size_t words) {
    const uint32_t seeds[] = {0x12345678, 0x87654321, 0xDEADBEEF, 0xCAFEBABE,
                              0xA5A55A5A};

    uint32_t start = HAL_GetTick();
    uint32_t iteration = 0;

    RAW_DIAG("Starting SDRAM stress test...\r\n");

    while ((uint32_t)(HAL_GetTick() - start) < SDRAM_STRESS_DURATION_MS) {
        uint32_t seed = seeds[iteration % 5];

        RAW_DIAG("Iteration %lu, seed=%08lX\r\n", (unsigned long)iteration,
                 (unsigned long)seed);

        if (!SDRAM_TestRandom(mem, words, seed, false))
            return false;

        if (!SDRAM_TestRandom(mem, words, seed, true))
            return false;

        iteration++;

        // Optional watchdog refresh
        // HAL_IWDG_Refresh(&hiwdg);
    }

    RAW_DIAG("SDRAM STRESS TEST PASSED. Iterations: %lu\r\n",
             (unsigned long)iteration);

    return true;
}

int main(void) {
    RAW_DIAG("==================================");
    RAW_DIAG("       SDRAM MEMORY TEST");
    RAW_DIAG("==================================");

    RAW_DIAG("SDRAM base: %p", (void *)testBuf);
    RAW_DIAG("SDRAM size: %lu bytes", (unsigned long)SDRAM_SIZE_BYTES);

    RAW_DIAG("SDRAM words: %lu", (unsigned long)SDRAM_SIZE_WORDS);

    volatile uint32_t *mem = testBuf;

    RAW_DIAG("Starting walking-bit test...");

    if (!SDRAM_TestWalkingBits(mem, SDRAM_SIZE_WORDS))
        goto test_failed;

    RAW_DIAG("Walking-bit test PASSED");

    RAW_DIAG("Testing all zeros...");

    if (!SDRAM_TestPattern(mem, SDRAM_SIZE_WORDS, 0x00000000UL))
        goto test_failed;

    RAW_DIAG("Testing all ones...");

    if (!SDRAM_TestPattern(mem, SDRAM_SIZE_WORDS, 0xFFFFFFFFUL))
        goto test_failed;

    RAW_DIAG("Testing alternating bits...");

    if (!SDRAM_TestPattern(mem, SDRAM_SIZE_WORDS, 0xAAAAAAAAUL))
        goto test_failed;

    if (!SDRAM_TestPattern(mem, SDRAM_SIZE_WORDS, 0x55555555UL))
        goto test_failed;

    RAW_DIAG("Testing address-dependent patterns...");

    if (!SDRAM_TestAddress(mem, SDRAM_SIZE_WORDS))
        goto test_failed;

    RAW_DIAG("==================================");
    RAW_DIAG("       SDRAM TEST PASSED!         ");
    RAW_DIAG("==================================");

    RAW_DIAG("==================================");
    RAW_DIAG("       STRESS TEST START          ");
    RAW_DIAG("==================================");

    SDRAM_StressTest(testBuf, SDRAM_SIZE_WORDS);

    while (1) {
        // Blink LED
        HAL_Delay(500);
    }

test_failed:

    RAW_DIAG("==================================");
    RAW_DIAG("       SDRAM TEST FAILED!");
    RAW_DIAG("==================================");

    while (1) {
        // Error indication
        HAL_Delay(100);
    }
}
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line) {}
#endif /* USE_FULL_ASSERT */
