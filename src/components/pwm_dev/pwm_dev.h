/*
 * pwm_dev.h - command front end for the servo and the passive buzzer.
 *
 * The glue calls pwm_dev_cmd() with one already-parsed command line. A NULL
 * return means "not mine"; otherwise the returned pointer holds the single
 * line reply (CRLF terminated) that the caller sends verbatim.
 */
#ifndef PWM_DEV_H
#define PWM_DEV_H

#include <stdint.h>

/* Brings the two outputs up. Safe to call once from the entry layer. */
void pwm_dev_init(void);

/* Programmatic servo control for M2. deg10 is 0.1 degree, 0..1800.
 * Returns 0 on success, -1 when out of range or the channel is not open. */
int pwm_dev_servo_set_deg10(int32_t deg10);

/* Last commanded servo angle in 0.1 degree units (900 before the first set). */
uint32_t pwm_dev_servo_deg10(void);

/* Returns NULL when `line` is not a PWM command. */
const char *pwm_dev_cmd(const char *line);

#endif /* PWM_DEV_H */
