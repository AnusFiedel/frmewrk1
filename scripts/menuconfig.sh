#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
OUTPUT="${ROOT_DIR}/include/frmewrk/config.h"

usage() {
    printf 'Usage: %s [--defaults | --help]\n' "${0##*/}"
}

case "${1:-}" in
    --help)
        if [[ "$#" -ne 1 ]]; then
            usage >&2
            exit 2
        fi
        usage
        exit 0
        ;;
    --defaults)
        if [[ "$#" -ne 1 ]]; then
            usage >&2
            exit 2
        fi
        mkdir -p "$(dirname "$OUTPUT")"
        cat > "$OUTPUT" <<'EOF'
#ifndef FRMEWRK_CONFIG_H
#define FRMEWRK_CONFIG_H

#define __PICO__ 1
#define __MAC_L2__ 1

#define APP_FRAME_MAX_PAYLOAD 64u
#define APP_UART_BAUD_RATE 115200u
#define APP_FRAME_RX_TASK_STACK_SIZE 768u
#define APP_FRAME_RX_TASK_PRIORITY 2u

#endif
EOF
        printf 'Wrote default configuration: %s\n' "$OUTPUT"
        exit 0
        ;;
    "")
        ;;
    *)
        usage >&2
        exit 2
        ;;
esac

if ! command -v dialog >/dev/null 2>&1; then
    printf 'dialog is required for interactive configuration. Use --defaults or install dialog.\n' >&2
    exit 1
fi

choice_file="$(mktemp)"
trap 'rm -f "$choice_file"' EXIT

if ! dialog --clear --title "frmewrk1 configuration" \
    --checklist "Select enabled features (Space toggles, Enter confirms):" 24 76 18 \
    __PICO__ "Pico SDK + FreeRTOS target (required)" on \
    __PICO2__ "RP2350 Pico 2 (Cortex-M33) target" off \
    __MAC_L2__ "Bus idle, IFS, backoff/jitter and retry MAC" on \
    __ADISCY__ "CLI address-discovery frame codec" off \
    __ds1307__ "DS1307 RTC driver and 1 Hz IRQ output" off \
    __ds3231__ "DS3231 RTC driver and alarm IRQ" off \
    __BMP280__ "BMP280 temperature/pressure sensor" off \
    __BME280__ "BME280 temperature/pressure/humidity sensor" off \
    __BMP085__ "BMP085 temperature/pressure sensor" off \
    __BMP180__ "BMP180 temperature/pressure sensor" off \
    __BH1750__ "BH1750 digital ambient light sensor" off \
    __TSL2591__ "TSL2591 digital light sensor" off \
    __VEML7700__ "VEML7700 digital ambient light sensor" off \
    __GUVAS12SD__ "GUVA-S12SD analog UV sensor" off \
    __TEMT6000__ "TEMT6000 analog ambient light sensor" off \
    __TCRT1000__ "TCRT1000 analog reflective sensor" off \
    __DHT11__ "DHT11 GPIO temperature/humidity sensor" off \
    __DHT22__ "DHT22 GPIO temperature/humidity sensor" off \
    __DHTXX_PIO__ "DHT11/DHT22 PIO pulse capture" off \
    __DS18b20__ "DS18B20 multi-device One-Wire bus" off \
    __OW_PIO__ "PIO-timed One-Wire bus primitives" off \
    __SEN_AVG__ "Sensor average, trend and 10-sample history" off \
    __SEN_MINMAX__ "Per-sensor minimum/maximum alarm states" off \
    __ADC__ "RP2040 ADC channels with per-channel oversampling" off \
    __BTN__ "GPIO buttons with ISR, debounce and task events" off \
    __MULTI_BTN__ "Click, double/triple-click and long-click events" off \
    __PIR__ "PIR motion detection with ISR and task events" off \
    __HCSR04__ "HC-SR04 ultrasonic distance sensor task" off \
    __MAX31865__ "MAX31865 RTD-to-digital converter" off \
    __MAX31855__ "MAX31855 thermocouple-to-digital converter" off \
    __MAX6675__ "MAX6675 thermocouple-to-digital converter" off \
    __WS2812__ "PIO-driven addressable RGB LED strips" off \
    __WS2812_PIO__ "WS2812 PIO transport macro (same strip driver)" off \
    __WS2812_RING__ "12-LED WS2812 ring helper" off \
    __WS2812_MATRIX__ "8x8 WS2812 RGB matrix helper" off \
    __RELAY__ "GPIO relay on/off, pulse and delayed timer" off \
    __BIRELAY__ "Two-coil latching relay with set/reset control" off \
    __SERVO__ "50 Hz PWM servo control" off \
    __PWM_MOTOR__ "Bidirectional H-bridge PWM motor control" off \
    __STORAGE__ "Generic persistent storage backend API" off \
    __LFS__ "littlefs filesystem on a storage backend" off \
    __W25Q256__ "W25Q256 32 MiB SPI NOR flash backend" off \
    __2xC256__ "Two 24C256 I2C EEPROMs as 64 KiB storage" off \
    __MB85RC256V__ "MB85RC256V 32 KiB I2C FRAM storage" off \
    __ADXL345__ "ADXL345 accelerometer with calibration and IRQ task" off \
    __MPU6050__ "MPU6050 6-axis IMU with calibration and IRQ task" off \
    __BNO055__ "BNO055 fusion IMU with calibration and IRQ task" off \
    __HX711__ "HX711 load-cell ADC with tare and scale conversion" off \
    __A4988__ "A4988 stepper driver with direction and microstep control" off \
    __DRV8825__ "DRV8825 stepper driver with direction and microstep control" off \
    __MAX485__ "MAX485/MAX3485 half-duplex RS-485 UART direction control" off \
    __ISO1050__ "ISO1050 isolated CAN transceiver" off \
    __sn65hvd230__ "SN65HVD230 3.3 V CAN transceiver with standby control" off \
    __I2C_SLAVE__ "RP2040 I2C slave with IRQ and RX/TX ring buffers" off \
    __SPI_SLAVE__ "RP2040 SPI slave with IRQ and RX/TX ring buffers" off \
    __WIFI__ "Generic Wi-Fi station API via Pico W CYW43439" off \
    __BLUETOOTH__ "Pico W CYW43439 BLE peripheral with Nordic UART Service" off \
    __WLAN_CYW43439__ "Pico W CYW43439 Wi-Fi station support" off \
    __WLAN_RTL8723__ "RTL8723 UART AT line transport" off \
    __WLAN_ESP8266_ATMODE__ "ESP8266 UART AT command transport" off \
    __WLAN_NinaW102__ "u-blox NINA-W102 UART AT line transport" off \
    __HC0x__ "HC-05/HC-06/HC-08 Bluetooth serial UART transport" off \
    __BRIDGE_UART__ "Bidirectional UART0 <> UART1 bridge task" off \
    __BRIDGE_i2C__ "UART framed I2C master bridge with IRQ and worker task" off \
    __BRIDGE_SPI__ "UART framed SPI master bridge with IRQ and worker task" off \
    __LD2410__ "LD2410 radar UART parser and notification task" off \
    __CAN2040__ "CAN 2.0 bus via can2040 PIO implementation" off \
    __MCP2515__ "MCP2515 SPI CAN 2.0 controller" off \
    __CMT2300A__ "CMT2300A 3-wire SPI radio register and FIFO access" off \
    __RFM95__ "RFM95 LoRa SPI register and FIFO access (433/868 MHz)" off \
    __RFM69__ "RFM69 SPI register and FIFO access (433/868 MHz)" off \
    __nRF24L01__ "nRF24L01+ SPI register and payload access" off \
    __CC1100__ "CC1101 SPI register, FIFO, and strobe access (433/868 MHz)" off \
    __CC2531__ "CC2531 Zigbee ZNP transport over UART" off \
    __ZIGBEE__ "Zigbee coordinator and AF endpoint via CC2531 ZNP" off \
    __E07900M10S__ "EBYTE E07-900M10S SX1262 SPI radio transport" off \
    __W5x00__ "W5500 SPI Ethernet controller" off \
    __UIP_ENC28J60__ "ENC28J60 SPI Ethernet driver (without uIP stack)" off \
    __LWIP_ENC28J60__ "lwIP netif adapter for ENC28J60" off \
    __FRTCP_ENC28J60__ "FreeRTOS+TCP network interface for ENC28J60" off \
    2>"$choice_file"; then
    printf 'Configuration cancelled.\n' >&2
    exit 1
fi

choices="$(<"$choice_file")"
if [[ "$choices" != *"__PICO__"* ]]; then
    dialog --clear --msgbox "This initial firmware target requires __PICO__." 7 52
    exit 1
fi
mac_l2_enabled=0
if [[ "$choices" == *"__MAC_L2__"* ]]; then
    mac_l2_enabled=1
fi
adiscy_enabled=0
if [[ "$choices" == *"__ADISCY__"* ]]; then
    adiscy_enabled=1
fi
ds1307_enabled=0
if [[ "$choices" == *"__ds1307__"* ]]; then
    ds1307_enabled=1
fi
ds3231_enabled=0
if [[ "$choices" == *"__ds3231__"* ]]; then
    ds3231_enabled=1
fi
bmp280_enabled=0
if [[ "$choices" == *"__BMP280__"* ]]; then
    bmp280_enabled=1
fi
bme280_enabled=0
if [[ "$choices" == *"__BME280__"* ]]; then
    bme280_enabled=1
fi
bmp085_enabled=0
if [[ "$choices" == *"__BMP085__"* ]]; then
    bmp085_enabled=1
fi
bmp180_enabled=0
if [[ "$choices" == *"__BMP180__"* ]]; then
    bmp180_enabled=1
fi
bh1750_enabled=0
if [[ "$choices" == *"__BH1750__"* ]]; then
    bh1750_enabled=1
fi
tsl2591_enabled=0
if [[ "$choices" == *"__TSL2591__"* ]]; then
    tsl2591_enabled=1
fi
veml7700_enabled=0
if [[ "$choices" == *"__VEML7700__"* ]]; then
    veml7700_enabled=1
fi
guvas12sd_enabled=0
if [[ "$choices" == *"__GUVAS12SD__"* ]]; then
    guvas12sd_enabled=1
fi
temt6000_enabled=0
if [[ "$choices" == *"__TEMT6000__"* ]]; then
    temt6000_enabled=1
fi
tcrt1000_enabled=0
if [[ "$choices" == *"__TCRT1000__"* ]]; then
    tcrt1000_enabled=1
fi
dht11_enabled=0
if [[ "$choices" == *"__DHT11__"* ]]; then
    dht11_enabled=1
fi
dht22_enabled=0
if [[ "$choices" == *"__DHT22__"* ]]; then
    dht22_enabled=1
fi
dhtxx_pio_enabled=0
if [[ "$choices" == *"__DHTXX_PIO__"* ]]; then
    dhtxx_pio_enabled=1
fi
ds18b20_enabled=0
if [[ "$choices" == *"__DS18b20__"* ]]; then
    ds18b20_enabled=1
fi
ow_pio_enabled=0
if [[ "$choices" == *"__OW_PIO__"* ]]; then
    ow_pio_enabled=1
fi
sen_avg_enabled=0
if [[ "$choices" == *"__SEN_AVG__"* ]]; then
    sen_avg_enabled=1
fi
sen_minmax_enabled=0
if [[ "$choices" == *"__SEN_MINMAX__"* ]]; then
    sen_minmax_enabled=1
fi
adc_enabled=0
if [[ "$choices" == *"__ADC__"* ]]; then
    adc_enabled=1
fi
btn_enabled=0
if [[ "$choices" == *"__BTN__"* ]]; then
    btn_enabled=1
fi
multi_btn_enabled=0
if [[ "$choices" == *"__MULTI_BTN__"* ]]; then
    multi_btn_enabled=1
fi
pir_enabled=0
if [[ "$choices" == *"__PIR__"* ]]; then
    pir_enabled=1
fi
hcsr04_enabled=0
if [[ "$choices" == *"__HCSR04__"* ]]; then
    hcsr04_enabled=1
fi
max31865_enabled=0
if [[ "$choices" == *"__MAX31865__"* ]]; then
    max31865_enabled=1
fi
max31855_enabled=0
if [[ "$choices" == *"__MAX31855__"* ]]; then
    max31855_enabled=1
fi
max6675_enabled=0
if [[ "$choices" == *"__MAX6675__"* ]]; then
    max6675_enabled=1
fi
ws2812_enabled=0
if [[ "$choices" == *"__WS2812__"* ]]; then
    ws2812_enabled=1
fi
ws2812_pio_enabled=0
if [[ "$choices" == *"__WS2812_PIO__"* ]]; then
    ws2812_pio_enabled=1
fi
ws2812_ring_enabled=0
if [[ "$choices" == *"__WS2812_RING__"* ]]; then
    ws2812_ring_enabled=1
fi
ws2812_matrix_enabled=0
if [[ "$choices" == *"__WS2812_MATRIX__"* ]]; then
    ws2812_matrix_enabled=1
fi
relay_enabled=0
if [[ "$choices" == *"__RELAY__"* ]]; then
    relay_enabled=1
fi
birelay_enabled=0
if [[ "$choices" == *"__BIRELAY__"* ]]; then
    birelay_enabled=1
fi
servo_enabled=0
if [[ "$choices" == *"__SERVO__"* ]]; then
    servo_enabled=1
fi
pwm_motor_enabled=0
if [[ "$choices" == *"__PWM_MOTOR__"* ]]; then
    pwm_motor_enabled=1
fi
storage_enabled=0
if [[ "$choices" == *"__STORAGE__"* ]]; then
    storage_enabled=1
fi
lfs_enabled=0
if [[ "$choices" == *"__LFS__"* ]]; then
    lfs_enabled=1
fi
w25q256_enabled=0
if [[ "$choices" == *"__W25Q256__"* ]]; then
    w25q256_enabled=1
fi
c256_pair_enabled=0
if [[ "$choices" == *"__2xC256__"* ]]; then
    c256_pair_enabled=1
fi
mb85rc256v_enabled=0
if [[ "$choices" == *"__MB85RC256V__"* ]]; then
    mb85rc256v_enabled=1
fi
adxl345_enabled=0
if [[ "$choices" == *"__ADXL345__"* ]]; then
    adxl345_enabled=1
fi
mpu6050_enabled=0
if [[ "$choices" == *"__MPU6050__"* ]]; then
    mpu6050_enabled=1
fi
bno055_enabled=0
if [[ "$choices" == *"__BNO055__"* ]]; then
    bno055_enabled=1
fi
hx711_enabled=0
if [[ "$choices" == *"__HX711__"* ]]; then
    hx711_enabled=1
fi
a4988_enabled=0
if [[ "$choices" == *"__A4988__"* ]]; then
    a4988_enabled=1
fi
drv8825_enabled=0
if [[ "$choices" == *"__DRV8825__"* ]]; then
    drv8825_enabled=1
fi
bridge_uart_enabled=0
if [[ "$choices" == *"__BRIDGE_UART__"* ]]; then
    bridge_uart_enabled=1
fi
bridge_i2c_enabled=0
if [[ "$choices" == *"__BRIDGE_i2C__"* ]]; then
    bridge_i2c_enabled=1
fi
bridge_spi_enabled=0
if [[ "$choices" == *"__BRIDGE_SPI__"* ]]; then
    bridge_spi_enabled=1
fi
ld2410_enabled=0
if [[ "$choices" == *"__LD2410__"* ]]; then
    ld2410_enabled=1
fi
can2040_enabled=0
if [[ "$choices" == *"__CAN2040__"* ]]; then
    can2040_enabled=1
fi
mcp2515_enabled=0
if [[ "$choices" == *"__MCP2515__"* ]]; then
    mcp2515_enabled=1
fi
cmt2300a_enabled=0
if [[ "$choices" == *"__CMT2300A__"* ]]; then
    cmt2300a_enabled=1
fi
rfm95_enabled=0
if [[ "$choices" == *"__RFM95__"* ]]; then
    rfm95_enabled=1
fi
rfm69_enabled=0
if [[ "$choices" == *"__RFM69__"* ]]; then
    rfm69_enabled=1
fi
nrf24l01_enabled=0
if [[ "$choices" == *"__nRF24L01__"* ]]; then
    nrf24l01_enabled=1
fi
cc1100_enabled=0
if [[ "$choices" == *"__CC1100__"* ]]; then
    cc1100_enabled=1
fi
cc2531_enabled=0
if [[ "$choices" == *"__CC2531__"* ]]; then
    cc2531_enabled=1
fi
zigbee_enabled=0
if [[ "$choices" == *"__ZIGBEE__"* ]]; then
    zigbee_enabled=1
    cc2531_enabled=1
fi
e07900m10s_enabled=0
if [[ "$choices" == *"__E07900M10S__"* ]]; then
    e07900m10s_enabled=1
fi
w5x00_enabled=0
if [[ "$choices" == *"__W5x00__"* ]]; then
    w5x00_enabled=1
fi
uip_enc28j60_enabled=0
if [[ "$choices" == *"__UIP_ENC28J60__"* ]]; then
    uip_enc28j60_enabled=1
fi
lwip_enc28j60_enabled=0
if [[ "$choices" == *"__LWIP_ENC28J60__"* ]]; then
    lwip_enc28j60_enabled=1
fi
frtcp_enc28j60_enabled=0
if [[ "$choices" == *"__FRTCP_ENC28J60__"* ]]; then
    frtcp_enc28j60_enabled=1
fi
max485_enabled=0
if [[ "$choices" == *"__MAX485__"* ]]; then
    max485_enabled=1
fi
iso1050_enabled=0
if [[ "$choices" == *"__ISO1050__"* ]]; then
    iso1050_enabled=1
fi
sn65hvd230_enabled=0
if [[ "$choices" == *"__sn65hvd230__"* ]]; then
    sn65hvd230_enabled=1
fi
i2c_slave_enabled=0
if [[ "$choices" == *"__I2C_SLAVE__"* ]]; then
    i2c_slave_enabled=1
fi
spi_slave_enabled=0
if [[ "$choices" == *"__SPI_SLAVE__"* ]]; then
    spi_slave_enabled=1
fi
wifi_enabled=0
if [[ "$choices" == *"__WIFI__"* ]]; then
    wifi_enabled=1
fi
bluetooth_enabled=0
if [[ "$choices" == *"__BLUETOOTH__"* ]]; then
    bluetooth_enabled=1
fi
wlan_cyw43439_enabled=0
if [[ "$choices" == *"__WLAN_CYW43439__"* ]]; then
    wlan_cyw43439_enabled=1
fi
wlan_rtl8723_enabled=0
if [[ "$choices" == *"__WLAN_RTL8723__"* ]]; then
    wlan_rtl8723_enabled=1
fi
wlan_esp8266_atmode_enabled=0
if [[ "$choices" == *"__WLAN_ESP8266_ATMODE__"* ]]; then
    wlan_esp8266_atmode_enabled=1
fi
wlan_nina_w102_enabled=0
if [[ "$choices" == *"__WLAN_NinaW102__"* ]]; then
    wlan_nina_w102_enabled=1
fi
hc0x_enabled=0
if [[ "$choices" == *"__HC0x__"* ]]; then
    hc0x_enabled=1
fi

if (( can2040_enabled + ow_pio_enabled + dhtxx_pio_enabled > 2 )); then
    dialog --clear --msgbox \
        "CAN2040, PIO One-Wire, and DHT PIO need three PIO blocks together." \
        7 72
    exit 1
fi

if (( bridge_uart_enabled + bridge_i2c_enabled + bridge_spi_enabled > 1 )); then
    dialog --clear --msgbox "Select only one UART bridge." 7 42
    exit 1
fi
if [[ "$bridge_uart_enabled" -eq 1 && "$ld2410_enabled" -eq 1 ]]; then
    dialog --clear --msgbox "The UART bridge uses both UARTs; disable it for LD2410." 7 68
    exit 1
fi

if ! dialog --clear --title "Frame protocol" \
    --inputbox "Maximum payload bytes (1-64):" 8 52 "64" \
    2>"$choice_file"; then
    printf 'Configuration cancelled.\n' >&2
    exit 1
fi
payload_max="$(<"$choice_file")"
if [[ ! "$payload_max" =~ ^[0-9]+$ ]] ||
    ((${#payload_max} > 2)) ||
    (( 10#$payload_max < 1 || 10#$payload_max > 64 )); then
    dialog --clear --msgbox "Payload size must be an integer from 1 to 64." 7 58
    exit 1
fi
payload_max=$((10#$payload_max))

if ! dialog --clear --title "UART0" \
    --inputbox "UART0 baud rate (1200-4000000):" 8 52 "115200" \
    2>"$choice_file"; then
    printf 'Configuration cancelled.\n' >&2
    exit 1
fi
uart_baud="$(<"$choice_file")"
if [[ ! "$uart_baud" =~ ^[0-9]+$ ]] ||
    ((${#uart_baud} > 7)) ||
    (( 10#$uart_baud < 1200 || 10#$uart_baud > 4000000 )); then
    dialog --clear --msgbox "UART baud rate must be an integer from 1200 to 4000000." 7 66
    exit 1
fi
uart_baud=$((10#$uart_baud))

mkdir -p "$(dirname "$OUTPUT")"
{
    printf '%s\n' '#ifndef FRMEWRK_CONFIG_H' '#define FRMEWRK_CONFIG_H' ''
    printf '%s\n' '#define __PICO__ 1'
    if [[ "$choices" == *"__PICO2__"* ]]; then
        printf '%s\n' '#define __PICO2__ 1'
    fi
    if [[ "$mac_l2_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MAC_L2__ 1'
    fi
    if [[ "$adiscy_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __ADISCY__ 1'
    fi
    if [[ "$ds1307_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __ds1307__ 1'
    fi
    if [[ "$ds3231_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __ds3231__ 1'
    fi
    if [[ "$bmp280_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BMP280__ 1'
    fi
    if [[ "$bme280_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BME280__ 1'
    fi
    if [[ "$bmp085_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BMP085__ 1'
    fi
    if [[ "$bmp180_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BMP180__ 1'
    fi
    if [[ "$bh1750_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BH1750__ 1'
    fi
    if [[ "$tsl2591_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __TSL2591__ 1'
    fi
    if [[ "$veml7700_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __VEML7700__ 1'
    fi
    if [[ "$guvas12sd_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __GUVAS12SD__ 1'
    fi
    if [[ "$temt6000_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __TEMT6000__ 1'
    fi
    if [[ "$tcrt1000_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __TCRT1000__ 1'
    fi
    if [[ "$dht11_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __DHT11__ 1'
    fi
    if [[ "$dht22_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __DHT22__ 1'
    fi
    if [[ "$dhtxx_pio_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __DHTXX_PIO__ 1'
        dhtxx_pio_index=1
        dhtxx_pio_gpio=2
        if [[ "$ow_pio_enabled" -eq 1 ]]; then
            dhtxx_pio_index=0
            dhtxx_pio_gpio=3
        fi
        printf '%s\n' \
            "#define APP_DHTXX_PIO_INDEX ${dhtxx_pio_index}u" \
            '#define APP_DHTXX_PIO_STATE_MACHINE 1u' \
            "#define APP_DHTXX_PIO_GPIO ${dhtxx_pio_gpio}u"
    fi
    if [[ "$ds18b20_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __DS18b20__ 1'
    fi
    if [[ "$ow_pio_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __OW_PIO__ 1'
        printf '%s\n' \
            '#define APP_OW_PIO_INDEX 1u' \
            '#define APP_OW_PIO_STATE_MACHINE 0u' \
            '#define APP_OW_PIO_GPIO 2u'
    fi
    if [[ "$sen_avg_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __SEN_AVG__ 1'
    fi
    if [[ "$sen_minmax_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __SEN_MINMAX__ 1'
    fi
    if [[ "$adc_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __ADC__ 1'
    fi
    if [[ "$btn_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BTN__ 1'
    fi
    if [[ "$multi_btn_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MULTI_BTN__ 1'
    fi
    if [[ "$pir_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __PIR__ 1'
    fi
    if [[ "$hcsr04_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __HCSR04__ 1'
        printf '%s\n' \
            '#define APP_HCSR04_TRIGGER_PIN 2u' \
            '#define APP_HCSR04_ECHO_PIN 3u'
    fi
    if [[ "$max31865_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MAX31865__ 1'
    fi
    if [[ "$max31855_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MAX31855__ 1'
    fi
    if [[ "$max6675_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MAX6675__ 1'
    fi
    if (( max31865_enabled + max31855_enabled + max6675_enabled > 0 )); then
        printf '%s\n' \
            '#define APP_MAX318XX_SPI_INDEX 0u' \
            '#define APP_MAX318XX_MISO_PIN 16u' \
            '#define APP_MAX318XX_SCK_PIN 18u' \
            '#define APP_MAX318XX_MOSI_PIN 19u' \
            '#define APP_MAX318XX_CS_PIN 17u' \
            '#define APP_MAX318XX_SPI_BAUD_RATE 1000000u'
    fi
    if [[ "$ws2812_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WS2812__ 1'
    fi
    if [[ "$ws2812_pio_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WS2812_PIO__ 1'
    fi
    if [[ "$ws2812_ring_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WS2812_RING__ 1'
    fi
    if [[ "$ws2812_matrix_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WS2812_MATRIX__ 1'
    fi
    if [[ "$relay_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __RELAY__ 1'
    fi
    if [[ "$birelay_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BIRELAY__ 1'
    fi
    if [[ "$servo_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __SERVO__ 1'
    fi
    if [[ "$pwm_motor_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __PWM_MOTOR__ 1'
    fi
    if [[ "$storage_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __STORAGE__ 1'
    fi
    if [[ "$lfs_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __LFS__ 1'
    fi
    if [[ "$w25q256_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __W25Q256__ 1'
    fi
    if [[ "$c256_pair_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __2xC256__ 1'
    fi
    if [[ "$mb85rc256v_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MB85RC256V__ 1'
    fi
    if [[ "$adxl345_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __ADXL345__ 1'
    fi
    if [[ "$mpu6050_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MPU6050__ 1'
    fi
    if [[ "$bno055_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BNO055__ 1'
    fi
    if [[ "$hx711_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __HX711__ 1'
    fi
    if [[ "$a4988_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __A4988__ 1'
    fi
    if [[ "$drv8825_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __DRV8825__ 1'
    fi
    if [[ "$max485_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MAX485__ 1'
    fi
    if [[ "$iso1050_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __ISO1050__ 1'
    fi
    if [[ "$sn65hvd230_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __sn65hvd230__ 1'
    fi
    if [[ "$i2c_slave_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __I2C_SLAVE__ 1'
    fi
    if [[ "$spi_slave_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __SPI_SLAVE__ 1'
    fi
    if [[ "$wifi_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WIFI__ 1'
    fi
    if [[ "$bluetooth_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BLUETOOTH__ 1'
    fi
    if [[ "$wlan_cyw43439_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WLAN_CYW43439__ 1'
    fi
    if [[ "$wlan_rtl8723_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WLAN_RTL8723__ 1'
    fi
    if [[ "$wlan_esp8266_atmode_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WLAN_ESP8266_ATMODE__ 1'
    fi
    if [[ "$wlan_nina_w102_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WLAN_NinaW102__ 1'
    fi
    if [[ "$hc0x_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __HC0x__ 1'
    fi
    if [[ "$bridge_uart_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BRIDGE_UART__ 1'
        printf '%s\n' \
            '#define APP_BRIDGE_UART0_TX_PIN 0u' \
            '#define APP_BRIDGE_UART0_RX_PIN 1u' \
            '#define APP_BRIDGE_UART1_TX_PIN 4u' \
            '#define APP_BRIDGE_UART1_RX_PIN 5u'
    fi
    if [[ "$bridge_i2c_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BRIDGE_i2C__ 1'
        printf '%s\n' \
            '#define APP_BRIDGE_I2C_UART_INDEX 0u' \
            '#define APP_BRIDGE_I2C_UART_TX_PIN 0u' \
            '#define APP_BRIDGE_I2C_UART_RX_PIN 1u' \
            '#define APP_BRIDGE_I2C_INDEX 0u' \
            '#define APP_BRIDGE_I2C_SDA_PIN 8u' \
            '#define APP_BRIDGE_I2C_SCL_PIN 9u'
    fi
    if [[ "$bridge_spi_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BRIDGE_SPI__ 1'
        printf '%s\n' \
            '#define APP_BRIDGE_SPI_UART_INDEX 0u' \
            '#define APP_BRIDGE_SPI_UART_TX_PIN 0u' \
            '#define APP_BRIDGE_SPI_UART_RX_PIN 1u' \
            '#define APP_BRIDGE_SPI_INDEX 0u' \
            '#define APP_BRIDGE_SPI_MISO_PIN 16u' \
            '#define APP_BRIDGE_SPI_SCK_PIN 18u' \
            '#define APP_BRIDGE_SPI_MOSI_PIN 19u' \
            '#define APP_BRIDGE_SPI_CS_PIN 17u'
    fi
    if [[ "$ld2410_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __LD2410__ 1'
        printf '%s\n' \
            '#define APP_LD2410_UART_INDEX 1u' \
            '#define APP_LD2410_UART_TX_PIN 4u' \
            '#define APP_LD2410_UART_RX_PIN 5u'
    fi
    if [[ "$can2040_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __CAN2040__ 1'
        printf '%s\n' \
            '#define APP_CAN2040_PIO_INDEX 0u' \
            '#define APP_CAN2040_GPIO_RX_PIN 4u' \
            '#define APP_CAN2040_GPIO_TX_PIN 5u' \
            '#define APP_CAN2040_BITRATE 500000u'
    fi
    if [[ "$mcp2515_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MCP2515__ 1'
    fi
    if [[ "$cmt2300a_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __CMT2300A__ 1'
    fi
    if [[ "$rfm95_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __RFM95__ 1'
    fi
    if [[ "$rfm69_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __RFM69__ 1'
    fi
    if [[ "$nrf24l01_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __nRF24L01__ 1'
    fi
    if [[ "$cc1100_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __CC1100__ 1'
    fi
    if [[ "$cc2531_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __CC2531__ 1'
        printf '%s\n' \
            '#define APP_CC2531_UART_INDEX 1u' \
            '#define APP_CC2531_UART_TX_PIN 4u' \
            '#define APP_CC2531_UART_RX_PIN 5u' \
            '#define APP_CC2531_BAUD_RATE 115200u'
    fi
    if [[ "$zigbee_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __ZIGBEE__ 1'
    fi
    if [[ "$e07900m10s_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __E07900M10S__ 1'
    fi
    if [[ "$w5x00_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __W5x00__ 1'
    fi
    if [[ "$uip_enc28j60_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __UIP_ENC28J60__ 1'
    fi
    if [[ "$lwip_enc28j60_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __LWIP_ENC28J60__ 1'
    fi
    if [[ "$frtcp_enc28j60_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __FRTCP_ENC28J60__ 1'
    fi
    printf '\n'
    printf '#define APP_FRAME_MAX_PAYLOAD %su\n' "$payload_max"
    printf '#define APP_UART_BAUD_RATE %su\n' "$uart_baud"
    printf '%s\n' \
        '#define APP_FRAME_RX_TASK_STACK_SIZE 768u' \
        '#define APP_FRAME_RX_TASK_PRIORITY 2u' ''
    printf '%s\n' '#endif'
} > "$OUTPUT"
printf 'Wrote configuration: %s\n' "$OUTPUT"
