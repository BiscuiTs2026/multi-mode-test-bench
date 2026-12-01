/*
 * heartbeat_dev.c - PA12 heartbeat, active only in IDLE.
 *
 * 500 ms toggle gives a 1 Hz square wave (1 s period), which can be checked by
 * reading GPIOA ODR bit 12 twice or by watching the OLED `IDLE HB=` counter.
 * Outside IDLE the pin is held low so no output state leaks across modes.
 */
#include "heartbeat_dev.h"

#include "mode_dev.h"
#include "pm_osal.h"

static pm_gpio_pin_t s_pin;
static uint32_t      s_next_ms;
static uint8_t       s_ready;
static uint8_t       s_level;

static const pm_gpio_cfg_t s_cfg = {
    .dir           = PM_GPIO_DIR_OUT,
    .pull          = PM_GPIO_PULL_NONE,
    .speed         = PM_GPIO_SPEED_LOW,
    .initial_level = PM_GPIO_LEVEL_LOW,
};

void heartbeat_dev_init(pm_gpio_pin_t pin)
{
    s_pin     = pin;
    s_level   = 0u;
    s_next_ms = pm_osal_now_ms();
    s_ready   = (pm_gpio_configure(s_pin, &s_cfg) == PM_OK) ? 1u : 0u;
}

void heartbeat_dev_service(uint32_t now_ms)
{
    if (s_ready == 0u) {
        return;
    }
    if (mode_dev_current() != 0u) {
        if (s_level != 0u) {
            (void)pm_gpio_write(s_pin, PM_GPIO_LEVEL_LOW);
            s_level = 0u;
        }
        return;
    }
    if ((int32_t)(now_ms - s_next_ms) >= 0) {
        s_next_ms += 500u;
        (void)pm_gpio_toggle(s_pin);
        s_level = (s_level != 0u) ? 0u : 1u;
    }
}
