# frmewrk1

Initial RP2040/FreeRTOS firmware foundation. The frame codec is independent of
the Pico SDK so it can also be built and tested on a host.

## Frame protocol

The wire layout is:

```
[sync: a5 5a a5 5a]
[dst:u8][src:u8][seq:u8][payload-length:u8][payload][CRC16:BE][END:c0]
```

Payloads are limited to 64 bytes. CRC is CRC-16/CCITT-FALSE (poly `0x1021`,
initial value `0xffff`, no reflection, xorout `0x0000`) over destination
through the final payload byte. The CRC is transmitted most-significant byte
first.

Within the body, `c0` is encoded as `db dc` and `db` as `db dd`. Payload bytes
`a5` and `5a` are additionally encoded as `db 85` and `db 7a`, respectively.
The sync word and final `c0` are not escaped. The parser rejects malformed
escape sequences, unescaped `a5`/`5a` in payloads, oversized frames, and
incorrect CRCs.

## Host tests

```sh
cmake -S . -B build -DBUILD_HOST_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## RP2040 firmware

Install the Raspberry Pi Pico SDK and FreeRTOS-Kernel with its
`portable/ThirdParty/GCC/RP2040` port. Set `PICO_SDK_PATH` and
`FREERTOS_KERNEL_PATH` to those checkouts, then configure with the Pico board
selected by the SDK:

```sh
cmake -S . -B build-pico -DBUILD_HOST_TESTS=OFF
cmake --build build-pico
```

The initial receive task polls UART0 at 115200 baud (GPIO 0 TX, GPIO 1 RX) and
passes validated frames to the weak `app_on_frame()` hook. Override that hook
in the application to consume frames. The receive task reports discarded
malformed frames on standard output.

## Optional MAC layer

`__MAC_L2__` enables the transport-independent MAC in
`include/frmewrk/mac_l2.h`. It permits one outstanding frame, waits for bus
silence and the configured IFS, then adds bounded exponential slot jitter.
It retries until the configured retry count is exhausted or a matching ACK is
reported. The CRC/frame format has no ACK control type, so the application must
define/decode its ACK representation and call `mac_l2_ack_received()`.

The application supplies a nonblocking all-or-nothing write callback, a random
number callback, and a completion callback. Call `mac_l2_note_bus_activity()`
for each received byte and `mac_l2_poll()` periodically from task context.
The UART RX task provides the weak `app_on_bus_activity()` hook for connecting
received-byte activity to the MAC. Serialize all MAC API calls in one task or
protect them with an application lock; do not call the MAC from an ISR.

## Optional RTC drivers

`__ds1307__` and `__ds3231__` enable the corresponding RTC drivers. Both expose
validated date/time read and write operations through register-based I2C
callbacks. The RP2040 adapter in `pico_i2c.h` accepts the I2C peripheral,
SDA/SCL pins, baud rate, and timeout at initialization; external bus pull-ups
are still required.

The DS1307 helper enables its 1 Hz square-wave output (not an alarm). The
DS3231 helper enables Alarm 1 at 1 Hz and its active-low interrupt output.
Route the RTC output to a GPIO interrupt, call `rtc_irq_isr()` from that ISR
to notify a task, then call `rtc_process_irq()` in task context. DS3231 alarm
flags are cleared there; its return value distinguishes an event, no pending
event, and an I2C error. DS3231 date/time reads fail while its oscillator stop
flag is set; supported years are 2000-2099.

## Optional BMP280/BME280 drivers

`__BMP280__` and `__BME280__` enable the matching chip ID in the shared driver.
Initialization loads factory calibration coefficients and configures x1
temperature/pressure oversampling (plus x1 humidity for BME280) in normal
conversion mode. `bmp280_read_sample()` reports temperature in hundredths of
a degree Celsius, pressure in Pa, and BME280 relative humidity in hundredths
of a percent. A busy conversion or I2C/compensation error is reported as
failure. The driver accepts I2C address `0x76` or `0x77` and uses the same
callback-based Pico I2C adapter as the RTC modules.

## Optional BMP085/BMP180 drivers

`__BMP085__` and `__BMP180__` enable the shared BMP085/BMP180 driver at I2C
address `0x77`. It loads the factory coefficients and exposes a non-blocking
measurement sequence: call `bmp180_start_measurement()` with oversampling
0-3, then poll `bmp180_poll()` until it returns ready or error. Conversion
waits use the supplied millisecond clock, so the task can sleep instead of
busy-waiting. Results use hundredths of a degree Celsius and Pa. The Pico
adapter can be bound through its register-read/write callbacks.

## Optional DHT11/DHT22 drivers

`__DHT11__` and `__DHT22__` enable the GPIO driver. Initialize it with the
sensor model and GPIO number, then call `dht_read()` no more often than once
every two seconds. It checks pulse timing and checksum, returning temperature
and humidity in hundredths of their respective units. Use an external data
pull-up. The timing-critical capture masks interrupts briefly; use the PIO
variant for applications that cannot tolerate that latency.

## Optional DS18B20 One-Wire bus

`__DS18b20__` enables GPIO One-Wire ROM discovery for up to eight devices per
bus. The API broadcasts a 12-bit temperature conversion, then reads each
device by ROM and validates its scratchpad CRC. Conversion is asynchronous:
start it with `ds18b20_start_conversion()` and poll until ready. Temperature
is reported in milli-degrees Celsius. Use external VDD and an external
One-Wire pull-up; parasitic-power strong-pull-up mode is not implemented.

## Optional sensor metrics and alarms

`__SEN_AVG__` enables per-sensor rolling history of the latest ten
`(timestamp_ms, value)` samples. The API returns history oldest-first, integer
average, and trend as the newest-minus-oldest value. Allocate one `sen_series_t`
per sensor, initialize it with `sen_series_reset()`, and serialize its access
from task context.

`__SEN_MINMAX__` enables per-sensor threshold monitoring. Configure distinct
minimum and maximum values, then call `sen_minmax_update()` for each reading.
It reports state transitions (clear, low, or high), allowing the application
to emit an alarm once when the state changes rather than on every sample.

## Optional ADC sensors

`__ADC__` enables RP2040 ADC inputs 0-3 on GPIO 26-29. Configure one
`adc_sensor_t` per input with an oversampling count and inter-sample delay in
microseconds, then call `adc_sensor_read_raw()` for the averaged 12-bit result
(0-4095). Serialize ADC access from task context because the RP2040 ADC input
selector is shared; voltage scaling and sensor-specific conversion remain
the application's responsibility.

## Optional GPIO buttons

`__BTN__` enables interrupt-driven GPIO buttons with configurable active level
and debounce interval. Initialize one manager, register caller-owned `button_t`
objects, and consume `button_event_t` values from a task with
`button_manager_get_event()`. Events identify the configured `user_id`, pin,
and timestamp; the task can forward them to the CLI or application alarm
handler. Queue overflow is counted by `button_manager_dropped_events()`.
This driver owns the RP2040 global GPIO callback, supports one manager, and
configures an internal pull-up for active-low buttons or pull-down for
active-high buttons.

`__MULTI_BTN__` uses the same manager and event queue for click, double-click,
triple-click, and long-click classification. Register each `multibutton_t`
with debounce, multi-click-window, and long-click thresholds. Call
`multibutton_process()` regularly from task context with the current
millisecond uptime; long-click events are emitted while held, and single or
double clicks wait for the multi-click window to expire. Triple-click events
are emitted when the third press is released.

`__PIR__` enables interrupt-driven PIR inputs through the same manager and
queue. Register a `pir_sensor_t` with its active level and debounce interval.
The task receives motion-start and motion-clear transitions with the sensor
ID and timestamp, so it can forward alarms to the CLI without doing I/O in
the ISR.

## Optional WS2812 strips

`__WS2812__` enables a PIO-driven RGB LED strip driver. Supply caller-owned
pixel storage, a free PIO state machine, and the data GPIO when initializing a
strip. Set RGB values with `ws2812_set_pixel()` and transmit them with
`ws2812_show()`. Each instance can control a separate strip; the output order
is GRB as required by WS2812 devices.

`__WS2812_RING__` provides a fixed 12-LED ring wrapper with its own pixel
buffer. It uses the same PIO strip driver and exposes indexed RGB updates,
show, clear, and deinitialization.

`__WS2812_MATRIX__` provides an 8x8 coordinate-based wrapper with a fixed
64-pixel buffer. The origin is the top-left corner; select serpentine wiring
at initialization to reverse the pixel direction on alternating rows.

## Optional relays

`__RELAY__` enables independent GPIO relay instances with active-high or
active-low outputs. `relay_set()` controls steady on/off state;
`relay_pulse()` turns a relay on for 100 ms through 5 minutes, then requires
regular `relay_process()` calls to turn it off. `relay_schedule()` applies an
on/off transition after the same configurable delay range. Delays use a
caller-supplied wrapping millisecond clock.

## Optional two-coil latching relays

`__BIRELAY__` enables dual set/reset-coil GPIO control. Initialize with the
assumed retained state and coil actuation duration (10-1000 ms). On/off
commands pulse only the required coil; `birelay_pulse()` turns the relay on
for 100 ms through 5 minutes, then pulses reset. `birelay_schedule()` delays
an on/off transition. Call `birelay_process()` regularly from task context to
finish coil pulses and timer transitions; both coil outputs are de-energized
between operations.

## Optional ADXL345 accelerometer

`__ADXL345__` enables the I2C driver at address `0x53` or `0x1d`, configured
for 100 Hz, full-resolution ±2 g samples and a data-ready interrupt on INT1.
`adxl345_calibrate()` averages stationary samples with the sensor's +Z axis
pointing up and applies software offsets. Samples are returned in milli-g.
The optional FreeRTOS task reports samples and I2C errors through its callback;
connect the sensor's INT1 pin to a GPIO ISR that calls `adxl345_irq_isr()`.
`adxl345_stop_task()` requests task shutdown; wait until its task handle is
cleared before calibration or other exclusive I2C access.

## Optional MPU6050 IMU

`__MPU6050__` enables the I2C driver at address `0x68` or `0x69`, configured
for 100 Hz, ±2 g acceleration and ±250 degrees/second angular rate. Samples
include acceleration in milli-g, angular rate in milli-degrees/second, and
temperature in milli-degrees Celsius. `mpu6050_calibrate()` averages stationary
samples with +Z pointing up and applies software offsets. The optional
FreeRTOS task reports samples and I2C errors through a callback; connect INT
to a GPIO ISR that calls `mpu6050_irq_isr()`. Stop the task and wait for its
handle to clear before calibration or exclusive I2C access.

## Optional BNO055 fusion IMU

`__BNO055__` enables the I2C driver at address `0x28` or `0x29` in NDOF fusion
mode. Samples report acceleration in milli-m/s², angular rate in
milli-degrees/second, Euler heading/roll/pitch in centi-degrees, temperature
in milli-degrees Celsius, and the four 0-3 calibration levels.
`bno055_save_calibration()` saves the 22 offset bytes only after all calibration
levels reach 3; `bno055_restore_calibration()` writes saved offsets and returns
to NDOF mode. Stop the sampling task before saving/restoring calibration or
configuring interrupts.

Use `bno055_set_interrupts()` with the public `BNO055_INTERRUPT_*` mask bits
to enable and unmask BNO055 interrupt sources, connect the configured INT pin
to a GPIO ISR, and call `bno055_irq_isr()` there. The task then reports an
interrupt event with the latched `INT_STATUS` byte and a fresh sample. Sensor-
specific threshold/settings registers retain their device defaults.

## Optional HX711 load-cell ADC

`__HX711__` enables a GPIO-driven HX711 driver. Initialize it with DOUT, SCK,
and gain/channel (`HX711_GAIN_A_128`, `HX711_GAIN_A_64`, or
`HX711_GAIN_B_32`). Reads wait for DOUT-ready with a bounded timeout, decode
the signed 24-bit sample, and keep each SCK high pulse below 50 microseconds
with interrupts briefly disabled. The first conversion is discarded when a
non-default gain is selected or changed, since the gain selection applies to
the next conversion. Use `hx711_read_average()` and `hx711_tare()` for
averaging/zeroing; `hx711_set_scale()` and `hx711_read_units()` convert using
caller-calibrated counts per unit. Serialize access to each instance from task
context; do not call the driver from an ISR.

## Optional A4988/DRV8825 stepper drivers

`__A4988__` and `__DRV8825__` enable the common GPIO step/dir driver. Initialize
each motor with its step and direction GPIOs and optional enable/mode pins
(`mode_pins` order: MS1/MS2/MS3 for A4988, M0/M1/M2 for DRV8825). The enable
polarity and positive direction level are configurable. `stepper_set_microstep()`
supports full through 1/16 step on A4988 and full through 1/32 on DRV8825;
without mode pins, the driver starts in full-step mode. Motors with an enable
pin start disabled and must be explicitly enabled before movement.

`stepper_move_steps()` performs a blocking constant-period move: positive step
counts use the configured positive direction, negative counts reverse it, and
the requested period between step edges must be at least 6 microseconds. The
function busy-waits, so serialize access to each motor and call it from an
application task suited to blocking motion. Acceleration ramps, homing, and
limit-switch handling are left to the application.

## Optional UART0/UART1 bridge

`__BRIDGE_UART__` replaces the default frame-receive task with a bidirectional
raw-byte bridge between UART0 and UART1. The default pin pairs are UART0 TX/RX
GPIO 0/1 and UART1 TX/RX GPIO 4/5, at `APP_UART_BAUD_RATE`; generated settings
can be edited in `config.h`. The bridge uses separate caller-owned ring buffers
for both directions and UART RX interrupts to avoid polling loss. The default
buffers hold up to 511 queued bytes per direction; buffer overflow is counted
by `uart_bridge_get_dropped_bytes()`. The bridge owns both UART peripherals and
registers shared RX IRQ handlers while active. `uart_bridge_stop_task()`
requests asynchronous shutdown; wait for its task handle to clear before
restarting or reusing the bridge. It uses 8N1 with no hardware flow control, so
both ends should use matching baud rates and sustained input must not exceed
the opposite UART's transmit capacity.

## Optional UART/I2C master bridge

`__BRIDGE_i2C__` connects a UART to an RP2040 I2C master. UART RX is handled
in an interrupt; valid CRC-checked frames enter a FreeRTOS request queue, and
a worker task performs the I2C transaction and sends the response frame. The
default configuration uses UART0 GPIO 0/1 at `APP_UART_BAUD_RATE`, I2C0 SDA/SCL
GPIO 8/9 at 400 kHz, a 100 ms transaction timeout, and a four-request queue.
Pins, bus instances, rates, timeout, and queue depth are configurable with the
`APP_BRIDGE_I2C_*` macros. Use appropriate external pull-ups on the I2C bus.

The request payload is `[op][7-bit I2C address][write length][read length]`
followed by the write bytes. Operations are `0x01` write-only, `0x02`
read-only, and `0x03` combined write-then-read (repeated start). A response
reverses the frame source/destination and returns
`[op|0x80][status][read length][read bytes]`; status is 0 for success, 1 for
invalid request, 2 for I2C error/timeout, and 3 for unsupported operation.
Reads are limited to 61 bytes and writes to 60 bytes by the 64-byte frame
payload limit. Queue-full requests and malformed frames are counted by
`uart_i2c_bridge_get_stats()`. This option owns the configured UART and cannot
be enabled together with `__BRIDGE_UART__`.

## Optional UART/SPI master bridge

`__BRIDGE_SPI__` uses the same UART-frame/IRQ/worker-task architecture to
control an SPI master. Defaults are UART0 TX/RX GPIO 0/1, SPI0 MISO/SCK/MOSI
GPIO 16/18/19, CS GPIO 17, 1 MHz, mode 0, and active-low chip select. The
`APP_BRIDGE_SPI_*` macros configure the UART/SPI instances, pins, rates,
clock mode, chip-select timing, and request queue.

The request payload is `[0x01][write length][read length][write bytes]`.
Transfer lengths are each 1-61 bytes; the clock count is the larger length,
and `0xff` is transmitted for extra read clocks. The response reverses frame
source/destination and returns `[0x81][status][read length][received bytes]`.
Received bytes start at the first SPI clock, including clocks used to send
command bytes. Status values are 0 for success, 1 for invalid request, 2 for
transfer error, and 3 for unsupported operation. Queue overflow, malformed
frames, transfer failures, and response failures are available through
`uart_spi_bridge_get_stats()`. Only one of the UART, UART/I²C, or UART/SPI
bridge modes may be enabled at a time.

## Configuration

`bash scripts/menuconfig.sh` provides a `dialog` checklist for the RP2040
target and optional MAC, RTC, BMP280/BME280, BMP085/BMP180, DHT, DS18B20,
sensor metrics, min/max alarms, and ADC sensors, plus payload-size and
UART-baud settings, GPIO buttons, multi-click buttons, PIR inputs, WS2812
strips, a 12-LED ring, an 8x8 matrix, single-coil and latching relays, and the
ADXL345 accelerometer, MPU6050 IMU, BNO055 fusion IMU, HX711 load-cell ADC,
A4988, and DRV8825 stepper drivers.
The UART bridge options use the standard UART0/UART1 pin pairs, with the
UART/I2C and UART/SPI master bridges as alternatives.
It writes `include/frmewrk/config.h`. Use `bash scripts/menuconfig.sh --defaults`
to generate the initial RP2040 defaults without `dialog`; `--help` shows its
command-line options.