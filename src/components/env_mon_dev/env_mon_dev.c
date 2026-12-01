/*
 * env_mon_dev.c - M1 threshold store, alarm evaluation and output fan-out.
 *
 * Threshold defaults keep a normally running board below every limit:
 *   temperature 30.0 C, humidity 70.0 %, NTC 3500, POT 4000 (12-bit raw).
 * A threshold of 0 disables that channel.
 */
#include "env_mon_dev.h"

#include "adc_dev.h"
#include "aht20_dev.h"
#include "pm_cmd.h"
#include "pm_env_alarm.h"
#include "pm_servo.h"
#include "relay_dev.h"
#include "rgb_dev.h"

#define ENV_TICK_MS       200u
#define ENV_THR_T_DEF     300u
#define ENV_THR_RH_DEF    700u
#define ENV_THR_NTC_DEF   3500u
#define ENV_THR_POT_DEF   4000u
#define ENV_T_MAX         1250u
#define ENV_RH_MAX        1000u
#define ENV_RAW_MAX       4095u
#define ENV_RAW_STEP      32

static pm_env_thresholds_t s_thr = {
    ENV_THR_T_DEF, ENV_THR_RH_DEF, ENV_THR_NTC_DEF, ENV_THR_POT_DEF
};
static uint8_t  s_active;
static uint8_t  s_sel;
static uint8_t  s_output_on;
static uint8_t  s_rgb_on;
static uint32_t s_mask;
static uint32_t s_next_ms;

static uint32_t eval_now(void)
{
    int32_t  rh10 = 0;
    int32_t  t10  = 0;
    int      have_aht = aht20_reading(&rh10, &t10);
    uint16_t ntc = 0u;
    uint16_t pot = 0u;
    int      have_adc = adc_dev_last(&ntc, &pot);   // arch-allow: component accessor

    return pm_env_alarm_eval(&s_thr, have_aht, t10, rh10, have_adc, ntc, pot);
}

/* Normal monitoring is green; an active alarm is red and also energises the
 * relay plus the fixed 200 Hz / 20% buzzer. */
static void apply_outputs(uint32_t mask)
{
    if (s_active == 0u) {
        return;
    }
    if (mask != 0u) {
        (void)relay_dev_set(1);
        (void)pm_pwm_buzzer_set(PM_PWM_BUZ_FIXED_HZ, PM_PWM_BUZ_FIXED_DUTY);
        (void)rgb_dev_set(100u, 0u, 0u);
        s_output_on = 1u;
        s_rgb_on = 1u;
    } else {
        (void)relay_dev_set(0);
        pm_pwm_buzzer_off();
        (void)rgb_dev_set(0u, 100u, 0u);
        s_output_on = 0u;
        s_rgb_on = 0u;
    }
}

static void update(void)
{
    uint32_t mask = (s_active != 0u) ? eval_now() : 0u;

    s_mask = mask;
    apply_outputs(mask);
}

void env_mon_init(void)
{
    s_thr.temp_t10 = ENV_THR_T_DEF;
    s_thr.rh10     = ENV_THR_RH_DEF;
    s_thr.ntc_raw  = ENV_THR_NTC_DEF;
    s_thr.pot_raw  = ENV_THR_POT_DEF;
    s_active    = 0u;
    s_sel       = ENV_MON_SEL_TEMP;
    s_output_on = 0u;
    s_rgb_on    = 0u;
    s_mask      = 0u;
    s_next_ms   = 0u;
}

void env_mon_enter(void)
{
    s_active  = 1u;
    s_next_ms = 0u;
    update();
}

void env_mon_exit(void)
{
    s_active = 0u;
    (void)relay_dev_set(0);
    pm_pwm_buzzer_off();
    (void)rgb_dev_set(0u, 0u, 0u);
    s_output_on = 0u;
    s_rgb_on    = 0u;
    s_mask      = 0u;
}

void env_mon_tick(uint32_t now_ms)
{
    if (s_active == 0u) {
        return;
    }
    if ((int32_t)(now_ms - s_next_ms) < 0) {
        return;
    }
    s_next_ms = now_ms + ENV_TICK_MS;
    update();
}

void env_mon_refresh(void)
{
    if (s_active != 0u) {
        update();
    }
}

int env_mon_active(void)
{
    return (s_active != 0u) ? 1 : 0;
}

uint32_t env_mon_alarm_mask(void)
{
    return s_mask;
}

int env_mon_output_on(void)
{
    return (s_output_on != 0u) ? 1 : 0;
}

int env_mon_rgb_on(void)
{
    return (s_rgb_on != 0u) ? 1 : 0;
}

static uint16_t max_for(uint8_t sel)
{
    if (sel == ENV_MON_SEL_TEMP) {
        return (uint16_t)ENV_T_MAX;
    }
    if (sel == ENV_MON_SEL_RH) {
        return (uint16_t)ENV_RH_MAX;
    }
    return (uint16_t)ENV_RAW_MAX;
}

static uint16_t *slot_for(uint8_t sel)
{
    if (sel == ENV_MON_SEL_TEMP) {
        return &s_thr.temp_t10;
    }
    if (sel == ENV_MON_SEL_RH) {
        return &s_thr.rh10;
    }
    if (sel == ENV_MON_SEL_NTC) {
        return &s_thr.ntc_raw;
    }
    return &s_thr.pot_raw;
}

static int sel_from_name(const char *name)
{
    if (pm_cmd_ci_equal(name, "temp") != 0) {
        return (int)ENV_MON_SEL_TEMP;
    }
    if (pm_cmd_ci_equal(name, "rh") != 0) {
        return (int)ENV_MON_SEL_RH;
    }
    if (pm_cmd_ci_equal(name, "ntc") != 0) {
        return (int)ENV_MON_SEL_NTC;
    }
    if (pm_cmd_ci_equal(name, "pot") != 0) {
        return (int)ENV_MON_SEL_POT;
    }
    return -1;
}

uint8_t env_mon_selected(void)
{
    return s_sel;
}

const char *env_mon_selected_name(void)
{
    static const char *names[4] = { "T", "RH", "N", "P" };

    return names[s_sel & 3u];
}

void env_mon_select_next(void)
{
    s_sel = (uint8_t)((s_sel + 1u) & 3u);
}

void env_mon_adjust(int32_t steps)
{
    int32_t v;
    int32_t step;
    int32_t hi = (int32_t)max_for(s_sel);

    if (s_active == 0u) {
        return;
    }
    v = (int32_t)*slot_for(s_sel);
    step = (s_sel >= ENV_MON_SEL_NTC) ? ENV_RAW_STEP : 1;
    v += steps * step;
    if (v < 0) {
        v = 0;
    }
    if (v > hi) {
        v = hi;
    }
    *slot_for(s_sel) = (uint16_t)v;
    update();
}

int env_mon_set_threshold(const char *name, uint32_t value)
{
    int sel = sel_from_name(name);

    if ((sel < 0) || (value > (uint32_t)max_for((uint8_t)sel))) {
        return (sel < 0) ? -2 : -1;
    }
    *slot_for((uint8_t)sel) = (uint16_t)value;
    update();
    return 0;
}

int env_mon_get_threshold(const char *name, uint32_t *value)
{
    int sel = sel_from_name(name);

    if ((sel < 0) || (value == NULL)) {
        return -2;
    }
    *value = (uint32_t)*slot_for((uint8_t)sel);
    return 0;
}

int env_mon_set_selected(uint32_t value)
{
    if (value > (uint32_t)max_for(s_sel)) {
        return -1;
    }
    *slot_for(s_sel) = (uint16_t)value;
    update();
    return 0;
}

uint32_t env_mon_threshold(uint8_t sel)
{
    if (sel > ENV_MON_SEL_POT) {
        return 0u;
    }
    return (uint32_t)*slot_for(sel);
}

static char *put_s(char *p, const char *s, char *end)
{
    while ((*s != '\0') && (p + 1 < end)) {
        *p++ = *s++;
    }
    return p;
}

static char *put_u32(char *p, uint32_t v, char *end)
{
    char  b[11];
    char *q = &b[sizeof(b) - 1u];

    *q = '\0';
    do {
        *--q = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u);
    return put_s(p, q, end);
}

void env_mon_status(char *buf, size_t cap)
{
    char *end;
    char *p;

    if ((buf == NULL) || (cap == 0u)) {
        return;
    }
    end = buf + cap;
    p = buf;

    p = put_s(p, "M1 ", end);
    if (s_mask == 0u) {
        p = put_s(p, "OK ", end);
        p = put_s(p, env_mon_selected_name(), end);
        if (p + 1 < end) {
            *p++ = '=';
        }
        p = put_u32(p, env_mon_threshold(s_sel), end);
    } else {
        p = put_s(p, "ALM", end);
        if ((s_mask & PM_ENV_ALARM_TEMP) != 0u) {
            p = put_s(p, " T", end);
        }
        if ((s_mask & PM_ENV_ALARM_RH) != 0u) {
            p = put_s(p, " RH", end);
        }
        if ((s_mask & PM_ENV_ALARM_NTC) != 0u) {
            p = put_s(p, " N", end);
        }
        if ((s_mask & PM_ENV_ALARM_POT) != 0u) {
            p = put_s(p, " P", end);
        }
    }
    p = put_s(p, " RLY=", end);
    if (p + 1 < end) {
        *p++ = (s_output_on != 0u) ? '1' : '0';
    }
    *p = '\0';
}
