/*
 * m3_dev.h - M3 sensing: HC-SR04 distance, PB14 tracking and encoder count.
 *
 * The component only schedules the silent sonar job and exposes snapshots for
 * the OLED page and telemetry. It does not own actuators; entering M3 relies
 * on the previous mode's exit hook to leave them safe.
 */
#ifndef M3_DEV_H
#define M3_DEV_H

#include <stddef.h>
#include <stdint.h>

void m3_dev_init(void);
void m3_dev_enter(void);
void m3_dev_exit(void);
void m3_dev_tick(uint32_t now_ms);

int  m3_dev_active(void);

/* Last good distance in 0.1 cm. 0 when no reading is available yet. */
int m3_dev_distance(int32_t *cm10);

/* Compact OLED row-3 status, e.g. "M3 D=123.4 T=0 E=42". */
void m3_dev_status(char *buf, size_t cap);

/* M3 command surface. NULL when the line is not an M3 command. */
const char *m3_dev_cmd(const char *line);

#endif /* M3_DEV_H */
