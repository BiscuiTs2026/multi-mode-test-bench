/*
 * m4_dev.h - M4 perpetual calendar mode.
 *
 * Shows the RTC date/time/weekday and lets the local encoder change the hour
 * or minute. The value is written back through the existing RTC component, so
 * TIME/TIMESET and the encoder share one clock source.
 */
#ifndef M4_DEV_H
#define M4_DEV_H

#include "pm_common.h"
#include "pm_time.h"

void m4_dev_init(void);
void m4_dev_enter(void);
void m4_dev_exit(void);
void m4_dev_tick(uint32_t now_ms);

int m4_dev_active(void);

/* KEY2: hour -> minute -> hour. */
void m4_dev_select_next(void);

/* Encoder detents: adjust the selected field by `steps`, wrapping inside
 * 0..23 (hour) or 0..59 (minute). No-op when the RTC is not usable. */
void m4_dev_adjust(int32_t steps);

/* 1 when the RTC returned a valid epoch. */
int m4_dev_now(pm_datetime_t *dt);

/* 0 = hour, 1 = minute. */
uint8_t m4_dev_selected(void);

/* Row 3 text, e.g. "RTC=OK SEL=H B=2" or "RTC=ERR SEL=-". */
void m4_dev_status(char *buf, size_t cap);

#endif /* M4_DEV_H */
