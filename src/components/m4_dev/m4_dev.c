/*
 * m4_dev.c - M4 perpetual calendar.
 *
 * The calendar itself stays in pm_time (leap-year and weekday rules are host
 * tested). This component only selects a field, edits it, and writes the
 * resulting epoch back through cal_dev_set_epoch(); it never touches RTC
 * registers directly.
 */
#include "m4_dev.h"

#include "rtc_dev.h"

#include <stddef.h>

static uint8_t s_active;
static uint8_t s_sel;

static char *put_s_cap(char *p, char *end, const char *s)
{
    while ((*s != '\0') && (p < end)) {
        *p++ = *s++;
    }
    return p;
}

void m4_dev_init(void)
{
    s_active = 0u;
    s_sel    = 0u;
}

void m4_dev_enter(void)
{
    s_active = 1u;
    s_sel    = 0u;
}

void m4_dev_exit(void)
{
    s_active = 0u;
}

void m4_dev_tick(uint32_t now_ms)
{
    PM_UNUSED(now_ms);
}

int m4_dev_active(void)
{
    return (s_active != 0u) ? 1 : 0;
}

void m4_dev_select_next(void)
{
    if (s_active != 0u) {
        s_sel = (uint8_t)((s_sel + 1u) % 2u);
    }
}

int m4_dev_now(pm_datetime_t *dt)
{
    uint32_t epoch;

    if (dt == NULL) {
        return 0;
    }
    epoch = cal_dev_epoch();
    if (epoch == 0u) {
        return 0;
    }
    pm_time_from_epoch(epoch, dt);
    return 1;
}

uint8_t m4_dev_selected(void)
{
    return s_sel;
}

static int32_t wrap_field(int32_t value, int32_t base)
{
    value %= base;
    if (value < 0) {
        value += base;
    }
    return value;
}

void m4_dev_adjust(int32_t steps)
{
    pm_datetime_t dt;
    uint32_t      epoch;
    uint32_t      next;
    int32_t       v;

    if ((s_active == 0u) || (steps == 0)) {
        return;
    }
    epoch = cal_dev_epoch();
    if (epoch == 0u) {
        return;
    }
    pm_time_from_epoch(epoch, &dt);

    if (s_sel == 0u) {
        v = wrap_field((int32_t)dt.hour + steps, 24);
        dt.hour = (uint8_t)v;
    } else {
        v = wrap_field((int32_t)dt.minute + steps, 60);
        dt.minute = (uint8_t)v;
    }

    if (pm_time_to_epoch(&dt, &next) == PM_OK) {
        (void)cal_dev_set_epoch(next);
    }
}

void m4_dev_status(char *buf, size_t cap)
{
    char *p;
    char *end;

    if ((buf == NULL) || (cap == 0u)) {
        return;
    }
    p   = buf;
    end = buf + (cap - 1u);

    p = put_s_cap(p, end, "RTC=");
    p = put_s_cap(p, end, (cal_dev_ready() != 0) ? "OK" : "ERR");
    p = put_s_cap(p, end, " SEL=");
    if (cal_dev_ready() != 0) {
        p = put_s_cap(p, end, (s_sel == 0u) ? "H" : "M");
    } else {
        p = put_s_cap(p, end, "-");
    }
    p = put_s_cap(p, end, " B=");
    {
        uint16_t v = cal_dev_boot_count();
        char     tmp[5];
        uint8_t  n = 0u;

        do {
            tmp[n] = (char)('0' + (v % 10u));
            v /= 10u;
            n++;
        } while ((v != 0u) && (n < sizeof(tmp)));
        while (n > 0u) {
            n--;
            if (p < end) {
                *p++ = tmp[n];
            }
        }
    }
    *p = '\0';
}
