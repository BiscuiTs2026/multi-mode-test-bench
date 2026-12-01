/*
 * rgb_dev.h - three-channel RGB LED on TIM3 CH1/CH2/CH3 (PA6/PA7/PB0).
 */
#ifndef RGB_DEV_H
#define RGB_DEV_H

/* Opens the three channels at 1 kHz with 0% duty. */
void rgb_dev_init(void);

/* "RGB" / "RGB <r> <g> <b>" (0..100) / "RGB off" / "RGB stat". */
const char *rgb_dev_cmd(const char *line);

#endif /* RGB_DEV_H */
