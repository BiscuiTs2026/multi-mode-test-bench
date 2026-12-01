/*
 * heartbeat_dev.h - IDLE-only 500 ms heartbeat on a board I/O pin.
 *
 * The pin is injected by the entry layer so this component does not depend on
 * the board header. The heartbeat is exclusive to IDLE: in every other mode the
 * pin is driven low.
 */
#ifndef HEARTBEAT_DEV_H
#define HEARTBEAT_DEV_H

#include "pm_gpio.h"

void heartbeat_dev_init(pm_gpio_pin_t pin);
void heartbeat_dev_service(uint32_t now_ms);

#endif /* HEARTBEAT_DEV_H */
