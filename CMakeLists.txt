cmake_minimum_required(VERSION 3.13)

option(BUILD_HOST_TESTS "Build host-side protocol tests" ON)

if(DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()

if(PICO_SDK_PATH)
    include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)
endif()

if(PICO_SDK_PATH)
    project(frmewrk1 C CXX ASM)
else()
    project(frmewrk1 C)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MAC_L2_CONFIG REGEX "^#define[ \t]+__MAC_L2__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     RTC_CONFIG REGEX "^#define[ \t]+__(ds1307|ds3231)__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BMP280_CONFIG REGEX "^#define[ \t]+__(BMP280|BME280)__[ \t]+1")

if(BUILD_HOST_TESTS)
    enable_testing()
    add_executable(test_frame
        src/frame.c
        tests/test_frame.c
    )
    target_include_directories(test_frame PRIVATE include)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test_frame PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME frame_protocol COMMAND test_frame)

    if(MAC_L2_CONFIG)
        add_executable(test_mac_l2
            src/frame.c
            src/mac_l2.c
            tests/test_mac_l2.c
        )
        target_include_directories(test_mac_l2 PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_mac_l2 PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME mac_l2 COMMAND test_mac_l2)
    endif()

    if(RTC_CONFIG)
        add_executable(test_rtc
            src/rtc.c
            tests/test_rtc.c
        )
        target_include_directories(test_rtc PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_rtc PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME rtc COMMAND test_rtc)
    endif()

    if(BMP280_CONFIG)
        add_executable(test_bmp280
            src/bmp280.c
            tests/test_bmp280.c
        )
        target_include_directories(test_bmp280 PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_bmp280 PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME bmp280 COMMAND test_bmp280)
    endif()
endif()

if(PICO_SDK_PATH)
    if(NOT FREERTOS_KERNEL_PATH AND DEFINED ENV{FREERTOS_KERNEL_PATH})
        set(FREERTOS_KERNEL_PATH "$ENV{FREERTOS_KERNEL_PATH}")
    endif()
    if(NOT FREERTOS_KERNEL_PATH)
        message(FATAL_ERROR "Set FREERTOS_KERNEL_PATH to a FreeRTOS-Kernel checkout")
    endif()

    pico_sdk_init()
    include(${FREERTOS_KERNEL_PATH}/portable/ThirdParty/GCC/RP2040/FreeRTOS_Kernel_import.cmake)

    add_executable(frmewrk1_pico
        src/frame.c
        src/main.c
        src/frame_rx_task.c
    )
    target_include_directories(frmewrk1_pico PRIVATE include)
    target_link_libraries(frmewrk1_pico PRIVATE
        pico_stdlib
        hardware_uart
        FreeRTOS-Kernel
        FreeRTOS-Kernel-Heap4
    )
    if(MAC_L2_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/mac_l2.c)
    endif()
    if(RTC_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/rtc.c)
    endif()
    if(BMP280_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/bmp280.c)
    endif()
    if(RTC_CONFIG OR BMP280_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/pico_i2c.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_i2c)
    endif()
    pico_enable_stdio_usb(frmewrk1_pico 1)
    pico_enable_stdio_uart(frmewrk1_pico 0)
    pico_add_extra_outputs(frmewrk1_pico)
endif()
