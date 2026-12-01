/*
 * pm_env_alarm.c - pure threshold comparison used by M1 and the host tests.
 */
#include "pm_env_alarm.h"

#include <stddef.h>

static int over_u16(uint16_t limit, int32_t value)
{
    return ((limit != 0u) && (value > (int32_t)limit)) ? 1 : 0;
}

uint32_t pm_env_alarm_eval(const pm_env_thresholds_t *thr,
                           int have_aht, int32_t t10, int32_t rh10,
                           int have_adc, uint16_t ntc, uint16_t pot)
{
    uint32_t mask = 0u;

    if (thr == NULL) {
        return 0u;
    }
    if (have_aht != 0) {
        if (over_u16(thr->temp_t10, t10) != 0) {
            mask |= PM_ENV_ALARM_TEMP;
        }
        if (over_u16(thr->rh10, rh10) != 0) {
            mask |= PM_ENV_ALARM_RH;
        }
    }
    if (have_adc != 0) {
        if (over_u16(thr->ntc_raw, (int32_t)ntc) != 0) {
            mask |= PM_ENV_ALARM_NTC;
        }
        if (over_u16(thr->pot_raw, (int32_t)pot) != 0) {
            mask |= PM_ENV_ALARM_POT;
        }
    }
    return mask;
}
