#include "frmewrk/rtc.h"

#if defined(__ds1307__) || defined(__ds3231__)

#include <stddef.h>

#define RTC_REG_SECONDS 0x00u
#define RTC_REG_CONTROL 0x07u
#define RTC_DS3231_REG_ALARM1 0x07u
#define RTC_DS3231_REG_STATUS 0x0fu

static bool model_supported(rtc_model_t model)
{
    switch (model) {
#ifdef __ds1307__
    case RTC_MODEL_DS1307:
        return true;
#endif
#ifdef __ds3231__
    case RTC_MODEL_DS3231:
        return true;
#endif
    default:
        return false;
    }
}

bool rtc_init(rtc_t *rtc, rtc_model_t model,
              rtc_i2c_read_fn read, rtc_i2c_write_fn write,
              void *bus_context, rtc_irq_notify_isr_fn notify_from_isr,
              rtc_irq_event_fn on_irq, void *irq_context)
{
    if (rtc == NULL || !model_supported(model) || read == NULL || write == NULL) {
        return false;
    }

    *rtc = (rtc_t) {
        .model = model,
        .read = read,
        .write = write,
        .notify_from_isr = notify_from_isr,
        .on_irq = on_irq,
        .bus_context = bus_context,
        .irq_context = irq_context
    };
    return true;
}

static bool bcd_decode(uint8_t value, uint8_t mask, uint8_t *decoded)
{
    const uint8_t bcd = value & mask;
    const uint8_t low = bcd & 0x0fu;
    const uint8_t high = (bcd >> 4) & 0x0fu;
    if (low > 9u || high > 9u) {
        return false;
    }
    *decoded = (uint8_t)(high * 10u + low);
    return true;
}

static uint8_t bcd_encode(uint8_t value)
{
    return (uint8_t)(((value / 10u) << 4) | (value % 10u));
}

static bool is_leap_year(uint16_t year)
{
    return (year % 4u) == 0u;
}

static uint8_t days_in_month(uint16_t year, uint8_t month)
{
    static const uint8_t days[] = {
        31u, 28u, 31u, 30u, 31u, 30u,
        31u, 31u, 30u, 31u, 30u, 31u
    };

    if (month == 2u && is_leap_year(year)) {
        return 29u;
    }
    return days[month - 1u];
}

static bool datetime_valid(const rtc_datetime_t *datetime)
{
    if (datetime == NULL || datetime->year < 2000u || datetime->year > 2099u ||
        datetime->month < 1u || datetime->month > 12u ||
        datetime->weekday < 1u || datetime->weekday > 7u ||
        datetime->hour > 23u || datetime->minute > 59u ||
        datetime->second > 59u) {
        return false;
    }
    return datetime->day >= 1u &&
        datetime->day <= days_in_month(datetime->year, datetime->month);
}

bool rtc_get_datetime(rtc_t *rtc, rtc_datetime_t *datetime)
{
    uint8_t registers[7];
    uint8_t year;
    rtc_datetime_t result;

    if (rtc == NULL || datetime == NULL ||
        !rtc->read(rtc->bus_context, RTC_I2C_ADDRESS, RTC_REG_SECONDS,
                   registers, (uint8_t)sizeof(registers))) {
        return false;
    }

    if (rtc->model == RTC_MODEL_DS1307 && (registers[0] & 0x80u) != 0u) {
        return false;
    }
    if (rtc->model == RTC_MODEL_DS3231 && (registers[5] & 0x80u) != 0u) {
        return false;
    }
    if (rtc->model == RTC_MODEL_DS3231) {
#ifdef __ds3231__
        uint8_t status;
        if (!rtc->read(rtc->bus_context, RTC_I2C_ADDRESS, RTC_DS3231_REG_STATUS,
                       &status, 1u) || (status & 0x80u) != 0u) {
            return false;
        }
        if ((registers[0] & 0x80u) != 0u ||
            (registers[5] & 0x60u) != 0u) {
            return false;
        }
#else
        return false;
#endif
    }
    if ((registers[1] & 0x80u) != 0u ||
        (registers[2] & 0x80u) != 0u ||
        (registers[3] & 0xf8u) != 0u ||
        (registers[4] & 0xc0u) != 0u ||
        (rtc->model == RTC_MODEL_DS1307 && (registers[5] & 0xe0u) != 0u)) {
        return false;
    }
    if (!bcd_decode(registers[0], 0x7fu, &result.second) ||
        !bcd_decode(registers[1], 0x7fu, &result.minute) ||
        !bcd_decode(registers[4], 0x3fu, &result.day) ||
        !bcd_decode(registers[5], 0x1fu, &result.month) ||
        !bcd_decode(registers[6], 0xffu, &year)) {
        return false;
    }

    if ((registers[2] & 0x40u) != 0u) {
        uint8_t hour12;
        if (!bcd_decode(registers[2], 0x1fu, &hour12) ||
            hour12 < 1u || hour12 > 12u) {
            return false;
        }
        result.hour = (uint8_t)((hour12 % 12u) +
            ((registers[2] & 0x20u) != 0u ? 12u : 0u));
    } else if (!bcd_decode(registers[2], 0x3fu, &result.hour)) {
        return false;
    }

    if (!bcd_decode(registers[3], 0x07u, &result.weekday)) {
        return false;
    }
    result.year = (uint16_t)(2000u + year);
    if (!datetime_valid(&result)) {
        return false;
    }

    *datetime = result;
    return true;
}

bool rtc_set_datetime(rtc_t *rtc, const rtc_datetime_t *datetime)
{
    uint8_t registers[7];

    if (rtc == NULL || !datetime_valid(datetime)) {
        return false;
    }

    registers[0] = bcd_encode(datetime->second);
    registers[1] = bcd_encode(datetime->minute);
    registers[2] = bcd_encode(datetime->hour);
    registers[3] = datetime->weekday;
    registers[4] = bcd_encode(datetime->day);
    registers[5] = bcd_encode(datetime->month);
    registers[6] = bcd_encode((uint8_t)(datetime->year - 2000u));
    if (!rtc->write(rtc->bus_context, RTC_I2C_ADDRESS, RTC_REG_SECONDS,
                    registers, (uint8_t)sizeof(registers))) {
        return false;
    }

    if (rtc->model == RTC_MODEL_DS3231) {
#ifdef __ds3231__
        uint8_t status;
        if (!rtc->read(rtc->bus_context, RTC_I2C_ADDRESS, RTC_DS3231_REG_STATUS,
                       &status, 1u)) {
            return false;
        }
        status &= (uint8_t)~0x80u;
        return rtc->write(rtc->bus_context, RTC_I2C_ADDRESS,
                          RTC_DS3231_REG_STATUS, &status, 1u);
#else
        return false;
#endif
    }

    return true;
}

void rtc_irq_isr(rtc_t *rtc)
{
    if (rtc != NULL && rtc->notify_from_isr != NULL) {
        rtc->notify_from_isr(rtc->irq_context);
    }
}

rtc_irq_process_result_t rtc_process_irq(rtc_t *rtc)
{
    rtc_irq_event_t event;

    if (rtc == NULL || rtc->on_irq == NULL) {
        return RTC_IRQ_PROCESS_ERROR;
    }

    if (rtc->model == RTC_MODEL_DS1307) {
#ifdef __ds1307__
        event = RTC_IRQ_SQUARE_WAVE;
#else
        return RTC_IRQ_PROCESS_ERROR;
#endif
    } else {
#ifdef __ds3231__
        uint8_t status;
        if (!rtc->read(rtc->bus_context, RTC_I2C_ADDRESS, RTC_DS3231_REG_STATUS,
                       &status, 1u)) {
            return RTC_IRQ_PROCESS_ERROR;
        }
        if ((status & 0x01u) == 0u) {
            return RTC_IRQ_NOT_PENDING;
        }
        status &= (uint8_t)~0x01u;
        if (!rtc->write(rtc->bus_context, RTC_I2C_ADDRESS,
                        RTC_DS3231_REG_STATUS, &status, 1u)) {
            return RTC_IRQ_PROCESS_ERROR;
        }
        event = RTC_IRQ_ALARM1;
#else
        return RTC_IRQ_PROCESS_ERROR;
#endif
    }

    rtc->on_irq(rtc->irq_context, event);
    return RTC_IRQ_HANDLED;
}

#ifdef __ds1307__
bool rtc_ds1307_enable_1hz_irq(rtc_t *rtc)
{
    const uint8_t control = 0x10u;
    return rtc != NULL && rtc->model == RTC_MODEL_DS1307 &&
        rtc->notify_from_isr != NULL && rtc->on_irq != NULL &&
        rtc->write(rtc->bus_context, RTC_I2C_ADDRESS, RTC_REG_CONTROL,
                   &control, 1u);
}
#endif

#ifdef __ds3231__
bool rtc_ds3231_enable_alarm1_1hz(rtc_t *rtc)
{
    uint8_t control;
    uint8_t status;
    const uint8_t alarm1[4] = {0x80u, 0x80u, 0x80u, 0x80u};

    if (rtc == NULL || rtc->model != RTC_MODEL_DS3231 ||
        rtc->notify_from_isr == NULL || rtc->on_irq == NULL ||
        !rtc->write(rtc->bus_context, RTC_I2C_ADDRESS, RTC_DS3231_REG_ALARM1,
                    alarm1, (uint8_t)sizeof(alarm1)) ||
        !rtc->read(rtc->bus_context, RTC_I2C_ADDRESS, RTC_DS3231_REG_STATUS,
                   &status, 1u)) {
        return false;
    }

    status &= (uint8_t)~0x01u;
    if (!rtc->write(rtc->bus_context, RTC_I2C_ADDRESS, RTC_DS3231_REG_STATUS,
                    &status, 1u) ||
        !rtc->read(rtc->bus_context, RTC_I2C_ADDRESS, RTC_REG_CONTROL,
                   &control, 1u)) {
        return false;
    }

    control |= 0x05u;
    return rtc->write(rtc->bus_context, RTC_I2C_ADDRESS, RTC_REG_CONTROL,
                      &control, 1u);
}
#endif

#endif
