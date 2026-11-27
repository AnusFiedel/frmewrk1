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
    __PICO__ "RP2040 / Pico SDK + FreeRTOS target" on \
    __MAC_L2__ "Bus idle, IFS, backoff/jitter and retry MAC" on \
    __ds1307__ "DS1307 RTC driver and 1 Hz IRQ output" off \
    __ds3231__ "DS3231 RTC driver and alarm IRQ" off \
    __BMP280__ "BMP280 temperature/pressure sensor" off \
    __BME280__ "BME280 temperature/pressure/humidity sensor" off \
    __BMP085__ "BMP085 temperature/pressure sensor" off \
    __BMP180__ "BMP180 temperature/pressure sensor" off \
    __DHT11__ "DHT11 GPIO temperature/humidity sensor" off \
    __DHT22__ "DHT22 GPIO temperature/humidity sensor" off \
    __DS18b20__ "DS18B20 multi-device One-Wire bus" off \
    __SEN_AVG__ "Sensor average, trend and 10-sample history" off \
    __SEN_MINMAX__ "Per-sensor minimum/maximum alarm states" off \
    __ADC__ "RP2040 ADC channels with per-channel oversampling" off \
    __BTN__ "GPIO buttons with ISR, debounce and task events" off \
    __MULTI_BTN__ "Click, double/triple-click and long-click events" off \
    __PIR__ "PIR motion detection with ISR and task events" off \
    __WS2812__ "PIO-driven addressable RGB LED strips" off \
    __WS2812_RING__ "12-LED WS2812 ring helper" off \
    __WS2812_MATRIX__ "8x8 WS2812 RGB matrix helper" off \
    __RELAY__ "GPIO relay on/off, pulse and delayed timer" off \
    __BIRELAY__ "Two-coil latching relay with set/reset control" off \
    __ADXL345__ "ADXL345 accelerometer with calibration and IRQ task" off \
    __MPU6050__ "MPU6050 6-axis IMU with calibration and IRQ task" off \
    __BNO055__ "BNO055 fusion IMU with calibration and IRQ task" off \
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
dht11_enabled=0
if [[ "$choices" == *"__DHT11__"* ]]; then
    dht11_enabled=1
fi
dht22_enabled=0
if [[ "$choices" == *"__DHT22__"* ]]; then
    dht22_enabled=1
fi
ds18b20_enabled=0
if [[ "$choices" == *"__DS18b20__"* ]]; then
    ds18b20_enabled=1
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
ws2812_enabled=0
if [[ "$choices" == *"__WS2812__"* ]]; then
    ws2812_enabled=1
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
    if [[ "$mac_l2_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MAC_L2__ 1'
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
    if [[ "$dht11_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __DHT11__ 1'
    fi
    if [[ "$dht22_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __DHT22__ 1'
    fi
    if [[ "$ds18b20_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __DS18b20__ 1'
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
    if [[ "$ws2812_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __WS2812__ 1'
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
    if [[ "$adxl345_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __ADXL345__ 1'
    fi
    if [[ "$mpu6050_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __MPU6050__ 1'
    fi
    if [[ "$bno055_enabled" -eq 1 ]]; then
        printf '%s\n' '#define __BNO055__ 1'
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
