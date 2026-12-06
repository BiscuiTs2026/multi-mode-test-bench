/*
 * m2_dev.c - M2 actuator lab.
 *
 * Command control and the local KEY2/encoder path share every setter, so the
 * two entry points cannot drift. The component reads the live component state
 * (servo/motor/relay/RGB) instead of keeping a second copy; generic commands
 * issued from the console are therefore reflected in the next status line.
 */
#include "m2_dev.h"

#include "motor_dev.h"
#include "pm_cmd.h"
#include "pm_m2_math.h"
#include "pm_osal.h"
#include "pm_pwm.h"
#include "pm_servo.h"
#include "pwm_dev.h"
#include "relay_dev.h"
#include "rgb_dev.h"

#include <stdint.h>

#define M2_REPLY_MAX       160u
#define M2_SERVO_STEP_DEG10 50
#define M2_MOTOR_STEP_PCT   10
#define M2_BEEP_MS_DEF      100u
#define M2_BEEP_MS_MAX      500u
#define M2_BEEP_HZ          2000u
#define M2_BEEP_DUTY        50u
#define M2_PRESET_COUNT     6u

static const uint8_t s_presets[M2_PRESET_COUNT][3] = {
    {   0u,   0u,   0u },   /* off   */
    { 100u,   0u,   0u },   /* red   */
    {   0u, 100u,   0u },   /* green */
    {   0u,   0u, 100u },   /* blue  */
    { 100u, 100u,   0u },   /* yellow*/
    { 100u, 100u, 100u },   /* white */
};

static uint8_t  s_active;
static uint8_t  s_sel;
static uint8_t  s_beep_on;
static uint32_t s_beep_until;
static char     s_reply[M2_REPLY_MAX];

static char *put_s(char *p, const char *s)
{
    while (*s != '\0') {
        *p++ = *s++;
    }
    return p;
}

static const char *skip_sp(const char *p)
{
    while (*p == ' ') {
        p++;
    }
    return p;
}

static int take_u32(const char **pp, uint32_t *out)
{
    const char *p = skip_sp(*pp);
    uint32_t    v = 0u;
    uint8_t     any = 0u;

    while ((*p >= '0') && (*p <= '9')) {
        v = (v * 10u) + (uint32_t)(*p - '0');
        p++;
        any = 1u;
    }
    if (any == 0u) {
        return 0;
    }
    *pp = p;
    *out = v;
    return 1;
}

static int take_word(const char **pp, char *buf, size_t cap)
{
    const char *p = skip_sp(*pp);
    size_t      n = 0u;

    while ((*p != '\0') && (*p != ' ')) {
        if (n + 1u >= cap) {
            return 0;
        }
        buf[n++] = *p++;
    }
    buf[n] = '\0';
    if (n == 0u) {
        return 0;
    }
    *pp = p;
    return 1;
}

static const char *reply_lit(const char *s)
{
    char *p = put_s(s_reply, s);

    p = put_s(p, "\r\n");
    *p = '\0';
    return s_reply;
}

static void apply_preset(uint8_t idx)
{
    idx = (uint8_t)(idx % M2_PRESET_COUNT);
    (void)rgb_dev_set(s_presets[idx][0], s_presets[idx][1], s_presets[idx][2]);
}

static uint8_t rgb_code(void)
{
    uint8_t r = 0u;
    uint8_t g = 0u;
    uint8_t b = 0u;
    uint8_t i;

    rgb_dev_get(&r, &g, &b);
    for (i = 0u; i < M2_PRESET_COUNT; i++) {
        if ((s_presets[i][0] == r) && (s_presets[i][1] == g) &&
            (s_presets[i][2] == b)) {
            return i;
        }
    }
    return M2_PRESET_COUNT;
}

static uint8_t current_preset(void)
{
    uint8_t c = rgb_code();

    return (c >= M2_PRESET_COUNT) ? 0u : c;
}

static void beep(uint32_t ms, uint32_t now)
{
    if (ms == 0u) {
        ms = M2_BEEP_MS_DEF;
    }
    if (ms > M2_BEEP_MS_MAX) {
        ms = M2_BEEP_MS_MAX;
    }
    if (pm_pwm_buzzer_set(M2_BEEP_HZ, M2_BEEP_DUTY) == 0) {
        s_beep_on    = 1u;
        s_beep_until = now + ms;
    }
}

static void safe_outputs(void)
{
    (void)pwm_dev_servo_set_deg10(900);
    (void)motor_dev_set_state(0, 0u);
    (void)rgb_dev_set(0u, 0u, 0u);
    (void)relay_dev_set(0);
    pm_pwm_buzzer_off();
    s_beep_on = 0u;
}

void m2_dev_init(void)
{
    s_active    = 0u;
    s_sel       = 0u;
    s_beep_on   = 0u;
    s_beep_until = 0u;
}

void m2_dev_enter(void)
{
    s_active = 1u;
    s_sel    = 0u;
    safe_outputs();
}

void m2_dev_exit(void)
{
    s_active = 0u;
    safe_outputs();
}

void m2_dev_tick(uint32_t now_ms)
{
    if (s_active == 0u) {
        return;
    }
    if (s_beep_on != 0u) {
        if ((int32_t)(now_ms - s_beep_until) >= 0) {
            pm_pwm_buzzer_off();
            s_beep_on = 0u;
        }
    } else if (pm_pwm_buzzer_on() != 0) {
        /* M2 only allows short beeps. A continuous tone left by a generic
         * PWM command is silenced on the next pass. */
        pm_pwm_buzzer_off();
    }
}

int m2_dev_active(void)
{
    return (s_active != 0u) ? 1 : 0;
}

void m2_dev_snapshot(m2_dev_snapshot_t *snap)
{
    if (snap == 0) {
        return;
    }
    snap->selected    = s_sel;
    snap->servo_deg10 = pwm_dev_servo_deg10();
    snap->motor_dir   = 0;
    snap->motor_duty  = 0u;
    (void)motor_dev_get_state(&snap->motor_dir, &snap->motor_duty);
    rgb_dev_get(&snap->r, &snap->g, &snap->b);
    snap->relay_on = relay_dev_is_on();
    snap->beep_on  = (s_beep_on != 0u) ? 1 : 0;
}

void m2_dev_select_next(void)
{
    s_sel = (uint8_t)((s_sel + 1u) % 5u);
}

void m2_dev_adjust(int32_t steps)
{
    int     dir = 0;
    uint32_t duty = 0u;
    int32_t  v;
    uint8_t  idx;

    if ((s_active == 0u) || (steps == 0)) {
        return;
    }

    switch (s_sel) {
    case 0u:   /* servo */
        v = (int32_t)pwm_dev_servo_deg10() + (steps * M2_SERVO_STEP_DEG10);
        (void)pwm_dev_servo_set_deg10(pm_m2_clamp_deg10(v));
        break;
    case 1u:   /* motor */
        if (motor_dev_get_state(&dir, &duty) != 0) {
            break;
        }
        if (dir == 0) {
            dir = 1;
        }
        duty = (uint32_t)pm_m2_clamp_duty((int32_t)duty + (steps * M2_MOTOR_STEP_PCT));
        (void)motor_dev_set_state((duty == 0u) ? 0 : dir, duty);
        break;
    case 2u:   /* RGB preset */
        idx = pm_m2_preset_step(current_preset(), steps, M2_PRESET_COUNT);
        apply_preset(idx);
        break;
    case 3u:   /* relay */
        (void)relay_dev_set((relay_dev_is_on() != 0) ? 0 : 1);
        break;
    default:   /* short beep */
        beep(M2_BEEP_MS_DEF, pm_osal_now_ms());
        break;
    }
}

void m2_dev_action(void)
{
    int      dir = 0;
    uint32_t duty = 0u;
    uint8_t  idx;

    if (s_active == 0u) {
        return;
    }
    switch (s_sel) {
    case 0u:
        (void)pwm_dev_servo_set_deg10(900);
        break;
    case 1u:
        if (motor_dev_get_state(&dir, &duty) != 0) {
            break;
        }
        if (dir == 0) {
            dir = 1;
            duty = (duty == 0u) ? 50u : duty;
        } else if (dir > 0) {
            dir = -1;
        } else {
            dir = 0;
        }
        (void)motor_dev_set_state(dir, duty);
        break;
    case 2u:
        idx = pm_m2_preset_step(current_preset(), 1, M2_PRESET_COUNT);
        apply_preset(idx);
        break;
    case 3u:
        (void)relay_dev_set((relay_dev_is_on() != 0) ? 0 : 1);
        break;
    default:
        beep(M2_BEEP_MS_DEF, pm_osal_now_ms());
        break;
    }
}

void m2_dev_status(char *buf, size_t cap)
{
    int      dir = 0;
    uint32_t duty = 0u;
    char    *end;
    char    *p;

    if ((buf == NULL) || (cap == 0u)) {
        return;
    }
    end = buf + cap;
    p = buf;
    (void)motor_dev_get_state(&dir, &duty);

    p = put_s(p, "M2 S");
    p = pm_cmd_sput_u32(p, pwm_dev_servo_deg10() / 10u);
    p = put_s(p, " M");
    if (dir < 0) {
        p = put_s(p, "-");
    }
    p = pm_cmd_sput_u32(p, duty);
    p = put_s(p, " R");
    p = pm_cmd_sput_u32(p, (uint32_t)(relay_dev_is_on() != 0));
    p = put_s(p, " C");
    p = pm_cmd_sput_u32(p, (uint32_t)rgb_code());
    *p = '\0';
    if (p >= end) {
        buf[cap - 1u] = '\0';
    }
}

static const char *detail(void)
{
    int      dir = 0;
    uint32_t duty = 0u;
    uint8_t  r = 0u;
    uint8_t  g = 0u;
    uint8_t  b = 0u;
    char    *p;

    (void)motor_dev_get_state(&dir, &duty);
    rgb_dev_get(&r, &g, &b);
    p = put_s(s_reply, "M2 stat sv=");
    p = pm_cmd_sput_u32(p, pwm_dev_servo_deg10());
    p = put_s(p, " mo=");
    if (dir < 0) {
        p = put_s(p, "rev:");
    } else if (dir > 0) {
        p = put_s(p, "fwd:");
    } else {
        p = put_s(p, "stop:");
    }
    p = pm_cmd_sput_u32(p, duty);
    p = put_s(p, " rgb=");
    p = pm_cmd_sput_u32(p, r);
    p = put_s(p, ",");
    p = pm_cmd_sput_u32(p, g);
    p = put_s(p, ",");
    p = pm_cmd_sput_u32(p, b);
    p = put_s(p, " rly=");
    p = pm_cmd_sput_u32(p, (uint32_t)(relay_dev_is_on() != 0));
    p = put_s(p, " buz=");
    p = pm_cmd_sput_u32(p, (s_beep_on != 0u) ? 1u : 0u);
    p = put_s(p, " sel=");
    {
        static const char *names[5] = { "S", "M", "C", "R", "B" };

        p = put_s(p, names[s_sel % 5u]);
    }
    p = put_s(p, "\r\n");
    *p = '\0';
    return s_reply;
}

static const char *do_servo(const char *p)
{
    uint32_t deg;

    if (take_u32(&p, &deg) == 0 || deg > 180u) {
        return reply_lit("M2 err=range servo=0..180");
    }
    if (pwm_dev_servo_set_deg10((int32_t)(deg * 10u)) != 0) {
        return reply_lit("M2 err=servo");
    }
    return detail();
}

static const char *do_motor(const char *p)
{
    char     dir[8];
    uint32_t duty = 50u;
    int32_t  d;

    if (take_word(&p, dir, sizeof(dir)) == 0) {
        return reply_lit("M2 err=usage motor");
    }
    if (pm_cmd_ci_equal(dir, "FWD") != 0) {
        d = 1;
    } else if (pm_cmd_ci_equal(dir, "REV") != 0) {
        d = -1;
    } else if (pm_cmd_ci_equal(dir, "STOP") != 0) {
        d = 0;
    } else {
        return reply_lit("M2 err=usage motor=fwd|rev|stop");
    }
    if (d != 0) {
        p = skip_sp(p);
        if (*p != '\0') {
            if ((take_u32(&p, &duty) == 0) || (duty > 100u)) {
                return reply_lit("M2 err=range duty=0..100");
            }
        }
    } else {
        duty = 0u;
    }
    if (motor_dev_set_state((int)d, duty) != 0) {
        return reply_lit("M2 err=motor");
    }
    return detail();
}

static const char *do_rgb(const char *p)
{
    uint32_t r;
    uint32_t g;
    uint32_t b;

    p = skip_sp(p);
    if (pm_cmd_ci_equal(p, "OFF") != 0) {
        (void)rgb_dev_set(0u, 0u, 0u);
        return detail();
    }
    if (pm_cmd_ci_equal(p, "NEXT") != 0) {
        apply_preset((uint8_t)((current_preset() + 1u) % M2_PRESET_COUNT));
        return detail();
    }
    if ((take_u32(&p, &r) == 0) || (take_u32(&p, &g) == 0) ||
        (take_u32(&p, &b) == 0) || (r > 100u) || (g > 100u) || (b > 100u)) {
        return reply_lit("M2 err=range rgb=0..100");
    }
    (void)rgb_dev_set((uint8_t)r, (uint8_t)g, (uint8_t)b);
    return detail();
}

static const char *do_relay(const char *p)
{
    char w[8];

    if (take_word(&p, w, sizeof(w)) == 0) {
        return reply_lit("M2 err=usage relay=on|off|toggle");
    }
    if (pm_cmd_ci_equal(w, "ON") != 0) {
        (void)relay_dev_set(1);
    } else if (pm_cmd_ci_equal(w, "OFF") != 0) {
        (void)relay_dev_set(0);
    } else if (pm_cmd_ci_equal(w, "TOGGLE") != 0) {
        (void)relay_dev_set((relay_dev_is_on() != 0) ? 0 : 1);
    } else {
        return reply_lit("M2 err=usage relay=on|off|toggle");
    }
    return detail();
}

static const char *do_buz(const char *p)
{
    uint32_t ms = M2_BEEP_MS_DEF;

    p = skip_sp(p);
    if (*p != '\0') {
        if (take_u32(&p, &ms) == 0) {
            return reply_lit("M2 err=usage buz [1..500]");
        }
    }
    if ((ms == 0u) || (ms > M2_BEEP_MS_MAX)) {
        return reply_lit("M2 err=range buz=1..500");
    }
    beep(ms, pm_osal_now_ms());
    return detail();
}

static const char *do_sel(const char *p)
{
    char w[8];

    if (take_word(&p, w, sizeof(w)) == 0) {
        return reply_lit("M2 err=usage sel=sv|mo|rgb|rly|buz");
    }
    if (pm_cmd_ci_equal(w, "SV") != 0) {
        s_sel = 0u;
    } else if (pm_cmd_ci_equal(w, "MO") != 0) {
        s_sel = 1u;
    } else if (pm_cmd_ci_equal(w, "RGB") != 0) {
        s_sel = 2u;
    } else if (pm_cmd_ci_equal(w, "RLY") != 0) {
        s_sel = 3u;
    } else if (pm_cmd_ci_equal(w, "BUZ") != 0) {
        s_sel = 4u;
    } else {
        return reply_lit("M2 err=usage sel=sv|mo|rgb|rly|buz");
    }
    return detail();
}

const char *m2_dev_cmd(const char *line)
{
    const char *rest = NULL;
    const char *p;

    if (pm_cmd_ci_equal(line, "M2") != 0) {
        return m2_dev_active() ? detail() : "M2 err=mode use MODE 2\r\n";
    }
    if (pm_cmd_ci_starts(line, "M2 ", &rest) == 0) {
        return NULL;
    }
    if (m2_dev_active() == 0) {
        return "M2 err=mode use MODE 2\r\n";
    }

    p = skip_sp(rest);
    if ((*p == '\0') || (pm_cmd_ci_equal(p, "STAT") != 0)) {
        return detail();
    }
    if (pm_cmd_ci_starts(p, "SERVO", &rest) != 0) {
        return do_servo(rest);
    }
    if (pm_cmd_ci_starts(p, "MOTOR", &rest) != 0) {
        return do_motor(rest);
    }
    if (pm_cmd_ci_starts(p, "RGB", &rest) != 0) {
        return do_rgb(rest);
    }
    if (pm_cmd_ci_starts(p, "RELAY", &rest) != 0) {
        return do_relay(rest);
    }
    if (pm_cmd_ci_starts(p, "BUZ", &rest) != 0) {
        return do_buz(rest);
    }
    if (pm_cmd_ci_starts(p, "SEL", &rest) != 0) {
        return do_sel(rest);
    }
    return reply_lit("M2 err=usage");
}
