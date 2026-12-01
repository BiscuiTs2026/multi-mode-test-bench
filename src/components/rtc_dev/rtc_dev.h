/*
 * rtc_dev.h - calendar/RTC command component.
 *
 * Owns one RTC object and one BKP block, and keeps a tiny parameter store in
 * the backup registers:
 *   DR0 magic (0xA5C3), DR1 layout version, DR2 boot counter,
 *   DR3/DR4 a 32-bit parameter (low/high half).
 */
#ifndef RTC_DEV_H
#define RTC_DEV_H

#include "pm_common.h"

/* Opens the backup block and the RTC, seeds a cold domain and bumps the boot
 * counter. Call once after the platform and only after pm_cmd_out_init(). */
void cal_dev_init(void);

/* TIME / TIMESET / PARAM front end. NULL when the line is not ours. */
const char *cal_dev_cmd(const char *line);

/* 0 when the RTC is not available, otherwise seconds since 2000-01-01. */
uint32_t cal_dev_epoch(void);

/* Writes a new epoch through pm_rtc_set(). 0 on success, -1 when the RTC is
 * not ready or the model rejects the value. */
int cal_dev_set_epoch(uint32_t epoch);

int      cal_dev_ready(void);
uint16_t cal_dev_boot_count(void);
uint32_t cal_dev_param(void);

#endif /* RTC_DEV_H */
