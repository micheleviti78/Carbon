cmake_minimum_required(VERSION 3.15)
project(MainProject)

option(PORTENTA_H7 "Build for Arduino Portenta H7" OFF)
option(STM32H747_DISCO "Build for STM32H747-DISCO" OFF)
option(SDRAM_TEST "Running SDRAM Test" OFF)

# Hardware selection
if(PORTENTA_H7 AND STM32H747_DISCO)
    message(FATAL_ERROR "Select only one hardware target!")
elseif(NOT PORTENTA_H7 AND NOT STM32H747_DISCO)
    message(FATAL_ERROR "No hardware target selected! Select PORTENTA_H7 or STM32H747_DISCO.")
endif()

if(PORTENTA_H7)
    message(STATUS "Selected hardware: PORTENTA H7")
else()
    message(STATUS "Selected hardware: STM32H747-DISCO")
endif()

# --- (CM7) ---
set(CM7_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/CM7")
set(CM7_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/CM7")

add_custom_target(Build_CM7 ALL
    COMMAND ${CMAKE_COMMAND} -S "${CM7_SRC_DIR}" -B "${CM7_BUILD_DIR}" -DSDRAM_TEST=${SDRAM_TEST} -DPORTENTA_H7=${PORTENTA_H7} -DSTM32H747_DISCO=${STM32H747_DISCO}
    COMMAND ${CMAKE_COMMAND} --build "${CM7_BUILD_DIR}"
    COMMENT "Building CM7 project"
)

# --- (CM4) ---
set(CM4_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/CM4")
set(CM4_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/CM4")

add_custom_target(Build_CM4 ALL
    COMMAND ${CMAKE_COMMAND} -S "${CM4_SRC_DIR}" -B "${CM4_BUILD_DIR}" -DPORTENTA_H7=${PORTENTA_H7} -DSTM32H747_DISCO=${STM32H747_DISCO}
    COMMAND ${CMAKE_COMMAND} --build "${CM4_BUILD_DIR}"
    COMMENT "Building CM4 project"
)
