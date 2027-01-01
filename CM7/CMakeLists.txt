cmake_minimum_required(VERSION 3.16)

get_filename_component(PROJECT_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

set(MAIN_DIR ${CMAKE_CURRENT_LIST_DIR})

set(CURRENT_BUILD_DIR ${CMAKE_CURRENT_BINARY_DIR})

message(${CURRENT_BUILD_DIR})

set(CMAKE_TOOLCHAIN_FILE ${PROJECT_ROOT_DIR}/common/cmake/toolchain.cmake)

project(CARBON_CM7)

set(FLASH_ADDRESS 0x08000000)

set(ARM_FLAGS
    -DCORE_CM7
    -mcpu=cortex-m7
    -mthumb
    -mfpu=fpv5-d16
    -mfloat-abi=hard
    -mno-unaligned-access
)

set(CORE_CM7 ON)

option(PORTENTA_H7 "Build for Arduino Portenta H7" OFF)
option(STM32H747_DISCO "Build for STM32H747-DISCO" OFF)

if(PORTENTA_H7)
    message(STATUS "Selected hardware: PORTENTA H7")
else()
    message(STATUS "Selected hardware: STM32H747-DISCO")
endif()

# Hardware selection
if(PORTENTA_H7 AND STM32H747_DISCO)
    message(FATAL_ERROR "Select only one hardware target!")
elseif(PORTENTA_H7)
    add_compile_definitions(PORTENTA_H7)
    set(OPENOCD_CONFIG
        "${CMAKE_CURRENT_LIST_DIR}/../misc/openocd/portenta_h7.cfg"
    )
    set(LINKER_HW_DEFINE PORTENTA_H7)
elseif(STM32H747_DISCO)
    add_compile_definitions(STM32H747_DISCO)
    set(OPENOCD_CONFIG "board/stm32h747i-disco.cfg")
    set(LINKER_HW_DEFINE STM32H747_DISCO)
else()
    message(FATAL_ERROR "No hardware target selected!")
endif()

set(LINKER_SCRIPT
    "${CMAKE_CURRENT_SOURCE_DIR}/STM32H747XIHx_FLASH_CM7.ld"
)

set(PREPROCESSED_LINKER_SCRIPT
    "${CMAKE_CURRENT_BINARY_DIR}/STM32H747XIHx_FLASH_CM7_preprocessed.ld"
)

set(LDSCRIPT
    ${PREPROCESSED_LINKER_SCRIPT}
)

set(LINKER_EXTRA_DEFINES)

include_directories(${CMAKE_CURRENT_LIST_DIR}/conf)

include(${PROJECT_ROOT_DIR}/common/cmake/common.cmake)

if(FIFO_TEST)
    SET(SOURCE_MAIN ${CMAKE_CURRENT_LIST_DIR}/test/src/main_fifo.cpp)
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DFIFO_TEST")
    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DFIFO_TEST")
    message("testing fifo interface")
elseif(HSEM_TEST)
    SET(SOURCE_MAIN ${CMAKE_CURRENT_LIST_DIR}/test/src/main_hsem.cpp)
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DHSEM_TEST")
    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DHSEM_TEST")
    message("testing hsem interface")
elseif(SD_TEST)
    SET(SOURCE_MAIN
        ${CMAKE_CURRENT_LIST_DIR}/core/src/main.cpp
        ${CMAKE_CURRENT_LIST_DIR}/test/src/main_thread_sd.cpp
        ${CMAKE_CURRENT_LIST_DIR}/test/src/sd_thread.c
        ${CMAKE_CURRENT_LIST_DIR}/test/src/sd_thread.cpp
        ${CMAKE_CURRENT_LIST_DIR}/core/src/app_ethernet.c
        ${CMAKE_CURRENT_LIST_DIR}/core/src/ethernetif.c
        ${CMAKE_CURRENT_LIST_DIR}/core/src/lan8742.c
        ${CMAKE_CURRENT_LIST_DIR}/core/src/netif_conf.c)
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DSD_TEST")
    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DSD_TEST")
    message("testing sd interface")
elseif(SDRAM_TEST)
    SET(SOURCE_MAIN ${CMAKE_CURRENT_LIST_DIR}/test/src/main_sdram.cpp)
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DSDRAM_TEST")
    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DSDRAM_TEST")
    list(APPEND LINKER_EXTRA_DEFINES -DSDRAM_TEST)
    message("testing sdram")
else()
    SET(SOURCE_MAIN
        ${CMAKE_CURRENT_LIST_DIR}/core/src/main.cpp
        ${CMAKE_CURRENT_LIST_DIR}/core/src/main_thread.cpp
        ${CMAKE_CURRENT_LIST_DIR}/core/src/sd_thread.cpp
        ${CMAKE_CURRENT_LIST_DIR}/core/src/app_ethernet.c
        ${CMAKE_CURRENT_LIST_DIR}/core/src/ethernetif.c
        ${CMAKE_CURRENT_LIST_DIR}/core/src/lan8742.c
        ${CMAKE_CURRENT_LIST_DIR}/core/src/netif_conf.c
        ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_thread.cpp
        ${CMAKE_CURRENT_LIST_DIR}/core/src/web_server_thread.cpp
        ${CMAKE_CURRENT_LIST_DIR}/core/src/web_server.cpp
    )
endif(FIFO_TEST)

SET(SOURCE
    ${CMAKE_CURRENT_LIST_DIR}/core/src/i2c.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/pmic.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/usb_phy_init.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/hsem.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/low_level_init.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/sd_card.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/msp.c
    ${CMAKE_CURRENT_LIST_DIR}/core/src/interrupts.c
    ${CMAKE_CURRENT_LIST_DIR}/core/src/trace.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/trace_thread.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/uart.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/diag_thread.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/matrix_display_spi.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/ftp_thread.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/load_script.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/mpcarbon.c
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/gccollect.c
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/mphalport.c
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/mpthreadport.c
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/cortex_m7_get_sp.s
    ${CMAKE_CURRENT_LIST_DIR}/core/src/modbus_master.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/user_module/mp_mod_led.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/user_module/mp_mod_urpc.cpp
    ${CMAKE_CURRENT_LIST_DIR}/core/src/mp_port/user_module/mp_mod_exec_file.cpp

    ${CMAKE_CURRENT_LIST_DIR}/test/src/tcp_test_thread.cpp
)

add_subdirectory(${PROJECT_ROOT_DIR}/lib/lwip lwip)
add_subdirectory(${PROJECT_ROOT_DIR}/lib/micropython micropython)
add_subdirectory(${PROJECT_ROOT_DIR}/lib/fatfs fatfs)
add_subdirectory(${PROJECT_ROOT_DIR}/lib/FTP FTP)

SET(STARTUP_SOURCE
    ${CMAKE_CURRENT_LIST_DIR}/startup/startup_stm32h747xihx.s
)

add_custom_command(
    OUTPUT ${PREPROCESSED_LINKER_SCRIPT}

    COMMAND ${CMAKE_C_COMPILER}
    -E
    -P
    -x c
    -D${LINKER_HW_DEFINE}
    ${LINKER_EXTRA_DEFINES}
    ${LINKER_SCRIPT}
    -o ${PREPROCESSED_LINKER_SCRIPT}

    DEPENDS ${LINKER_SCRIPT}

    COMMENT "Preprocessing hardware-dependent linker script"
    VERBATIM
)

add_custom_target(preprocess_linker_script
    DEPENDS ${PREPROCESSED_LINKER_SCRIPT}
)

add_executable(${PROJECT_NAME} ${STARTUP_SOURCE} ${SOURCE_MAIN} ${SOURCE} ${COMMON_SOURCE})

add_dependencies(${PROJECT_NAME} preprocess_linker_script)

target_include_directories(${PROJECT_NAME}
    PUBLIC
    ${TARGET_INCLUDE}
)

target_link_libraries(${PROJECT_NAME}
    cmsis_${PROJECT_NAME}
    hal_${PROJECT_NAME}
    printf_${PROJECT_NAME}
    freertos_${PROJECT_NAME}
    lwip_${PROJECT_NAME}
    backtrace_${PROJECT_NAME}
    micropython_${PROJECT_NAME}
    fatfs_${PROJECT_NAME}
    ftp_${PROJECT_NAME}
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${ARM_SIZE_UTIL} ${PROJECT_NAME}.elf
    COMMAND ${ARM_OBJCOPY} -O binary ${PROJECT_NAME}.elf ${PROJECT_NAME}.bin
)

add_custom_target(flash_ocd)

add_dependencies(flash_ocd ${PROJECT_NAME})

add_custom_command(
    TARGET flash_ocd
    COMMAND ${OPENOCD}
    -f ${OPENOCD_CONFIG}
    -c "program ${PROJECT_NAME}.bin reset exit ${FLASH_ADDRESS}"
    VERBATIM
)
