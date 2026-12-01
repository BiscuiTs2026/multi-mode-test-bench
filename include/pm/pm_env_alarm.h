/*
 * pm_env_alarm.h - environment alarm evaluation, no hardware.
 *
 * Four independent upper limits. A zero limit disables that channel. Values
 * are compared only when the matching sample source is valid, so a missing
 * AHT20 or ADC sample never raises an alarm.
 *
 * Raw NTC/POT limits are in 12-bit ADC counts; temperature/humidity limits are
 * in the same tenths units as the telemetry frame (t10/rh10).
 */
#ifndef PM_ENV_ALARM_H
#define PM_ENV_ALARM_H

#include <stdint.h>

#define PM_ENV_ALARM_TEMP  0x01u
#define PM_ENV_ALARM_RH    0x02u
#define PM_ENV_ALARM_NTC   0x04u
#define PM_ENV_ALARM_POT   0x08u

typedef struct {
    uint16_t temp_t10;
    uint16_t rh10;
    uint16_t ntc_raw;
    uint16_t pot_raw;
} pm_env_thresholds_t;

/* Returns the OR of PM_ENV_ALARM_* bits. `thr` may be NULL (returns 0). */
uint32_t pm_env_alarm_eval(const pm_env_thresholds_t *thr,
                           int have_aht, int32_t t10, int32_t rh10,
                           int have_adc, uint16_t ntc, uint16_t pot);

#endif /* PM_ENV_ALARM_H */
