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

static char *put_u32_2(char *p, uint32_t v)
{
    *p++ = (char)('0' + ((v / 10u) % 10u));
    *p++ = (char)('0' + (v % 10u));
    return p;
}

/* One compact row for OLED row 4 (21 characters):
 *   MM-DD HH:MM:SS WDAY H|M   (H/M is the field the encoder edits)
 *   ---- -- --:--:-- ERR      (RTC not ready)
 */
void m4_dev_status(char *buf, size_t cap)
{
    static const char *const wd[7] = {
        "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"
    };
    pm_datetime_t dt;
    char         *p;
    char         *end;

    if ((buf == NULL) || (cap == 0u)) {
        return;
    }
    p   = buf;
    end = buf + (cap - 1u);

    if (m4_dev_now(&dt) == 0) {
        p = put_s_cap(p, end, "---- -- --:--:-- ERR");
        *p = '\0';
        return;
    }
    p = put_u32_2(p, dt.month);
    *p++ = '-';
    p = put_u32_2(p, dt.day);
    *p++ = ' ';
    p = put_u32_2(p, dt.hour);
    *p++ = ':';
    p = put_u32_2(p, dt.minute);
    *p++ = ':';
    p = put_u32_2(p, dt.second);
    *p++ = ' ';
    p = put_s_cap(p, end, wd[dt.weekday % 7u]);
    *p++ = ' ';
    *p++ = (s_sel == 0u) ? 'H' : 'M';
    *p = '\0';
}
