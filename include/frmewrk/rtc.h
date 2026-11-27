#ifndef FRMEWRK_RTC_H
#define FRMEWRK_RTC_H

#include "frmewrk/config.h"

#if defined(__ds1307__) || defined(__ds3231__)

#include "frmewrk/i2c_registers.h"

#define RTC_I2C_ADDRESS 0x68u

typedef enum {
    RTC_MODEL_DS1307,
    RTC_MODEL_DS3231
} rtc_model_t;

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t weekday;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} rtc_datetime_t;

typedef enum {
    RTC_IRQ_SQUARE_WAVE,
    RTC_IRQ_ALARM1
} rtc_irq_event_t;

typedef enum {
    RTC_IRQ_PROCESS_ERROR = -1,
    RTC_IRQ_NOT_PENDING = 0,
    RTC_IRQ_HANDLED = 1
} rtc_irq_process_result_t;

typedef i2c_register_read_fn rtc_i2c_read_fn;
typedef i2c_register_write_fn rtc_i2c_write_fn;
typedef void (*rtc_irq_notify_isr_fn)(void *context);
typedef void (*rtc_irq_event_fn)(void *context, rtc_irq_event_t event);

typedef struct {
    rtc_model_t model;
    rtc_i2c_read_fn read;
    rtc_i2c_write_fn write;
    rtc_irq_notify_isr_fn notify_from_isr;
    rtc_irq_event_fn on_irq;
    void *bus_context;
    void *irq_context;
} rtc_t;

bool rtc_init(rtc_t *rtc, rtc_model_t model,
              rtc_i2c_read_fn read, rtc_i2c_write_fn write,
              void *bus_context, rtc_irq_notify_isr_fn notify_from_isr,
              rtc_irq_event_fn on_irq, void *irq_context);
bool rtc_get_datetime(rtc_t *rtc, rtc_datetime_t *datetime);
bool rtc_set_datetime(rtc_t *rtc, const rtc_datetime_t *datetime);

/* Call from the GPIO ISR; notify_from_isr must be ISR-safe. */
void rtc_irq_isr(rtc_t *rtc);

/* Call from the notified task; distinguishes no event from an I2C failure. */
rtc_irq_process_result_t rtc_process_irq(rtc_t *rtc);

#ifdef __ds1307__
bool rtc_ds1307_enable_1hz_irq(rtc_t *rtc);
#endif

#ifdef __ds3231__
bool rtc_ds3231_enable_alarm1_1hz(rtc_t *rtc);
#endif

#endif

#endif
