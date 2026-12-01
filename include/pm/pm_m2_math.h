/*
 * pm_m2_math.h - pure helpers shared by the M2 actuator lab and host tests.
 *
 * No hardware, no globals: clamping and preset stepping are easy to get wrong
 * at the edges, so they live here where the host tests can hit every branch.
 */
#ifndef PM_M2_MATH_H
#define PM_M2_MATH_H

#include <stdint.h>

#define PM_M2_SERVO_MIN_DEG10   0
#define PM_M2_SERVO_MAX_DEG10   1800
#define PM_M2_DUTY_MIN          0
#define PM_M2_DUTY_MAX          100

/* Clamp a servo angle in 0.1 degree units to 0..1800. */
int32_t pm_m2_clamp_deg10(int32_t deg10);

/* Clamp a motor duty in percent to 0..100. */
int32_t pm_m2_clamp_duty(int32_t duty);

/* Wrap a preset index by `steps` within 0..count-1. count==0 returns 0. */
uint8_t pm_m2_preset_step(uint8_t index, int32_t steps, uint8_t count);

#endif /* PM_M2_MATH_H */
