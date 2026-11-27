#include "frmewrk/rtc.h"

#include <assert.h>
#include <string.h>

#if defined(__ds1307__) || defined(__ds3231__)

typedef struct {
    uint8_t registers[256];
    unsigned int isr_notifications;
    unsigned int irq_events;
    rtc_irq_event_t last_event;
} rtc_test_context_t;

static bool fake_read(void *context, uint8_t address, uint8_t reg,
                      uint8_t *data, uint8_t length)
{
    rtc_test_context_t *test = context;
    assert(address == RTC_I2C_ADDRESS);
    memcpy(data, &test->registers[reg], length);
    return true;
}

static bool fake_write(void *context, uint8_t address, uint8_t reg,
                       const uint8_t *data, uint8_t length)
{
    rtc_test_context_t *test = context;
    assert(address == RTC_I2C_ADDRESS);
    memcpy(&test->registers[reg], data, length);
    return true;
}

static void fake_notify_isr(void *context)
{
    ++((rtc_test_context_t *)context)->isr_notifications;
}

static void fake_on_irq(void *context, rtc_irq_event_t event)
{
    rtc_test_context_t *test = context;
    ++test->irq_events;
    test->last_event = event;
}

static void test_datetime_round_trip(rtc_model_t model)
{
    rtc_test_context_t test = {0};
    rtc_t rtc;
    const rtc_datetime_t expected = {
        .year = 2024u, .month = 2u, .day = 29u, .weekday = 4u,
        .hour = 23u, .minute = 58u, .second = 57u
    };
    rtc_datetime_t actual;

    assert(rtc_init(&rtc, model, fake_read, fake_write, &test,
                    fake_notify_isr, fake_on_irq, &test));
    if (model == RTC_MODEL_DS3231) {
        test.registers[0x0fu] = 0x80u;
        assert(!rtc_get_datetime(&rtc, &actual));
    }
    assert(rtc_set_datetime(&rtc, &expected));
    assert((test.registers[0x0fu] & 0x80u) == 0u);
    assert(rtc_get_datetime(&rtc, &actual));
    assert(actual.year == expected.year);
    assert(actual.month == expected.month);
    assert(actual.day == expected.day);
    assert(actual.weekday == expected.weekday);
    assert(actual.hour == expected.hour);
    assert(actual.minute == expected.minute);
    assert(actual.second == expected.second);

    rtc_datetime_t invalid = expected;
    invalid.day = 30u;
    assert(!rtc_set_datetime(&rtc, &invalid));
}

#ifdef __ds1307__
static void test_ds1307_clock_halt_and_irq(void)
{
    rtc_test_context_t test = {0};
    rtc_t rtc;
    const rtc_datetime_t datetime = {
        .year = 2025u, .month = 1u, .day = 2u, .weekday = 4u,
        .hour = 3u, .minute = 4u, .second = 5u
    };

    assert(rtc_init(&rtc, RTC_MODEL_DS1307, fake_read, fake_write, &test,
                    fake_notify_isr, fake_on_irq, &test));
    assert(rtc_set_datetime(&rtc, &datetime));
    test.registers[2] = 0x63u;
    rtc_datetime_t twelve_hour;
    assert(rtc_get_datetime(&rtc, &twelve_hour));
    assert(twelve_hour.hour == 15u);
    test.registers[0] |= 0x80u;
    assert(!rtc_get_datetime(&rtc, (rtc_datetime_t[1]){{0}}));
    assert(rtc_ds1307_enable_1hz_irq(&rtc));
    assert(test.registers[0x07u] == 0x10u);
    rtc_irq_isr(&rtc);
    assert(test.isr_notifications == 1u);
    assert(rtc_process_irq(&rtc));
    assert(test.last_event == RTC_IRQ_SQUARE_WAVE);
}
#endif

#ifdef __ds3231__
static void test_ds3231_alarm_irq(void)
{
    rtc_test_context_t test = {0};
    rtc_t rtc;

    assert(rtc_init(&rtc, RTC_MODEL_DS3231, fake_read, fake_write, &test,
                    fake_notify_isr, fake_on_irq, &test));
    test.registers[0x0eu] = 0x08u;
    test.registers[0x0fu] = 0x03u;
    assert(rtc_ds3231_enable_alarm1_1hz(&rtc));
    assert(test.registers[0x0eu] == 0x0du);
    assert(test.registers[0x0fu] == 0x02u);
    assert(test.registers[0x07u] == 0x80u);
    assert(rtc_process_irq(&rtc) == RTC_IRQ_NOT_PENDING);

    test.registers[0x0fu] |= 0x01u;
    rtc_irq_isr(&rtc);
    assert(test.isr_notifications == 1u);
    assert(rtc_process_irq(&rtc) == RTC_IRQ_HANDLED);
    assert(test.registers[0x0fu] == 0x02u);
    assert(test.last_event == RTC_IRQ_ALARM1);
}
#endif

int main(void)
{
#ifdef __ds1307__
    test_datetime_round_trip(RTC_MODEL_DS1307);
    test_ds1307_clock_halt_and_irq();
#endif
#ifdef __ds3231__
    test_datetime_round_trip(RTC_MODEL_DS3231);
    test_ds3231_alarm_irq();
#endif
    return 0;
}

#endif
