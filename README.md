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

## RP2350 / Pico 2 firmware

Select `__PICO2__` to compile the shared Pico SDK drivers for the RP2350
Cortex-M33 target. CMake defaults to `PICO_BOARD=pico2` and requires the
`rp2350-arm-s` Pico SDK platform. The FreeRTOS-Kernel import must include its
RP2350 ARM port; older RP2040-only kernel checkouts will fail
configuration rather than silently use the wrong port. `configCPU_CLOCK_HZ`
defaults to 150 MHz for Pico 2 and should be updated if the system clock is
changed.

```sh
cmake -S . -B build-pico2 -DBUILD_HOST_TESTS=OFF -DPICO_BOARD=pico2
cmake --build build-pico2
```

## ESP32 firmware (classic ESP32)

`__ESP32__` selects the shared ESP32 target support. `__ESP32_WROOM__` selects
classic ESP32/WROOM modules, `__ESP32_Cx__` selects ESP32-C2/C3/C6/C61 targets,
and `__ESP32_Sx__` selects ESP32-S2/S3 targets. `__ESP32_x__` remains available
as a compatibility alias for the classic ESP32 target. The ESP-IDF configuration
in `esp32/main/include` must enable exactly the applicable family macros and
the selected IDF target must match; Cx, Sx and WROOM macros are mutually
exclusive.

The initial target reuses the shared frame
codec and MAC logic; Pico-specific peripheral modules are not included. It
receives frames on UART1 (GPIO 16 RX, GPIO 17 TX) at 115200 baud. Override the
UART settings in that target's `frmewrk/config.h` for boards where those pins
are unavailable. The application can override the weak `app_on_frame()` hook.

Build with ESP-IDF 5.x:

```sh
idf.py -C esp32 set-target esp32       # WROOM/classic
# idf.py -C esp32 set-target esp32c3   # ESP32-Cx
# idf.py -C esp32 set-target esp32s3   # ESP32-Sx
idf.py -C esp32 build
```

## BL616 firmware

`__BL616__` is selected by the separate Bouffalo SDK project in `bl616/`.
This initial target supports the BL616 DevKit (`CHIP=bl616`, `BOARD=bl616dk`)
and reuses the shared frame codec and MAC logic. It reads frames from the
board's default test UART (UART1) at 115200 baud. Other Pico-specific
peripheral modules are not included in this target.

Set `BL_SDK_BASE` to an official Bouffalo SDK checkout and use its GCC
toolchain, then build with:

```sh
make -C bl616 BL_SDK_BASE=/path/to/bouffalo_sdk CHIP=bl616 BOARD=bl616dk
```

The UART baud rate and FreeRTOS task settings are in
`bl616/include/frmewrk/config.h`. Override `app_on_frame()` in the application
to consume decoded frames.

## W806 firmware

`__W80X__` provides WinnerMicro W801/W806 target support by the adapter sources
in `w80x/`. Set `APP_W80X_VARIANT` to `"W801"` or `"W806"` in the W80x config
header. W806 uses UART1 (PB6 TX, PB7 RX); W801 must use pins and UART instances
provided by the selected W801 SDK variant. Both variants run the shared frame
parser in a FreeRTOS task at 115200 baud by default. The referenced SDK
checkout is a community-maintained SDK
clone; verify its API and board pin mapping against the specific SDK/board
version in use.

The W806 SDK uses a root-oriented Makefile rather than an independently
configurable project build. To integrate this source set, copy
`w80x/main.c`, `w80x/wm_hal_msp.c`, and `w80x/include/frmewrk/config.h` into
the SDK's `app/src/` tree (put the config header under
`app/src/include/frmewrk/`). Replace the SDK's `app/src/main.c` and
`app/src/wm_hal_msp.c`; also copy `src/frame.c` and
`src/mac_l2.c` into `app/src/`, and copy `include/frmewrk/frame.h` plus
`include/frmewrk/mac_l2.h` into `app/src/include/frmewrk/`. Keep the SDK's
`wm_it.c` so its core-timer handler is retained.
Then configure the SDK toolchain with `make menuconfig` and build from its
root with `make`. The SDK demo's FreeRTOS heap region is used by this entry
point; check that it matches the memory layout of the selected W806 board.

`__WLAN_W80x__` enables callback-based W80x WLAN/AT handling. It supplies
station-connect, disconnect, and connection-state operations while the
application provides the vendor SDK command executor.

## Other MCU targets

`__nrf52840__` marks nRF52840 targets. It does not replace an nRF Connect SDK,
Nordic SoftDevice, or board support package.

`__LF_RV110X__` marks Luxfox RV110x targets. An RV110x SDK and board adapter
must supply Linux/Buildroot or Rockchip-specific services before enabling it.

`__BLUEPILL__` and `__BLACK_PILL__` mark STM32 Blue Pill and Black Pill targets.
The macros are mutually exclusive and do not imply a vendor HAL or board
configuration on their own.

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

## Optional address discovery frames

`__ADISCY__` enables the frame-payload codec in `include/frmewrk/adiscy.h` for
CLI-driven address discovery and assignment. It defines broadcast `0xff`,
unassigned `0xfe`, and usable node addresses `0x00`-`0xfd`. Messages are
identified by the payload prefix `[0xad, version=1, opcode]` and carry a
big-endian 32-bit transaction ID. Opcode 1 DISCOVER is 7 bytes total; opcode 2
ANNOUNCE and opcode 3 ASSIGN append a big-endian 64-bit device ID and one
address byte (16 bytes total); opcode 4 ASSIGN_RESULT adds a final status byte
(`0` rejected, `1` accepted; 17 bytes total). The application or CLI must
handle response timing/collisions, device-ID provisioning, address allocation,
and persistence; this module only encodes and validates frames.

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

## Optional BH1750 ambient-light sensor

`__BH1750__` enables the non-blocking one-shot driver. Initialize it with
address `BH1750_ADDRESS_LOW` (`0x23`) or `BH1750_ADDRESS_HIGH` (`0x5c`), a
resolution mode, and MTreg (31-254; default 69). Bind `pico_i2c_read_raw()` and
`pico_i2c_write_raw()` to the shared I2C bus, then call
`bh1750_start_measurement()` and poll `bh1750_poll()` with the current
millisecond tick. Polling reports pending until the conversion completes;
ready samples contain the raw count and illuminance in milli-lux. High
resolution mode 2 reports twice the count per lux and is scaled accordingly.
The sensor uses one-time conversions, so each completed sample needs a new
start call.

## Optional TSL2591 light sensor

`__TSL2591__` enables the I2C driver at address `0x29`. Select one of six
integration periods (100-600 ms) and one of four gains (1x-9876x) during
initialization. Start a conversion and poll with the wrapping millisecond
clock; ready samples report full-spectrum and infrared raw counts plus
illuminance in milli-lux. Saturated samples are flagged and report zero lux.
The driver uses the shared register-based Pico I2C adapter.

## Optional VEML7700 ambient-light sensor

`__VEML7700__` enables the I2C driver at address `0x10`. Select integration
time (25-800 ms) and gain (1x, 2x, 1/8x, or 1/4x) at initialization. The
non-blocking one-shot API returns ALS and white-channel raw counts and
illuminance in milli-lux; saturation is reported separately. The conversion
scales the ALS count using the selected integration time and gain. Use the
shared register-based Pico I2C adapter.

## Optional SHT20/SHT21/SHT25 and SHT30/SHT31/SHT35 sensors

`__SHT__` enables the shared I2C temperature and humidity driver. SHT2x
sensors use address `0x40`; SHT3x sensors use `0x44` or `0x45`. Pass the exact
model and address to `sht_init()`, then use `sht_start_measurement()` and
`sht_poll()` with the current millisecond tick. Samples contain temperature in
hundredths of a degree Celsius and relative humidity in hundredths of a
percent. Both families validate Sensirion CRC-8 checksums. The Pico adapter
uses the shared raw I2C callbacks.

## Optional DHT11/DHT22 drivers

`__DHT11__` and `__DHT22__` enable the GPIO driver. Initialize it with the
sensor model and GPIO number, then call `dht_read()` no more often than once
every two seconds. It checks pulse timing and checksum, returning temperature
and humidity in hundredths of their respective units. Use an external data
pull-up. The timing-critical capture masks interrupts briefly; use the PIO
variant for applications that cannot tolerate that latency.

`__DHTXX_PIO__` enables `dht_pio_t` pulse capture without masking interrupts.
Choose `DHT_MODEL_11` or `DHT_MODEL_22` at initialization; this macro alone
supports either model. `dht_pio_read()` enforces a two-second minimum interval
and reuses the shared checksum and sample decoder. The default uses PIO1,
state machine 1, GPIO 2; serialize access and reserve that state machine.
CAN2040, PIO One-Wire, and DHT PIO cannot all be enabled together because
CAN2040 and PIO One-Wire each reserve an entire PIO block.

## Optional MAX31865/MAX31855/MAX6675 converters

The matching `__MAX31865__`, `__MAX31855__`, and `__MAX6675__` macros enable a
shared SPI driver. MAX31855 samples include thermocouple and cold-junction
temperatures; MAX6675 reports thermocouple temperature and open-probe status;
MAX31865 reports RTD temperature, resistance, and fault status. Readings use
centi-degrees Celsius, and `sample.valid` separates sensor faults from SPI
transfer failures. MAX31855 fault status includes the fault flag in bit 7;
other fault bits are device-specific.

Initialize with `max318xx_init()` or use the default SPI0 pins (MISO/SCK/MOSI
16/18/19, CS GPIO 17, 1 MHz) with `max318xx_init_default()`. For MAX31865,
configure nominal and reference resistance, wiring count, and mains filter;
defaults in the helper are Pt100 and 430 ohms. Calls are synchronous and must
be serialized with other users of that SPI peripheral. MAX31865 reads return
not-ready until its initial conversion has settled (about 100 ms). Set
`three_wire` for 3-wire RTDs; the cleared bit supports 2- or 4-wire wiring.
`fifty_hz` selects the 50 Hz filter; its default selects 60 Hz. Pass
`APP_MAX318XX_CS_PIN` as the `chip_select_pin` argument to use the menu default.

## Optional DS18B20 One-Wire bus

`__DS18b20__` enables GPIO One-Wire ROM discovery for up to eight devices per
bus. The API broadcasts a 12-bit temperature conversion, then reads each
device by ROM and validates its scratchpad CRC. Conversion is asynchronous:
start it with `ds18b20_start_conversion()` and poll until ready. Temperature
is reported in milli-degrees Celsius. Use external VDD and an external
One-Wire pull-up; parasitic-power strong-pull-up mode is not implemented.
When both `__DS18b20__` and `__OW_PIO__` are enabled, initialize an
`onewire_pio_t` and pass it to `ds18b20_bus_init_pio()` to use PIO timing;
the DS18B20 bus borrows that initialized PIO instance, so keep it alive and
serialize access.

## Optional PIO One-Wire bus

`__OW_PIO__` enables PIO-timed One-Wire reset, presence detection, bit, and
byte operations through `onewire_pio_t`. The default is PIO1, state machine 0,
GPIO 2; `onewire_pio_init_default()` uses those settings. Read and write bits
are transferred LSB-first. Serialize access to each instance because PIO FIFO
transactions are synchronous; serialize initialization and teardown on each
PIO block as well. The program occupies the full 32-instruction PIO memory
block, so reserve that entire PIO block for One-Wire. The primitives share one
program image between buses on the same PIO block; each bus needs a different
state machine and GPIO. The primitives do not implement ROM search or strong
pull-up for parasite-powered devices. Provide an external pull-up to 3.3 V and
adjust the defaults if another PIO module uses that block.

## Optional TMP36, NTC10K/NTC20K, PN532 and RL136 modules

`__TMP36__` enables a callback-based TMP36 temperature converter. Initialize it
with the ADC callback, supply voltage in millivolts, and ADC maximum count;
readings are returned in centi-degrees Celsius. `__NTC__` enables a Beta-model
NTC10K or NTC20K converter with a fixed resistor equal to the nominal thermistor
resistance. It accepts ADC callback, maximum count, Beta value, and nominal
temperature (default 25 C).

`__PN532__` enables a minimal I2C PN532 NFC reader. Initialize it at address
`0x24`, configure SAM, read the firmware version, and poll passive targets with
the raw I2C callbacks. `__RL136__` enables a digital fill-level/flood sensor
through a callback or `rl136_init_gpio()` on Pico; `active_low` selects the
sensor's alarm polarity.

## Optional CJMCU-3247 0-20 mA module

`__CJMCU3247__` enables a callback-based 0-20 mA input converter. Initialize
it with the ADC callback, ADC reference voltage in millivolts, maximum ADC
count, and shunt resistance in milliohms. `cjmcu3247_read_microamp()` returns
the measured current in microamperes. The module does not impose a sensor
interpretation beyond the current-loop reading.

## Optional three-channel software UART

`__SOFTUART__` enables three IRQ-timed software UART channels without PIO.
Initialize with `softuart_init()`, configure each channel with
`softuart_configure_channel(index, tx_pin, rx_pin)`, and use
`softuart_write()`, `softuart_write_bytes()`, `softuart_available()`, and
`softuart_read()`. The implementation uses GPIO falling-edge IRQs for RX start
bits and a repeating timer for half-bit RX sampling and TX bit timing. It uses
8-N-1 frames and fixed 128-byte RX/TX ring buffers. TX pins idle high and RX
pins use the Pico internal pull-up. Supported baud rates are 300-500000 baud;
all channels share one timing block and must use distinct GPIO pins.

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

## Optional GUVA-S12SD UV sensor

`__GUVAS12SD__` enables an analog input wrapper using the shared ADC
oversampling driver. Configure the ADC channel, oversampling and sample delay,
the ADC reference voltage in millivolts, an optional dark-offset voltage, and
the calibrated millivolts per UV index. `guvas12sd_read_sample()` returns the
averaged ADC code, measured millivolts, and UV index in hundredths. The UV
conversion is calibration-based because the analog output depends on the
sensor module's amplifier and analog supply; calibrate it against a known
UV-index reference. The dark offset is subtracted before calculating the UV
index and defaults to zero.

## Optional TEMT6000 ambient-light sensor

`__TEMT6000__` enables an analog input wrapper using the shared ADC
oversampling driver. Configure the ADC channel, oversampling and sample delay,
the ADC reference voltage, an optional dark offset, and calibrated sensitivity
in hundredths of a millivolt per lux. `temt6000_read_sample()` returns the ADC
code, measured millivolts, and illuminance in milli-lux. Saturation at the ADC
full-scale code is flagged. The sensitivity is module-specific; calibrate it
against a known illuminance reference.

## Optional TCRT1000 reflective sensor

`__TCRT1000__` enables an analog input wrapper using the shared ADC
oversampling driver. Configure the ADC channel, oversampling and sample delay,
the ADC reference voltage, and measured dark/bright endpoint voltages.
`tcrt1000_read_sample()` reports the ADC code, millivolts, and relative
reflectance in hundredths of a percent, clamped to 0-100%. The endpoint order
handles either analog polarity. This is a relative reflectance value, not a
distance measurement; protect the RP2040 input from signals above 3.3 V.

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

## Optional HC-SR04 ultrasonic sensor

`__HCSR04__` enables a periodic FreeRTOS task that triggers an HC-SR04 and
measures its echo pulse. Samples report distance in millimeters, a timestamp,
and a status distinguishing valid readings, missing rising edges, and an echo
line stuck high. The default trigger/echo pins are GPIO 2/3; configure a
`hcsr04_t` with `hcsr04_init(&sensor, APP_HCSR04_TRIGGER_PIN,
APP_HCSR04_ECHO_PIN, APP_HCSR04_TIMEOUT_US, APP_HCSR04_INTERVAL_MS)` and start
it with `hcsr04_start_task()`. Wait for the task handle to clear after stopping
before reusing its pins. The task polls the echo line during each measurement,
so no GPIO IRQ callback is installed. Keep the measurement interval at least
60 ms to avoid overlapping pings from one sensor; coordinate multiple sensors
so their pings do not overlap. HC-SR04 echo output is 5 V; use a voltage
divider or level shifter before connecting it to the RP2040.

## Optional WS2812 strips

`__WS2812__` enables a PIO-driven RGB LED strip driver. Supply caller-owned
pixel storage, a free PIO state machine, and the data GPIO when initializing a
strip. Set RGB values with `ws2812_set_pixel()` and transmit them with
`ws2812_show()`. Each instance can control a separate strip; the output order
is GRB as required by WS2812 devices.

`__WS2812_PIO__` is an alternative feature macro for the same PIO strip driver;
it does not add a separate backend or change the API.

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

## Optional servo PWM

`__SERVO__` enables 50 Hz hardware-PWM control. Initialize a servo with its
GPIO and calibrated minimum/maximum pulse widths (400-2600 us), then set an
angle from 0 to 180 degrees or an explicit pulse width. `servo_deinit()`
releases its PWM channel. Two servo channels may share a PWM slice; reserve
that slice for servo outputs because its period is shared. The initial output
is set to the configured minimum pulse.

## Optional PWM DC motor

`__PWM_MOTOR__` enables a bidirectional motor output for a three-input H-bridge
(PWM enable plus two direction inputs). Configure a PWM frequency from
100 Hz to 20 kHz and command signed speed in thousandths, from -1000 to 1000.
Zero speed coasts; `pwm_motor_stop()` also supports the H-bridge's brake state.
Direction changes coast for one PWM period before enabling the new direction.
PWM channels sharing a slice must use the same frequency; reserve slices from
other PWM users, including the servo driver. Serialize driver calls from task
context; direction reversal may block for up to one PWM period.

## Optional generic storage API

`__STORAGE__` enables a backend-neutral byte-storage interface with bounds
checks, configurable write alignment, and optional aligned erase operations.
The application supplies read/write/erase callbacks and a capacity. The API
does not choose or reserve a flash region: a backend must enforce the medium's
program/erase rules and protect firmware, bootloader, and filesystem data.

## Optional littlefs filesystem

`__LFS__` adds a littlefs block-device adapter over `storage_t`, with explicit
geometry and caller-provided read, program, and lookahead buffers. Keep those
buffers alive for the lifetime of the mounted volume. It requires read/write
and erase support from the storage backend; all sizes must satisfy littlefs
alignment constraints. The upstream library is not vendored: set
`LITTLEFS_PATH` to the directory containing `lfs.c`, `lfs_util.c`, and `lfs.h`,
or pass `-DLITTLEFS_PATH=/path/to/littlefs/lfs` to CMake. Serialize filesystem
operations from the application. `lfs_storage_format()` erases and recreates
the filesystem and must only be called when intentionally discarding its data.

## Optional W25Q256 SPI NOR

`__W25Q256__` enables a 32 MiB SPI flash backend for `storage_t`, using
4-byte addressing, 256-byte page programs, and 4 KiB sector erases. The driver
checks the JEDEC ID and bounds, splits writes at page boundaries, and waits
for busy operations with a configurable timeout. Initialize the SPI bus and
chip-select pins in `w25q256_config_t`, then obtain the generic backend with
`w25q256_get_storage_config()`. Serialize access to the flash and shared SPI
bus. A supplied `wait_ms` callback should yield the FreeRTOS task; without one,
the driver busy-waits. NOR writes require erased bits before programming;
erase the relevant sectors before rewriting data. Keep the flash's active-low
`/WP` and `/HOLD` pins at their inactive levels unless the board controls them.

## Optional 2xC256 I2C EEPROM storage

`__2xC256__` enables a 64 KiB backend for two 24C256-compatible EEPROMs at
consecutive 7-bit I2C addresses, starting from a configurable address in
`0x50`-`0x56`. Initialize the shared bus with `pico_i2c_bus_init()`, then
configure the pair with `c256_pair_init()` and obtain its `storage_t` backend
configuration with `c256_pair_get_storage_config()`. Writes are split at
64-byte page boundaries and ACK-polled after each page. The backend does not
support erase; serialize EEPROM and shared-bus access. Supply a `wait_ms`
callback to yield during ACK polling; otherwise the driver busy-waits. Both
devices must be present at adjacent addresses and have their address pins set
accordingly.

## Optional MB85RC256V I2C FRAM storage

`__MB85RC256V__` enables a 32 KiB backend for one MB85RC256V at a configurable
7-bit address from `0x50` to `0x57`. Initialize the shared bus with
`pico_i2c_bus_init()`, then use `mb85rc256v_init()` and
`mb85rc256v_get_storage_config()` to connect it to `storage_t`. Reads use a
repeated-start random read; writes can be issued without EEPROM page delays.
The backend has no erase operation. Serialize access to the FRAM and shared
I2C bus, and hold the active-high WP pin low when writes are required.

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

## Optional MAX485/MAX3485 RS-485 direction control

`__MAX485__` enables a synchronous half-duplex direction helper for an
application-configured UART. Initialize the UART and its TX/RX pins first,
then initialize the transceiver with its DE and `/RE` GPIOs and optional
enable/disable settling delays. DE and `/RE` may use separate GPIOs, or share
one GPIO when their configured polarities agree. `max485_write()` waits for the
UART shift register to empty before returning the bus to receive mode;
serialize calls and use it only from task context. The driver does not configure
UART framing or pins. Ensure RS-485 termination/biasing suits the bus and
account for MAX485's 5 V receiver output before connecting it to RP2040 GPIO;
MAX3485 is the 3.3 V variant.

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

## Optional LD2410 radar

`__LD2410__` enables a UART RX-interrupt driver and FreeRTOS reporting task.
The default is UART1 GPIO 4/5 at 256000 baud, 8N1, leaving the default frame
receiver on UART0 available. Initialize the driver and start its task from the
application; the callback receives target state, moving/stationary distances
in cm, energy values, detection distance, and a millisecond timestamp. The
parser accepts the normal `F4 F3 F2 F1 ... F8 F7 F6 F5` target-report frames
(data type `0x02`) and ignores other report types.

The UART RX ISR feeds a stream buffer; dropped UART bytes and malformed frames
are reported by `ld2410_get_stats()`. The sensor must already be configured to
emit normal reports. Stop the task and wait for its handle to clear before
reusing its UART. Configure a different UART/pin pair if another enabled
module uses UART1.

## Optional CAN2040 PIO CAN bus

`__CAN2040__` enables a FreeRTOS task wrapper around the upstream can2040
software CAN 2.0 implementation. It uses PIO0 by default, RX/TX GPIO 4/5, and
500 kbit/s; connect those pins to a CAN transceiver, not directly to the bus.
The PIO IRQ callback copies RX, TX, and error events into a fixed-size
single-producer/single-consumer ring; the application callback runs in task
context. Initialize with `can2040_device_init()` using the `APP_CAN2040_*`
settings, then start with `can2040_device_start_task()`. Use
`can2040_device_send()` from task context and check its return value;
event-ring overflows are reported by `can2040_device_get_statistics()`. Stop
the task and wait for its handle to clear before deinitializing. Only one
instance per PIO block is allowed, and this driver owns that block's IRQ 0.
Keep its PIO state machine and IRQ resources exclusive, and ensure the CAN IRQ
has sufficiently low latency.

The upstream library is not vendored. Set `CAN2040_PATH` to an external
can2040 checkout (or pass `-DCAN2040_PATH=/path/to/can2040` to CMake); the
library source is compiled with `-O2`. Upstream can2040 is GPLv3-licensed, so
review the license obligations for firmware that links it.

## Optional MCP2515 SPI CAN controller

`__MCP2515__` enables an SPI-mode-0 driver for standard and extended CAN 2.0
frames, including remote frames. Configure SPI pins, chip select, SPI clock,
and CNF1/CNF2/CNF3 bit-timing values in `mcp2515_config_t`; calculate the CNF
values for the MCP2515 oscillator and desired CAN bitrate. The driver supports
normal, loopback, listen-only, sleep, and configuration modes.
`mcp2515_send()` queues a frame in an available transmit buffer, while
`mcp2515_receive()` polls the receive buffers and distinguishes no-frame from
transfer errors. Both RX buffers accept any valid identifier; programmable
acceptance filters are not exposed. The MCP2515 interrupt output is not
enabled; poll from task context and serialize all calls. The driver owns its
SPI peripheral.

## Optional CMT2300A radio transport

`__CMT2300A__` enables register and FIFO access over the CMT2300A's
half-duplex, 3-wire SDIO interface. The register and FIFO chip-select pins are
configured separately. The transport uses software-clocked SPI mode 0, with
`spi_clock_hz` limited to 500 kHz. The application supplies all RF, packet,
and interrupt register settings; this module does not select a frequency,
modulation, or packet profile. FIFO reads and writes select RX/read and
TX/write mode respectively, while FIFO clearing is explicit. The application
must manage FIFO occupancy, packet framing, chip modes, and interrupts; this
module does not provide packet-level TX/RX operations. Serialize calls from
task context.

## Optional RFM95 LoRa radio transport

`__RFM95__` enables an SPI-mode-0 driver for SX1276-compatible RFM95 radios.
It resets and checks the chip, supports raw register and FIFO transfers, and
provides LoRa sleep/standby/TX/RX mode selection. `rfm95_set_frequency()` sets
the synthesizer frequency and selects the chip's low-frequency path below
525 MHz; the hardware module and antenna must support the requested band
(including 433 or 868 MHz). The application supplies modem, packet, IRQ, and
power settings through the register interface. FIFO pointers and packet
processing are not managed by the driver. Serialize calls from task context.

## Optional RFM69 radio transport

`__RFM69__` enables an SPI-mode-0 driver for RFM69 radios. It resets and
verifies the device, provides raw register and FIFO transfers, and supports
sleep, standby, synthesizer, TX, and RX mode selection. `rfm69_set_frequency()`
programs the frequency synthesizer; the selected module and antenna must
support the requested frequency (including 433 or 868 MHz). Reset polarity,
modem, packet, and interrupt settings are configured by the application.
FIFO framing and packet processing are not managed by the driver. Serialize
calls from task context.

## Optional nRF24L01+ radio transport

`__nRF24L01__` enables an SPI-mode-0 transport for nRF24L01+ compatible
radios. It provides register access, status reads, fixed-width payload FIFO
transfers (1–32 bytes), FIFO flush commands, CE control, and optional polling
of the active-low IRQ pin. The application must configure the channel,
addresses, data rate, CRC, and TX/RX mode through the register interface;
payload transfers do not start a transmission or clear IRQ flags automatically.
Serialize calls from task context.

## Optional CC1101 radio transport

`__CC1100__` enables an SPI-mode-0 CC1101 register and FIFO driver with
chip-ready timeout handling, reset/strobe commands, and frequency programming.
Set the crystal frequency in `cc1101_config_t`; `cc1101_set_frequency()`
accepts the chip's 300–348, 387–464, and 779–928 MHz bands, including 433 and
868 MHz modules. Application code supplies modulation, packet, GDO, and IRQ
configuration. FIFO framing and packet handling are not included. Serialize
calls from task context.

## Optional E07-900M10S SX1262 radio transport

`__E07900M10S__` enables an SPI-mode-0 transport for the EBYTE E07-900M10S
module with an SX1262. Configure SPI, CS, RESET, BUSY pins, SPI clock, and a
BUSY timeout in `e07900m10s_config_t`. It provides reset, command, register,
buffer, packet-type, standby, TX/RX, frequency, status, and IRQ-status access.
TX/RX timeout arguments are 24-bit RTC ticks (15.625 microseconds per tick).
`0xFFFFFF` selects continuous reception for RX.
The frequency helper accepts the SX1262 range of 150–960 MHz; verify the exact
module's RF band and local regulations before transmitting. Modulation,
packet parameters, TX power, RF-switch control, and DIO1 interrupt handling
remain application responsibilities. Serialize calls from task context.

## Optional CC2531 ZNP UART transport

`__CC2531__` enables a UART transport for a CC2531 running compatible TI ZNP
firmware. It frames outgoing MT commands and validates incoming MT frames
(`FE LEN CMD0 CMD1 DATA FCS`, XOR FCS), then reports complete frames through a
FreeRTOS callback. Data is limited to 250 bytes per frame. The callback's frame
pointer is valid only for the duration of the callback. The optional
`__ZIGBEE__` layer below adds coordinator network setup and AF endpoint data
handling on top of this transport.

The default UART is UART1 on GPIO 4 (RP2040 TX to dongle RX) and GPIO 5
(RP2040 RX from dongle TX), 115200 baud, 8N1. Connect ground and use 3.3 V
UART levels. USB-only CC2531 firmware is not supported by this UART module.
The driver owns UART1 by default and cannot be enabled together with
`__LD2410__` or `__BRIDGE_UART__` because they use the same UART resources.
After requesting task stop, wait for the task to exit before calling
`cc2531_znp_deinit()`. Call the transmit API from task context; concurrent
transmitters are serialized internally.

## Optional Zigbee coordinator

`__ZIGBEE__` uses the CC2531 ZNP transport to configure a coordinator's logical
type, PAN ID and channel mask, register one application endpoint, and request
network startup. Configure a nonzero endpoint, profile/device IDs and cluster
lists with `zigbee_coordinator_init()`. `zigbee_coordinator_start()` starts the
ZNP receive task and performs setup asynchronously; state and message callbacks
run in that task and must not block. Use `zigbee_coordinator_send()` for
unicast AF messages and `zigbee_coordinator_permit_join()` to explicitly open
or close joining (duration `0` closes; `0xFF` leaves it open indefinitely).
AF payloads are limited to 240 bytes. A send-confirm callback reports the
firmware's AF confirmation status and transaction ID.

The ZNP firmware must support the legacy ZNP `ZB_WRITE_CONFIGURATION`, AF and
ZDO commands. The coordinator uses the supplied PAN ID and channel mask; mask
bits 11–26 select IEEE 802.15.4 channels. Commissioning/security policy beyond
permit-join control is firmware/application-specific. Build selection of
`__ZIGBEE__` automatically includes `__CC2531__` in `menuconfig.sh`; direct
configuration also requires both macros. `zigbee_coordinator_stop()` requests
the receive task to stop; wait until the underlying ZNP `task_handle` is null
before deinitializing the transport.

## Optional W5500 SPI Ethernet controller

`__W5x00__` enables the W5500 SPI transport. Initialization resets the chip
and verifies its version register; `w5500_set_network()` configures gateway,
subnet mask, MAC address, and IPv4 address. The `w5500_read()` and
`w5500_write()` functions access common, socket-register, TX-buffer, and
RX-buffer blocks using W5500 block-select values; the socket block helpers are
defined in `w5500.h`. No DHCP client, socket API, or IP stack is included, so
the application or a separate networking layer must manage sockets and buffers.
The driver owns its SPI peripheral; serialize calls from task context.

## Optional ENC28J60 SPI Ethernet driver

`__UIP_ENC28J60__` enables the ENC28J60 SPI controller driver. It initializes
the RX/TX memory rings, configures a unicast MAC address and full-duplex PHY,
and provides bounded frame send/receive calls. Frames passed to the driver do
not include the Ethernet FCS; the controller appends or strips it. This step
provides the hardware driver only: uIP headers, sources, timers, and packet
processing are not bundled or linked. uIP glue can be added separately.

## Optional lwIP ENC28J60 netif

`__LWIP_ENC28J60__` adds a lwIP Ethernet netif around the ENC28J60 driver.
The application supplies the lwIP/FreeRTOS port and an existing CMake target
via `-DLWIP_TARGET=<target>`. Call `lwip_enc28j60_add()` with the static IPv4
configuration and `tcpip_input` (or the application's lwIP input callback),
then call `netif_set_up()` and `netif_set_link_up()` as appropriate. Poll
`lwip_enc28j60_poll()` from a task to receive frames; it copies each frame into
a lwIP pbuf and passes it to the netif input callback. The driver serializes
SPI access with a FreeRTOS mutex. Remove the netif through
`lwip_enc28j60_remove()` from lwIP's core context after stopping the polling
task. DHCP, link-state detection, and lwIP initialization/timers remain the
application's responsibility.

## Optional FreeRTOS+TCP ENC28J60 network interface

`__FRTCP_ENC28J60__` provides the FreeRTOS+TCP network-interface callbacks and
ENC28J60 receive polling. The application must provide an existing CMake target
via `-DFREERTOS_TCP_TARGET=<target>` that supplies the FreeRTOS+TCP headers and
link requirements, configure the driver with
`freertos_tcp_enc28j60_configure()` before starting the IP task, and use the
same MAC address in the FreeRTOS+TCP network configuration. Poll
`freertos_tcp_enc28j60_poll()` from one application task to deliver received
frames to the IP task. Stop polling and shut down the IP task before calling
`freertos_tcp_enc28j60_deinit()`. This adapter supports one interface and does
not configure IP settings, perform DHCP, or manage link-state notifications.

## Optional CAN transceiver control

`__ISO1050__` and `__sn65hvd230__` enable the GPIO helper in
`include/frmewrk/can_transceiver.h`. The ISO1050 has no mode input, so it only
supports the normal mode; the SN65HVD230 helper drives its RS pin low for
normal operation and high for standby. Initialize the transceiver helper
separately from `can2040_device_init()`; it does not change CAN timing or
configure the PIO driver's RX/TX pins. The SN65HVD230 RS pin can also be used
with an external resistor for slope control, which is not compatible with
driving that pin as a GPIO. Follow the specific transceiver's supply,
termination, and isolation requirements.

## Optional I2C slave

`__I2C_SLAVE__` enables an interrupt-driven RP2040 I2C slave with caller-owned
RX and TX ring buffers. Initialize it with the I2C peripheral, 7-bit address,
valid SDA/SCL pins, bitrate, and buffers. The ISR drains received bytes,
provides queued transmit bytes (or the configured filler byte on underrun),
and counts STOP events. Read received data and enqueue transmit data from task
context; the write API may accept fewer bytes than requested when the TX ring
is full. Check the overflow/underrun/STOP counters regularly. The driver owns
its selected I2C peripheral; do not share that instance with an I2C master.
External bus pull-ups are required.

## Optional SPI slave

`__SPI_SLAVE__` enables an interrupt-driven 8-bit SPI slave with caller-owned
RX and TX ring buffers. Initialize it with a valid SPI peripheral and RX/SCK/
TX/CS pin set, mode (polarity and phase), and buffers. Received bytes enter
the RX ring; prepare outgoing bytes with `spi_slave_device_write()` before
the master asserts CS and clocks them. Queue expected response bytes in
advance; behaviour when the TX FIFO is empty is hardware-defined. Read received
data and queue TX data from task context; the write API
may accept fewer bytes than requested when the ring is full. RX FIFO overruns
and ring overflows are reported by the statistics API. The driver owns its SPI
peripheral; do not share it with another SPI client.

## Optional Pico W CYW43439 WLAN

`__WLAN_CYW43439__` enables a station-mode wrapper for the Pico W CYW43439.
It requires a Pico W-compatible board and the Pico SDK's
`pico_cyw43_arch_lwip_threadsafe_background` target. Call
`wlan_cyw43439_init()`, then `wlan_cyw43439_connect()` from task context; the
connect call blocks until connection or timeout. Pass authentication constants
from `cyw43.h`; SSIDs are limited to 32 bytes and passwords to 63 bytes.
Credentials remain caller-owned and are not persisted by the module.
`wlan_cyw43439_is_connected()` checks link status and
`wlan_cyw43439_set_led()` controls the onboard WLAN LED. Deinitialization
disconnects and releases the CYW43 driver.

## Optional generic Wi-Fi station API

`__WIFI__` exposes a generic `wifi_*` station API backed by the Pico W
CYW43439 driver. It requires a Pico W-compatible board and the Pico-SDK target
required by `__WLAN_CYW43439__`. Call `wifi_init()` and then
`wifi_connect()` with the SSID, password, `wifi_authentication_t` value, and
timeout. Authentication modes are OPEN, WPA-TKIP-PSK, WPA2-AES-PSK, and
WPA2-mixed-PSK. `wifi_is_connected()` reports link state and `wifi_deinit()`
releases the driver. Credentials remain caller-owned and are not persisted.
CYW43439 is the currently implemented backend.
This generic facade and the vendor-specific WLAN API share one driver instance;
initialize it through only one API.

## Optional Pico W Bluetooth LE peripheral

`__BLUETOOTH__` starts a BTstack BLE peripheral on the Pico W/CYW43439.
`__BT__` is a compatibility alias for the same Bluetooth implementation.
It exposes the Nordic UART Service (NUS) and uses the fixed GAP device name
`frmewrk1`. `bluetooth_init()` starts the BTstack worker task; the RX callback
receives client writes, and the state callback reports startup, advertising,
connection, or failure. Callbacks run in the Bluetooth task and should not
block. `bluetooth_send()` queues up to 20 bytes per notification after a client
enables the TX characteristic; a successful return means queued, not
acknowledged by the peer. The queue holds eight packets.

This feature requires a Pico W-compatible board with the Pico SDK BTstack BLE
and CYW43 targets. It cannot be enabled with `__WIFI__` or
`__WLAN_CYW43439__` in the same build because those features share the CYW43439
radio/driver. This initial implementation is BLE peripheral only, not a
Bluetooth Classic or BLE central stack.

## Optional Matter transport facades

`__MATTER_THREAD__` enables the platform-neutral Matter-over-Thread lifecycle
facade. A target SDK supplies start, stop, and commissioning callbacks.
`__MATTER_WIFI__` provides the equivalent callback-based Matter-over-Wi-Fi
lifecycle facade. These modules are transport adapters only; they do not bundle
a complete Matter SDK, certifiable commissioning stack, or device data model.
The application must connect the callbacks to a vendor Matter implementation
and serialize lifecycle calls.

## Optional hardware abstraction layer

`__HAL__` enables a platform-neutral callback facade for I2C, SPI, IMU, WLAN,
Wi-Fi, and three-channel SoftUART operations. Assign only the needed callback
function pointers and contexts on `hal_t`, then call `hal_i2c_*()`,
`hal_spi_transfer()`, `hal_imu_read()`, `hal_wlan_connect()`,
`hal_wifi_connect()`, and `hal_softuart_*()`. Unsupported or unconfigured
operations return `HAL_UNSUPPORTED`. The HAL contains no vendor calls and does
not initialize physical buses by itself; platform drivers register callbacks
through the application.

## Optional RTL8723 UART AT transport

`__WLAN_RTL8723__` enables a generic UART AT line transport for RTL8723-based
modules running AT-compatible firmware. It configures a caller-selected UART
for 8N1, sends commands with CRLF termination, and polls complete response
lines without blocking. The exact RTL8723 variant and AT dialect were not
specified, so this module does not issue vendor-specific Wi-Fi commands or
manage connection state. Responses longer than the 128-byte internal line
buffer are discarded and reported by `wlan_rtl8723_poll_line()`. Use a UART
dedicated to the module and serialize API calls from task context.

## Optional ESP8266 AT-mode transport

`__WLAN_ESP8266_ATMODE__` exposes the same UART AT transport through an
ESP8266-specific API. Commands are sent with CRLF termination; complete
responses (including unsolicited lines) are polled without blocking. This
transport does not assume a particular ESP-AT firmware version or implement
connection commands. Use the module's documented AT dialect from the
application, and serialize access to its dedicated UART from task context.

## Optional u-blox NINA-W102 UART AT transport

`__WLAN_NinaW102__` exposes the shared UART AT line transport through a
NINA-W102-specific API. It sends CRLF-terminated commands and polls complete
response lines without blocking. The transport does not assume a particular
NINA-W102 firmware or AT dialect and does not implement connection management;
use commands documented for the installed firmware. Serialize access to its
dedicated UART from task context.

## Optional HC-05/HC-06/HC-08 Bluetooth serial transport

`__HC0x__` enables a raw UART byte transport for HC-05/HC-06 Bluetooth SPP
modules and HC-08 BLE UART modules. `hc0x_write()` sends arbitrary bytes;
`hc0x_read()` drains currently available bytes without blocking. The caller
selects UART, pins, and baud rate, since defaults and AT-command behavior vary
by module and firmware. This does not implement Bluetooth pairing, a BLE stack,
or vendor-specific AT commands. The module UART is owned by this driver while
initialized; serialize writes from task context.

## Configuration

`bash scripts/menuconfig.sh` provides a `dialog` checklist for the RP2040
target and optional MAC, RTC, BMP280/BME280, BMP085/BMP180, BH1750, TSL2591,
VEML7700, GUVA-S12SD, TEMT6000, TCRT1000, DHT GPIO/PIO,
DS18B20, PIO One-Wire, sensor metrics, min/max alarms, ADC sensors, payload-size
and UART-baud settings, GPIO buttons, multi-click buttons, PIR inputs, HC-SR04,
MAX31865/MAX31855/MAX6675, WS2812 strips/PIO, a 12-LED ring, an 8x8 matrix,
single-coil and latching relays, LD2410, ADXL345 accelerometer, MPU6050 IMU,
BNO055 fusion IMU, HX711 load-cell ADC, A4988, DRV8825 stepper drivers, servo
PWM, PWM DC motor, generic storage, littlefs, W25Q256, MAX485/MAX3485,
ISO1050/SN65HVD230, I2C/SPI slave, generic Wi-Fi, CYW43439 WLAN,
Pico W Bluetooth LE, RTL8723 UART,
ESP8266 AT, NINA-W102 UART, HC-05/HC-06/HC-08 Bluetooth UART, CAN2040, MCP2515,
E07-900M10S/SX1262, W5500 Ethernet, ENC28J60/uIP and
ENC28J60/lwIP.
The UART bridge options use the standard UART0/UART1 pin pairs, with the
UART/I2C and UART/SPI master bridges as alternatives.
It writes `include/frmewrk/config.h`. Use `bash scripts/menuconfig.sh --defaults`
to generate the initial RP2040 defaults without `dialog`; `--help` shows its
command-line options.