cmake_minimum_required(VERSION 3.15)
project(MainProject)

option(SDRAM_TEST "Running SDRAM Test" OFF)

# --- Build configuration ---

set(BOARD_TARGETS
    STM32H747_DISCO
    PORTENTA_H7
)

# --- Build function ---

function(add_board_target BOARD CORE)
    set(SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/${CORE}")
    set(BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/${BOARD}_${CORE}")

    set(BOARD_OPTION "-D${BOARD}=ON")

    if(CORE STREQUAL "CM7")
        set(CORE_OPTIONS "-DSDRAM_TEST=${SDRAM_TEST}")
    endif()

    add_custom_target(Build_${BOARD}_${CORE} ALL
        COMMAND ${CMAKE_COMMAND}
        -S "${SRC_DIR}"
        -B "${BUILD_DIR}"
        ${BOARD_OPTION}
        ${CORE_OPTIONS}

        COMMAND ${CMAKE_COMMAND} --build "${BUILD_DIR}"

        COMMENT "Building ${BOARD} ${CORE} project"
        VERBATIM
    )
endfunction()

# --- Generate build targets ---

foreach(BOARD IN LISTS BOARD_TARGETS)
    add_board_target(${BOARD} CM7)
    add_board_target(${BOARD} CM4)
endforeach()
