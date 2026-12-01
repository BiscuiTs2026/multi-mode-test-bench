/*
 * pm_m2_math.c - pure actuator-lab helpers (host-testable).
 */
#include "pm_m2_math.h"

int32_t pm_m2_clamp_deg10(int32_t deg10)
{
    if (deg10 < PM_M2_SERVO_MIN_DEG10) {
        return PM_M2_SERVO_MIN_DEG10;
    }
    if (deg10 > PM_M2_SERVO_MAX_DEG10) {
        return PM_M2_SERVO_MAX_DEG10;
    }
    return deg10;
}

int32_t pm_m2_clamp_duty(int32_t duty)
{
    if (duty < PM_M2_DUTY_MIN) {
        return PM_M2_DUTY_MIN;
    }
    if (duty > PM_M2_DUTY_MAX) {
        return PM_M2_DUTY_MAX;
    }
    return duty;
}

uint8_t pm_m2_preset_step(uint8_t index, int32_t steps, uint8_t count)
{
    int32_t v;

    if (count == 0u) {
        return 0u;
    }
    v = (int32_t)(index % count) + steps;
    v %= (int32_t)count;
    if (v < 0) {
        v += (int32_t)count;
    }
    return (uint8_t)v;
}
