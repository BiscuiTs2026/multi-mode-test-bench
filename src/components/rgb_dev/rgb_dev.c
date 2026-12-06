/*
 * rgb_dev.c - RGB LED component on the three TIM3 channels.
 *
 * Percent in the command surface (0..100), per-mille in the pm_pwm contract.
 * The three channels share one 1 kHz time base; all values are remembered so
 * "RGB stat" can report them even after a write failed.
 */
#include "rgb_dev.h"

#include "pm_cmd.h"
#include "pm_pwm.h"
#include "pm_servo.h"

#include <stdint.h>

#define RGB_FREQ_HZ  1000u

static pm_pwm_t s_pwm[3];
static uint8_t  s_pct[3];
static uint8_t  s_ready;
static char     s_reply[64];

static char *put_s(char *p, const char *s)
{
    while (*s != '\0') {
        *p++ = *s++;
    }
    return p;
}

static int parse_pct(const char **pp, uint32_t *out)
{
    const char *p = *pp;
    uint32_t v = 0u;
    int any = 0;

    while (*p == ' ') {
        p++;
    }
    while ((*p >= '0') && (*p <= '9')) {
        v = (v * 10u) + (uint32_t)(*p - '0');
        any = 1;
        p++;
    }
    if ((any == 0) || (v > 100u)) {
        return 0;
    }
    while (*p == ' ') {
        p++;
    }
    *pp = p;
    *out = v;
    return 1;
}

static void apply(void)
{
    /* Board wiring: PA6/CH1 blue, PA7/CH2 green, PB0/CH3 red. */
    (void)pm_pwm_set_duty(&s_pwm[0], (uint16_t)((uint16_t)s_pct[2] * 10u));
    (void)pm_pwm_set_duty(&s_pwm[1], (uint16_t)((uint16_t)s_pct[1] * 10u));
    (void)pm_pwm_set_duty(&s_pwm[2], (uint16_t)((uint16_t)s_pct[0] * 10u));
}

void rgb_dev_init(void)
{
    pm_pwm_cfg_t cfg = {0};
    uint8_t i;
    uint8_t ok = 1u;

    cfg.freq_hz = RGB_FREQ_HZ;
    cfg.duty_permille = 0u;
    for (i = 0u; i < 3u; i++) {
        cfg.hw_id = (uint8_t)(PM_PWM_HW_RGB_R + i);
        if (pm_pwm_init(&s_pwm[i], &cfg) != PM_OK) {
            ok = 0u;
        }
        s_pct[i] = 0u;
    }
    s_ready = ok;
}

int rgb_dev_set(uint8_t r, uint8_t g, uint8_t b)
{
    if ((r > 100u) || (g > 100u) || (b > 100u)) {
        return -1;
    }
    s_pct[0] = r;
    s_pct[1] = g;
    s_pct[2] = b;
    apply();
    return (s_ready != 0u) ? 0 : -1;
}

void rgb_dev_get(uint8_t *r, uint8_t *g, uint8_t *b)
{
    if (r != NULL) {
        *r = s_pct[0];
    }
    if (g != NULL) {
        *g = s_pct[1];
    }
    if (b != NULL) {
        *b = s_pct[2];
    }
}

const char *rgb_dev_cmd(const char *line)
{
    const char *p;
    uint32_t v[3];
    char *q;
    uint8_t i;

    if (pm_cmd_ci_equal(line, "RGB")) {
        q = s_reply;
        q = put_s(q, "RGB ");
        q = pm_cmd_sput_u32(q, s_pct[0]);
        q = put_s(q, " ");
        q = pm_cmd_sput_u32(q, s_pct[1]);
        q = put_s(q, " ");
        q = pm_cmd_sput_u32(q, s_pct[2]);
        q = put_s(q, " hz=1000");
        q = put_s(q, "\r\n");
        *q = '\0';
        return s_reply;
    }
    if (pm_cmd_ci_equal(line, "RGB OFF")) {
        for (i = 0u; i < 3u; i++) {
            s_pct[i] = 0u;
        }
        apply();
        return "RGB off ok\r\n";
    }
    if (pm_cmd_ci_equal(line, "RGB STAT")) {
        return rgb_dev_cmd("RGB");
    }
    if (!pm_cmd_ci_starts(line, "RGB ", &p)) {
        return NULL;
    }
    if (s_ready == 0u) {
        return "RGB err=init\r\n";
    }

    for (i = 0u; i < 3u; i++) {
        if (!parse_pct(&p, &v[i])) {
            return "RGB err=param\r\n";
        }
    }
    if (*p != '\0') {
        return "RGB err=param\r\n";
    }

    for (i = 0u; i < 3u; i++) {
        s_pct[i] = (uint8_t)v[i];
    }
    apply();
    return "RGB ok\r\n";
}
