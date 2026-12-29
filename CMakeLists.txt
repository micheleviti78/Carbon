

cmake_minimum_required(VERSION 3.15)
project(MainProject)

option(SDRAM_TEST "Running SDRAM Test" OFF)

set(BOARD_TARGETS
    STM32H747_DISCO
    PORTENTA_H7
)

set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_LIST_DIR}/common/cmake/toolchain.cmake)

find_program(SREC_CAT srec_cat REQUIRED)
find_program(OPENOCD openocd REQUIRED)

set(FIRMWARE_DIR "${CMAKE_CURRENT_BINARY_DIR}/firmware")

file(MAKE_DIRECTORY "${FIRMWARE_DIR}")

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

        COMMENT "Building ${BOARD} ${CORE}"
        VERBATIM
    )

endfunction()

foreach(BOARD IN LISTS BOARD_TARGETS)

    add_board_target(${BOARD} CM7)
    add_board_target(${BOARD} CM4)

    set(CM7_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/${BOARD}_CM7")
    set(CM4_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/${BOARD}_CM4")

    set(CM7_BIN "${CM7_BUILD_DIR}/CARBON_CM7.bin")
    set(CM4_BIN "${CM4_BUILD_DIR}/CARBON_CM4.bin")

    string(TOLOWER "${BOARD}" BOARD_LOWER)

    set(COMBINED_BIN
        "${FIRMWARE_DIR}/${BOARD_LOWER}.bin"
    )

    add_custom_target(Package_${BOARD} ALL
        COMMAND ${SREC_CAT}
        "${CM7_BIN}" -Binary
        "${CM4_BIN}" -Binary -offset 0x00100000
        -o "${COMBINED_BIN}" -Binary

        DEPENDS
        Build_${BOARD}_CM7
        Build_${BOARD}_CM4

        COMMENT "Packaging ${BOARD} firmware"
        VERBATIM
    )

    if(BOARD STREQUAL "PORTENTA_H7")
        set(OPENOCD_CONFIG
            "${CMAKE_CURRENT_LIST_DIR}/misc/openocd/portenta_h7.cfg"
        )
    else()
        set(OPENOCD_CONFIG "board/stm32h747i-disco.cfg")
    endif()

    add_custom_target(flash_${BOARD_LOWER})

    add_dependencies(flash_${BOARD_LOWER} Package_${BOARD})

    add_custom_command(
        TARGET flash_${BOARD_LOWER}
        COMMAND ${OPENOCD}
        -f ${OPENOCD_CONFIG}
        -c "program ${COMBINED_BIN} 0x08000000 reset exit"
        VERBATIM
    )
endforeach()
