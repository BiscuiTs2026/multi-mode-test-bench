/*
 * m2_dev.h - M2 actuator lab: servo, motor, RGB, relay and short beeps.
 *
 * M2 owns the actuators while it is active. Entry and exit both force a safe
 * state: servo centred, motor coasting, RGB off, relay released, buzzer off.
 * The buzzer is short-only here: every request is clamped to 500 ms and the
 * tick silences any continuous tone that a generic PWM command may have left.
 */
#ifndef M2_DEV_H
#define M2_DEV_H

#include <stddef.h>
#include <stdint.h>

void m2_dev_init(void);
void m2_dev_enter(void);
void m2_dev_exit(void);
void m2_dev_tick(uint32_t now_ms);

int  m2_dev_active(void);

typedef struct {
    uint8_t  selected;       /* 0 servo, 1 motor, 2 RGB, 3 relay, 4 buzzer */
    int32_t  servo_deg10;
    int      motor_dir;
    uint32_t motor_duty;
    uint8_t  r;
    uint8_t  g;
    uint8_t  b;
    int      relay_on;
    int      beep_on;
} m2_dev_snapshot_t;

void m2_dev_snapshot(m2_dev_snapshot_t *snap);
void m2_dev_select_next(void);
void m2_dev_adjust(int32_t steps);   /* encoder detents */
void m2_dev_action(void);            /* encoder push button */

/* One-line row for OLED row 3 (at most 21 characters), e.g.
 * "M2 S90 M50 R0 C0". */
void m2_dev_status(char *buf, size_t cap);

/* M2 command surface. NULL when the line is not an M2 command. */
const char *m2_dev_cmd(const char *line);

#endif /* M2_DEV_H */
