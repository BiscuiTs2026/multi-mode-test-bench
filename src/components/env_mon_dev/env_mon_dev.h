/*
 * env_mon_dev.h - M1 environment monitor.
 *
 * Owns the four thresholds, evaluates the cached AHT20/ADC samples and drives
 * the alarm outputs (relay, buzzer, RGB). Threshold changes and mode entry are
 * main-loop context; no ISR calls here.
 */
#ifndef ENV_MON_DEV_H
#define ENV_MON_DEV_H

#include <stddef.h>
#include <stdint.h>

/* Selection order used by KEY2 / encoder rotation. */
#define ENV_MON_SEL_TEMP 0u
#define ENV_MON_SEL_RH   1u
#define ENV_MON_SEL_NTC  2u
#define ENV_MON_SEL_POT  3u

void env_mon_init(void);
void env_mon_enter(void);
void env_mon_exit(void);
void env_mon_tick(uint32_t now_ms);
void env_mon_refresh(void);          /* re-evaluate and apply immediately */

int      env_mon_active(void);
uint32_t env_mon_alarm_mask(void);
int      env_mon_output_on(void);    /* relay + buzzer are on */
int      env_mon_rgb_on(void);       /* RGB is showing the alarm colour */

uint8_t     env_mon_selected(void);
const char *env_mon_selected_name(void);
void        env_mon_select_next(void);
void        env_mon_adjust(int32_t steps);

/* 0 = ok, -1 = out of range, -2 = unknown name. */
int env_mon_set_threshold(const char *name, uint32_t value);
int env_mon_get_threshold(const char *name, uint32_t *value);
int env_mon_set_selected(uint32_t value);
uint32_t env_mon_threshold(uint8_t sel);

/* One-line status for OLED row 3, e.g. "M1 OK T=300 RLY=0" or
 * "M1 ALM T RH RLY=1". Always NUL-terminated. */
void env_mon_status(char *buf, size_t cap);

#endif /* ENV_MON_DEV_H */
