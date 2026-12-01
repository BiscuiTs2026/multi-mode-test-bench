/*
 * encoder_dev.h - command interface for the PA8/PA9 quadrature encoder.
 */
#ifndef ENCODER_DEV_H
#define ENCODER_DEV_H

#include <stdint.h>

void encoder_dev_init(void);

/* Main-loop poll: converts count changes into MODE_EVT_ENC detents and the
 * optional PB15 button into MODE_EVT_ENC_BTN, so the encoder reaches the mode
 * layer through the same queue as the keys and serial commands. */
void encoder_dev_service(uint32_t now);

/* Raw x4 count for M3 display/telemetry. 0 when the module is not built or
 * not initialised. */
int32_t encoder_dev_count(void);

/* Handles lines starting with "ENC"; returns NULL for anything else.
 * The returned string is a complete reply including CRLF. */
const char *encoder_dev_cmd(const char *line);

#endif /* ENCODER_DEV_H */
