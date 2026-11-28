cmake_minimum_required(VERSION 3.13)

option(BUILD_HOST_TESTS "Build host-side protocol tests" ON)
set(LWIP_TARGET "" CACHE STRING
    "Existing CMake target that provides lwIP headers and link requirements")
set(FREERTOS_TCP_TARGET "" CACHE STRING
    "Existing CMake target that provides FreeRTOS+TCP headers and link requirements")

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
     PICO2_CONFIG REGEX "^#define[ \t]+__PICO2__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     ADISCY_CONFIG REGEX "^#define[ \t]+__ADISCY__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MAX485_CONFIG REGEX "^#define[ \t]+__MAX485__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     CAN_TRANSCEIVER_CONFIG REGEX "^#define[ \t]+__(ISO1050|sn65hvd230)__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     I2C_SLAVE_CONFIG REGEX "^#define[ \t]+__I2C_SLAVE__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     SPI_SLAVE_CONFIG REGEX "^#define[ \t]+__SPI_SLAVE__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WLAN_CYW43439_CONFIG REGEX "^#define[ \t]+__WLAN_CYW43439__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WIFI_CONFIG REGEX "^#define[ \t]+__WIFI__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BLUETOOTH_CONFIG REGEX "^#define[ \t]+__BLUETOOTH__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BT_CONFIG REGEX "^#define[ \t]+__BT__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MATTER_THREAD_CONFIG REGEX "^#define[ \t]+__MATTER_THREAD__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MATTER_WIFI_CONFIG REGEX "^#define[ \t]+__MATTER_WIFI__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WLAN_RTL8723_CONFIG REGEX "^#define[ \t]+__WLAN_RTL8723__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WLAN_ESP8266_ATMODE_CONFIG REGEX "^#define[ \t]+__WLAN_ESP8266_ATMODE__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WLAN_NINA_W102_CONFIG REGEX "^#define[ \t]+__WLAN_NinaW102__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     HC0X_CONFIG REGEX "^#define[ \t]+__HC0x__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     RTC_CONFIG REGEX "^#define[ \t]+__(ds1307|ds3231)__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BMP280_CONFIG REGEX "^#define[ \t]+__(BMP280|BME280)__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BMP180_CONFIG REGEX "^#define[ \t]+__(BMP085|BMP180)__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BH1750_CONFIG REGEX "^#define[ \t]+__BH1750__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     SHT_CONFIG REGEX "^#define[ \t]+__SHT__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     TSL2591_CONFIG REGEX "^#define[ \t]+__TSL2591__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     VEML7700_CONFIG REGEX "^#define[ \t]+__VEML7700__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     GUVAS12SD_CONFIG REGEX "^#define[ \t]+__GUVAS12SD__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     TEMT6000_CONFIG REGEX "^#define[ \t]+__TEMT6000__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     TCRT1000_CONFIG REGEX "^#define[ \t]+__TCRT1000__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     SERVO_CONFIG REGEX "^#define[ \t]+__SERVO__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     PWM_MOTOR_CONFIG REGEX "^#define[ \t]+__PWM_MOTOR__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     STORAGE_CONFIG REGEX "^#define[ \t]+__STORAGE__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     LFS_CONFIG REGEX "^#define[ \t]+__LFS__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     W25Q256_CONFIG REGEX "^#define[ \t]+__W25Q256__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     C256_PAIR_CONFIG REGEX "^#define[ \t]+__2xC256__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MB85RC256V_CONFIG REGEX "^#define[ \t]+__MB85RC256V__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MAX318XX_CONFIG REGEX "^#define[ \t]+__(MAX31865|MAX31855|MAX6675)__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     DHT_CONFIG REGEX "^#define[ \t]+__DHT(11|22)__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     DHT_PIO_CONFIG REGEX "^#define[ \t]+__DHTXX_PIO__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     DS18B20_CONFIG REGEX "^#define[ \t]+__DS18b20__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     SEN_AVG_CONFIG REGEX "^#define[ \t]+__SEN_AVG__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     SEN_MINMAX_CONFIG REGEX "^#define[ \t]+__SEN_MINMAX__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     ADC_CONFIG REGEX "^#define[ \t]+__ADC__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     TMP36_CONFIG REGEX "^#define[ \t]+__TMP36__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     NTC_CONFIG REGEX "^#define[ \t]+__NTC__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     PN532_CONFIG REGEX "^#define[ \t]+__PN532__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     RL136_CONFIG REGEX "^#define[ \t]+__RL136__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     CJMCU3247_CONFIG REGEX "^#define[ \t]+__CJMCU3247__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     SOFTUART_CONFIG REGEX "^#define[ \t]+__SOFTUART__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     LINUX_X86_SIM_CONFIG REGEX "^#define[ \t]+__LINUX_x86_SIM__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     LINUX_RPI_SIM_CONFIG REGEX "^#define[ \t]+__LINUX_RPi_SIM__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MACOS_X86_SIM_CONFIG REGEX "^#define[ \t]+__MACOS_x86_SIM__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MACOS_M2_SIM_CONFIG REGEX "^#define[ \t]+__MACOS_M2_SIM__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WIN_X86_SIM_CONFIG REGEX "^#define[ \t]+__WIN_x86_SIM__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WIN_ARM_SIM_CONFIG REGEX "^#define[ \t]+__WIN_ARM_SIM__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     HAL_CONFIG REGEX "^#define[ \t]+__HAL__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BTN_CONFIG REGEX "^#define[ \t]+__BTN__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MULTI_BTN_CONFIG REGEX "^#define[ \t]+__MULTI_BTN__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     PIR_CONFIG REGEX "^#define[ \t]+__PIR__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     HCSR04_CONFIG REGEX "^#define[ \t]+__HCSR04__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WS2812_CONFIG REGEX "^#define[ \t]+__(WS2812|WS2812_PIO)__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WS2812_RING_CONFIG REGEX "^#define[ \t]+__WS2812_RING__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WS2812_MATRIX_CONFIG REGEX "^#define[ \t]+__WS2812_MATRIX__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     RELAY_CONFIG REGEX "^#define[ \t]+__RELAY__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BIRELAY_CONFIG REGEX "^#define[ \t]+__BIRELAY__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     ADXL345_CONFIG REGEX "^#define[ \t]+__ADXL345__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MPU6050_CONFIG REGEX "^#define[ \t]+__MPU6050__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BNO055_CONFIG REGEX "^#define[ \t]+__BNO055__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     HX711_CONFIG REGEX "^#define[ \t]+__HX711__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     A4988_CONFIG REGEX "^#define[ \t]+__A4988__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     DRV8825_CONFIG REGEX "^#define[ \t]+__DRV8825__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BRIDGE_UART_CONFIG REGEX "^#define[ \t]+__BRIDGE_UART__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BRIDGE_I2C_CONFIG REGEX "^#define[ \t]+__BRIDGE_i2C__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BRIDGE_SPI_CONFIG REGEX "^#define[ \t]+__BRIDGE_SPI__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     LD2410_CONFIG REGEX "^#define[ \t]+__LD2410__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     CAN2040_CONFIG REGEX "^#define[ \t]+__CAN2040__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     MCP2515_CONFIG REGEX "^#define[ \t]+__MCP2515__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     CMT2300A_CONFIG REGEX "^#define[ \t]+__CMT2300A__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     RFM95_CONFIG REGEX "^#define[ \t]+__RFM95__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     RFM69_CONFIG REGEX "^#define[ \t]+__RFM69__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     NRF24L01_CONFIG REGEX "^#define[ \t]+__nRF24L01__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     CC1100_CONFIG REGEX "^#define[ \t]+__CC1100__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     CC2531_CONFIG REGEX "^#define[ \t]+__CC2531__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     ZIGBEE_CONFIG REGEX "^#define[ \t]+__ZIGBEE__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     E07900M10S_CONFIG REGEX "^#define[ \t]+__E07900M10S__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     W5X00_CONFIG REGEX "^#define[ \t]+__W5x00__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     UIP_ENC28J60_CONFIG REGEX "^#define[ \t]+__UIP_ENC28J60__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     LWIP_ENC28J60_CONFIG REGEX "^#define[ \t]+__LWIP_ENC28J60__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     FRTCP_ENC28J60_CONFIG REGEX "^#define[ \t]+__FRTCP_ENC28J60__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     OW_PIO_CONFIG REGEX "^#define[ \t]+__OW_PIO__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     W80X_CONFIG REGEX "^#define[ \t]+__W80X__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     WLAN_W80X_CONFIG REGEX "^#define[ \t]+__WLAN_W80x__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     NRF52840_CONFIG REGEX "^#define[ \t]+__nrf52840__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     LF_RV110X_CONFIG REGEX "^#define[ \t]+__LF_RV110X__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BLUEPILL_CONFIG REGEX "^#define[ \t]+__BLUEPILL__[ \t]+1")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/frmewrk/config.h"
     BLACK_PILL_CONFIG REGEX "^#define[ \t]+__BLACK_PILL__[ \t]+1")

if(CAN2040_CONFIG AND OW_PIO_CONFIG AND DHT_PIO_CONFIG)
    message(FATAL_ERROR
        "__CAN2040__, __OW_PIO__, and __DHTXX_PIO__ require three PIO blocks; "
        "the RP2040 provides two")
endif()

if((BRIDGE_UART_CONFIG AND BRIDGE_I2C_CONFIG) OR
   (BRIDGE_UART_CONFIG AND BRIDGE_SPI_CONFIG) OR
   (BRIDGE_I2C_CONFIG AND BRIDGE_SPI_CONFIG))
    message(FATAL_ERROR "Only one UART bridge may be enabled at a time")
endif()
if(BRIDGE_UART_CONFIG AND LD2410_CONFIG)
    message(FATAL_ERROR "__BRIDGE_UART__ uses both UARTs; disable it for __LD2410__")
endif()
if(CC2531_CONFIG AND (BRIDGE_UART_CONFIG OR LD2410_CONFIG))
    message(FATAL_ERROR
        "__CC2531__ cannot be enabled together with __BRIDGE_UART__ or "
        "__LD2410__ because they share UART resources")
endif()
if(ZIGBEE_CONFIG AND NOT CC2531_CONFIG)
    message(FATAL_ERROR "__ZIGBEE__ requires __CC2531__ ZNP support")
endif()
if((BLUETOOTH_CONFIG OR BT_CONFIG) AND
   (WIFI_CONFIG OR WLAN_CYW43439_CONFIG OR MATTER_WIFI_CONFIG))
    message(FATAL_ERROR
        "__BLUETOOTH__/__BT__ cannot share CYW43439 Wi-Fi/Matter-Wi-Fi "
        "resources in this build")
endif()
if(BLUEPILL_CONFIG AND BLACK_PILL_CONFIG)
    message(FATAL_ERROR "__BLUEPILL__ and __BLACK_PILL__ are mutually exclusive")
endif()

if(BUILD_HOST_TESTS)
    enable_testing()
    if(LINUX_X86_SIM_CONFIG OR LINUX_RPI_SIM_CONFIG OR
       MACOS_X86_SIM_CONFIG OR MACOS_M2_SIM_CONFIG OR
       WIN_X86_SIM_CONFIG OR WIN_ARM_SIM_CONFIG)
        add_executable(test_host_sim
            src/host_sim.c
            tests/test_host_sim.c
        )
        target_include_directories(test_host_sim PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_host_sim PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME host_sim COMMAND test_host_sim)
    endif()

    if(NOT PICO_SDK_PATH)
        add_executable(test_host_serial
            src/frame.c
            src/host_serial.c
            tests/test_host_serial.c
        )
        target_include_directories(test_host_serial PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_host_serial PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME host_serial COMMAND test_host_serial)
    endif()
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

    if(ADISCY_CONFIG)
        add_executable(test_adiscy
            src/frame.c
            src/adiscy.c
            tests/test_adiscy.c
        )
        target_include_directories(test_adiscy PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_adiscy PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME adiscy_codec COMMAND test_adiscy)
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

    if(BMP180_CONFIG)
        add_executable(test_bmp180
            src/bmp180.c
            tests/test_bmp180.c
        )
        target_include_directories(test_bmp180 PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_bmp180 PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME bmp180 COMMAND test_bmp180)
    endif()

    if(SHT_CONFIG)
        add_executable(test_sht
            src/sht.c
            tests/test_sht.c
        )
        target_include_directories(test_sht PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_sht PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME sht COMMAND test_sht)
    endif()

    if(TMP36_CONFIG)
        add_executable(test_tmp36 src/tmp36.c tests/test_tmp36.c)
        target_include_directories(test_tmp36 PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_tmp36 PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME tmp36 COMMAND test_tmp36)
    endif()

    if(NTC_CONFIG)
        add_executable(test_ntc src/ntc.c tests/test_ntc.c)
        target_include_directories(test_ntc PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_ntc PRIVATE -Wall -Wextra -Wpedantic -Werror)
            target_link_libraries(test_ntc PRIVATE m)
        endif()
        add_test(NAME ntc COMMAND test_ntc)
    endif()

    if(PN532_CONFIG)
        add_executable(test_pn532 src/pn532.c tests/test_pn532.c)
        target_include_directories(test_pn532 PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_pn532 PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME pn532 COMMAND test_pn532)
    endif()

    if(RL136_CONFIG)
        add_executable(test_rl136 src/rl136.c tests/test_rl136.c)
        target_include_directories(test_rl136 PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_rl136 PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME rl136 COMMAND test_rl136)
    endif()

    if(CJMCU3247_CONFIG)
        add_executable(test_cjmcu3247
            src/cjmcu3247.c
            tests/test_cjmcu3247.c
        )
        target_include_directories(test_cjmcu3247 PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_cjmcu3247 PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME cjmcu3247 COMMAND test_cjmcu3247)
    endif()

    if(SOFTUART_CONFIG)
        add_executable(test_softuart
            src/softuart.c
            tests/test_softuart.c
        )
        target_include_directories(test_softuart PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_softuart PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME softuart COMMAND test_softuart)
    endif()

    if(WLAN_W80X_CONFIG)
        add_executable(test_wlan_w80x
            src/wlan_w80x.c
            tests/test_wlan_w80x.c
        )
        target_include_directories(test_wlan_w80x PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_wlan_w80x PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME wlan_w80x COMMAND test_wlan_w80x)
    endif()

    if(HAL_CONFIG)
        add_executable(test_hal
            src/hal.c
            tests/test_hal.c
        )
        target_include_directories(test_hal PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_hal PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME hal COMMAND test_hal)
    endif()

    if(MATTER_THREAD_CONFIG)
        add_executable(test_matter_thread
            src/matter_thread.c
            tests/test_matter_thread.c
        )
        target_include_directories(test_matter_thread PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_matter_thread PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME matter_thread COMMAND test_matter_thread)
    endif()

    if(MATTER_WIFI_CONFIG)
        add_executable(test_matter_wifi
            src/matter_wifi.c
            tests/test_matter_wifi.c
        )
        target_include_directories(test_matter_wifi PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_matter_wifi PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME matter_wifi COMMAND test_matter_wifi)
    endif()

    if(DHT_CONFIG)
        add_executable(test_dht_decode
            src/dht_decode.c
            tests/test_dht_decode.c
        )
        target_include_directories(test_dht_decode PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_dht_decode PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME dht_decode COMMAND test_dht_decode)
    endif()

    if(DS18B20_CONFIG)
        add_executable(test_ds18b20_decode
            src/ds18b20_decode.c
            tests/test_ds18b20_decode.c
        )
        target_include_directories(test_ds18b20_decode PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_ds18b20_decode PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME ds18b20_decode COMMAND test_ds18b20_decode)
    endif()

    if(SEN_AVG_CONFIG OR SEN_MINMAX_CONFIG)
        add_executable(test_sen_metrics
            src/sen_metrics.c
            tests/test_sen_metrics.c
        )
        target_include_directories(test_sen_metrics PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_sen_metrics PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME sen_metrics COMMAND test_sen_metrics)
    endif()

    if(CC2531_CONFIG)
        add_executable(test_cc2531_znp
            src/cc2531_znp_codec.c
            tests/test_cc2531_znp.c
        )
        target_include_directories(test_cc2531_znp PRIVATE include)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_cc2531_znp PRIVATE
                -Wall -Wextra -Wpedantic -Werror)
        endif()
        add_test(NAME cc2531_znp_protocol COMMAND test_cc2531_znp)
    endif()
endif()

if(PICO_SDK_PATH)
    if(NOT FREERTOS_KERNEL_PATH AND DEFINED ENV{FREERTOS_KERNEL_PATH})
        set(FREERTOS_KERNEL_PATH "$ENV{FREERTOS_KERNEL_PATH}")
    endif()
    if(NOT FREERTOS_KERNEL_PATH)
        message(FATAL_ERROR "Set FREERTOS_KERNEL_PATH to a FreeRTOS-Kernel checkout")
    endif()

    if(PICO2_CONFIG AND NOT PICO_BOARD)
        set(PICO_BOARD pico2 CACHE STRING "Pico SDK board" FORCE)
    endif()

    pico_sdk_init()
    if(PICO2_CONFIG AND NOT PICO_PLATFORM STREQUAL "rp2350-arm-s")
        message(FATAL_ERROR
            "__PICO2__ requires the RP2350 Cortex-M33 secure Pico SDK platform "
            "(PICO_BOARD=pico2, PICO_PLATFORM=rp2350-arm-s)")
    endif()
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
    if(ADISCY_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/adiscy.c)
    endif()
    if(RTC_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/rtc.c)
    endif()
    if(BMP280_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/bmp280.c)
    endif()
    if(BMP180_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/bmp180.c)
    endif()
    if(DHT_CONFIG OR DHT_PIO_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/dht_decode.c)
    endif()
    if(DHT_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/dht.c)
    endif()
    if(DHT_PIO_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/dht_pio.c)
        pico_generate_pio_header(frmewrk1_pico
            "${CMAKE_CURRENT_SOURCE_DIR}/src/dhtxx_pio.pio")
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_clocks
            hardware_gpio
            hardware_pio
        )
    endif()
    if(DS18B20_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/ds18b20.c src/ds18b20_decode.c)
    endif()
    if(SEN_AVG_CONFIG OR SEN_MINMAX_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/sen_metrics.c)
    endif()
    if(ADC_CONFIG OR GUVAS12SD_CONFIG OR TEMT6000_CONFIG OR TCRT1000_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/adc_sensor.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_adc)
    endif()
    if(TMP36_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/tmp36.c)
    endif()
    if(NTC_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/ntc.c)
        target_link_libraries(frmewrk1_pico PRIVATE m)
    endif()
    if(PN532_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/pn532.c)
    endif()
    if(RL136_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/rl136.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_gpio)
    endif()
    if(CJMCU3247_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/cjmcu3247.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_adc)
    endif()
    if(GUVAS12SD_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/guvas12sd.c)
    endif()
    if(TEMT6000_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/temt6000.c)
    endif()
    if(TCRT1000_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/tcrt1000.c)
    endif()
    if(SERVO_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/servo.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_clocks
            hardware_gpio
            hardware_pwm
        )
    endif()
    if(PWM_MOTOR_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/pwm_motor.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_clocks
            hardware_gpio
            hardware_pwm
        )
    endif()
    if(STORAGE_CONFIG OR LFS_CONFIG OR W25Q256_CONFIG OR C256_PAIR_CONFIG OR
       MB85RC256V_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/storage.c)
    endif()
    if(W25Q256_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/w25q256.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(C256_PAIR_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/c256_pair.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_i2c)
    endif()
    if(MB85RC256V_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/mb85rc256v.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_i2c)
    endif()
    if(LFS_CONFIG)
        if(NOT LITTLEFS_PATH AND DEFINED ENV{LITTLEFS_PATH})
            set(LITTLEFS_PATH "$ENV{LITTLEFS_PATH}")
        endif()
        if(NOT LITTLEFS_PATH OR
           NOT EXISTS "${LITTLEFS_PATH}/lfs.c" OR
           NOT EXISTS "${LITTLEFS_PATH}/lfs_util.c" OR
           NOT EXISTS "${LITTLEFS_PATH}/lfs.h" OR
           NOT EXISTS "${LITTLEFS_PATH}/lfs_util.h")
            message(FATAL_ERROR
                "__LFS__ requires -DLITTLEFS_PATH=/path/to/littlefs/lfs "
                "or the LITTLEFS_PATH environment variable")
        endif()
        target_sources(frmewrk1_pico PRIVATE
            src/lfs_storage.c
            "${LITTLEFS_PATH}/lfs.c"
            "${LITTLEFS_PATH}/lfs_util.c"
        )
        target_include_directories(frmewrk1_pico PRIVATE "${LITTLEFS_PATH}")
    endif()
    if(BTN_CONFIG OR MULTI_BTN_CONFIG OR PIR_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/button.c)
    endif()
    if(HCSR04_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/hcsr04.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_gpio)
    endif()
    if(BH1750_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/bh1750.c)
    endif()
    if(SHT_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/sht.c)
    endif()
    if(TSL2591_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/tsl2591.c)
    endif()
    if(VEML7700_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/veml7700.c)
    endif()
    if(MAX318XX_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/max318xx.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(MCP2515_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/mcp2515.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(CMT2300A_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/cmt2300a.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_gpio)
    endif()
    if(RFM95_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/rfm95.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(RFM69_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/rfm69.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(NRF24L01_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/nrf24l01.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(CC1100_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/cc1101.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(CC2531_CONFIG)
        target_sources(frmewrk1_pico PRIVATE
            src/cc2531.c
            src/cc2531_znp_codec.c
        )
        if(ZIGBEE_CONFIG)
            target_sources(frmewrk1_pico PRIVATE src/zigbee.c)
        endif()
        target_link_libraries(frmewrk1_pico PRIVATE hardware_irq)
    endif()
    if(E07900M10S_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/e07900m10s.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(W5X00_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/w5500.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(UIP_ENC28J60_CONFIG OR LWIP_ENC28J60_CONFIG OR
       FRTCP_ENC28J60_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/enc28j60.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_spi
        )
    endif()
    if(LWIP_ENC28J60_CONFIG)
        if(NOT LWIP_TARGET OR NOT TARGET "${LWIP_TARGET}")
            message(FATAL_ERROR
                "__LWIP_ENC28J60__ requires -DLWIP_TARGET=<existing target> "
                "providing lwIP headers and link requirements")
        endif()
        target_sources(frmewrk1_pico PRIVATE src/lwip_enc28j60.c)
        target_link_libraries(frmewrk1_pico PRIVATE "${LWIP_TARGET}")
    endif()
    if(FRTCP_ENC28J60_CONFIG)
        if(NOT FREERTOS_TCP_TARGET OR NOT TARGET "${FREERTOS_TCP_TARGET}")
            message(FATAL_ERROR
                "__FRTCP_ENC28J60__ requires "
                "-DFREERTOS_TCP_TARGET=<existing target> providing "
                "FreeRTOS+TCP headers and link requirements")
        endif()
        target_sources(frmewrk1_pico PRIVATE src/freertos_tcp_enc28j60.c)
        target_link_libraries(frmewrk1_pico PRIVATE "${FREERTOS_TCP_TARGET}")
    endif()
    if(WS2812_CONFIG OR WS2812_RING_CONFIG OR WS2812_MATRIX_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/ws2812.c)
        if(WS2812_RING_CONFIG)
            target_sources(frmewrk1_pico PRIVATE src/ws2812_ring.c)
        endif()
        if(WS2812_MATRIX_CONFIG)
            target_sources(frmewrk1_pico PRIVATE src/ws2812_matrix.c)
        endif()
        pico_generate_pio_header(frmewrk1_pico
            "${CMAKE_CURRENT_SOURCE_DIR}/src/ws2812.pio")
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_pio
            hardware_clocks
        )
    endif()
    if(RELAY_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/relay.c)
    endif()
    if(BIRELAY_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/birelay.c)
    endif()
    if(ADXL345_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/adxl345.c)
    endif()
    if(MPU6050_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/mpu6050.c)
    endif()
    if(BNO055_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/bno055.c)
    endif()
    if(HX711_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/hx711.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_sync
        )
    endif()
    if(A4988_CONFIG OR DRV8825_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/stepper.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_gpio)
    endif()
    if(BRIDGE_UART_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/uart_bridge.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_irq)
    endif()
    if(MAX485_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/max485.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_gpio)
    endif()
    if(BRIDGE_I2C_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/uart_i2c_bridge.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_i2c
            hardware_irq
        )
    endif()
    if(I2C_SLAVE_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/i2c_slave_device.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_i2c
            hardware_irq
        )
    endif()
    if(BRIDGE_SPI_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/uart_spi_bridge.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_spi
            hardware_irq
        )
    endif()
    if(SPI_SLAVE_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/spi_slave_device.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_irq
            hardware_spi
        )
    endif()
    if(WLAN_CYW43439_CONFIG OR WIFI_CONFIG)
        if(NOT TARGET pico_cyw43_arch_lwip_threadsafe_background)
            message(FATAL_ERROR
                "__WLAN_CYW43439__ and __WIFI__ require a Pico W-compatible board with "
                "pico_cyw43_arch_lwip_threadsafe_background")
        endif()
        target_sources(frmewrk1_pico PRIVATE src/wlan_cyw43439.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            pico_cyw43_arch_lwip_threadsafe_background
        )
    endif()
    if(WIFI_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/wifi.c)
    endif()
    if(BLUETOOTH_CONFIG OR BT_CONFIG)
        if(NOT TARGET pico_btstack_ble OR
           NOT TARGET pico_btstack_cyw43 OR
           NOT TARGET pico_cyw43_arch_none OR
           NOT COMMAND pico_btstack_make_gatt_header)
            message(FATAL_ERROR
                "__BLUETOOTH__ requires Pico SDK BTstack BLE/CYW43 support "
                "and pico_btstack_make_gatt_header")
        endif()
        pico_btstack_make_gatt_header(frmewrk1_pico PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src/bluetooth_nus.gatt")
        target_sources(frmewrk1_pico PRIVATE src/bluetooth.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            pico_btstack_ble
            pico_btstack_cyw43
            pico_cyw43_arch_none
        )
    endif()
    if(WLAN_RTL8723_CONFIG OR WLAN_ESP8266_ATMODE_CONFIG OR
       WLAN_NINA_W102_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/wlan_at_uart.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_uart)
    endif()
    if(WLAN_RTL8723_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/wlan_rtl8723.c)
    endif()
    if(WLAN_ESP8266_ATMODE_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/wlan_esp8266_at.c)
    endif()
    if(WLAN_NINA_W102_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/wlan_nina_w102.c)
    endif()
    if(HC0X_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/hc0x.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_uart)
    endif()
    if(LD2410_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/ld2410.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_irq)
    endif()
    if(SOFTUART_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/softuart.c)
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_gpio
            hardware_timer
        )
    endif()
    if(WLAN_W80X_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/wlan_w80x.c)
    endif()
    if(MATTER_THREAD_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/matter_thread.c)
    endif()
    if(MATTER_WIFI_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/matter_wifi.c)
    endif()
    if(HAL_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/hal.c)
    endif()
    if(CAN2040_CONFIG)
        if(NOT CAN2040_PATH AND DEFINED ENV{CAN2040_PATH})
            set(CAN2040_PATH "$ENV{CAN2040_PATH}")
        endif()
        if(NOT CAN2040_PATH OR
           NOT EXISTS "${CAN2040_PATH}/src/can2040.c" OR
           NOT EXISTS "${CAN2040_PATH}/src/can2040.h")
            message(FATAL_ERROR
                "__CAN2040__ requires -DCAN2040_PATH=/path/to/can2040 "
                "or the CAN2040_PATH environment variable")
        endif()
        target_sources(frmewrk1_pico PRIVATE
            src/can2040_task.c
            "${CAN2040_PATH}/src/can2040.c"
        )
        target_include_directories(frmewrk1_pico PRIVATE
            "${CAN2040_PATH}/src"
        )
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_clocks
            hardware_gpio
            hardware_irq
            hardware_pio
        )
        set_source_files_properties("${CAN2040_PATH}/src/can2040.c"
            PROPERTIES COMPILE_OPTIONS "-O2")
    endif()
    if(CAN_TRANSCEIVER_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/can_transceiver.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_gpio)
    endif()
    if(OW_PIO_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/onewire_pio.c)
        pico_generate_pio_header(frmewrk1_pico
            "${CMAKE_CURRENT_SOURCE_DIR}/src/onewire_pio.pio")
        target_link_libraries(frmewrk1_pico PRIVATE
            hardware_clocks
            hardware_gpio
            hardware_pio
        )
    endif()
    if(RTC_CONFIG OR BMP280_CONFIG OR BMP180_CONFIG OR BH1750_CONFIG OR
       TSL2591_CONFIG OR VEML7700_CONFIG OR ADXL345_CONFIG OR
       MPU6050_CONFIG OR BNO055_CONFIG OR C256_PAIR_CONFIG OR
       MB85RC256V_CONFIG OR SHT_CONFIG OR PN532_CONFIG)
        target_sources(frmewrk1_pico PRIVATE src/pico_i2c.c)
        target_link_libraries(frmewrk1_pico PRIVATE hardware_i2c)
    endif()
    pico_enable_stdio_usb(frmewrk1_pico 1)
    pico_enable_stdio_uart(frmewrk1_pico 0)
    pico_add_extra_outputs(frmewrk1_pico)
endif()
