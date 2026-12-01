/*
 * rgb_dev.h - three-channel RGB LED on TIM3 CH1/CH2/CH3 (PA6/PA7/PB0).
 */
#ifndef RGB_DEV_H
#define RGB_DEV_H

#include <stdint.h>

/* Opens the three channels at 1 kHz with 0% duty. */
void rgb_dev_init(void);

/* Programmatic colour for the M1 alarm. Components 0..100. Returns 0 on
 * success, -1 when the three channels did not all open. */
int rgb_dev_set(uint8_t r, uint8_t g, uint8_t b);

/* Last programmed colour. Any pointer may be NULL. */
void rgb_dev_get(uint8_t *r, uint8_t *g, uint8_t *b);

/* "RGB" / "RGB <r> <g> <b>" (0..100) / "RGB off" / "RGB stat". */
const char *rgb_dev_cmd(const char *line);

#endif /* RGB_DEV_H */
