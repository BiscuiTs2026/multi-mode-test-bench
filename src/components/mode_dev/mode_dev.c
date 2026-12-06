/*
 * mode_dev.c - fixed event queue, mode table and the minimal telemetry frame.
 *
 * Frame (one line, key=value, CRLF terminated):
 *   TEL seq=<n> up=<ms> mode=<id> name=<NAME> [now=<epoch>]
 *       rh10=<v> t10=<v> ntc=<v> pot=<v> ev=<count>
 *
 * rh10/t10 are tenths (456 = 45.6); ntc/pot are 12-bit raw values. A field
 * that has no sample yet is -1, so the frame stays numeric and parseable.
 */
#include "mode_dev.h"

#include "aht20_dev.h"
#include "adc_dev.h"
#include "env_mon_dev.h"
#include "m2_dev.h"
#include "m3_dev.h"
#include "m4_dev.h"
#include "encoder_dev.h"
#include "pm_cmd.h"
#include "pm_cmd_out.h"
#include "pm_osal.h"
#include "rgb_dev.h"
#include "track_dev.h"

#include <stddef.h>

#define MODE_COUNT       5u
#define MODE_EVTQ_DEPTH  8u
#define MODE_TEL_MS_DEF  1000u
#define MODE_TEL_MS_MIN  100u
#define MODE_TEL_MS_MAX  10000u
#define MODE_PARAM_DEF   0u
#define MODE_REPLY_MAX   256u

struct mode_dev {
    uint8_t  index;
    uint8_t  count;
    uint8_t  head;
    uint8_t  tail;
    uint32_t seq;
    uint32_t events;
    uint32_t dropped;
    uint32_t next_tel_ms;
    uint32_t tel_ms;
    uint32_t param;
    uint32_t (*epoch_fn)(void);
};

static mode_dev_t s_dev;
static mode_evt_t s_queue[MODE_EVTQ_DEPTH];
static char       s_reply[MODE_REPLY_MAX];

/* Fixed mode colour: IDLE blue, M1 green, M2 yellow, M3 cyan, M4 white. M1's
 * alarm may override green with red; M2 may be overridden by the RGB lab. */
static const uint8_t s_mode_rgb[MODE_COUNT][3] = {
    {   0u,   0u, 100u },
    {   0u, 100u,   0u },
    { 100u, 100u,   0u },
    {   0u, 100u, 100u },
    { 100u, 100u, 100u },
};

static uint32_t s_idle_hb;
static uint32_t s_idle_next_ms;

static char *put_s(char *p, const char *s)
{
    while (*s != '\0') {
        *p++ = *s++;
    }
    return p;
}

/* Parses " <id>" or " <id> <arg>"; the trailing field is optional. */
static int parse_event_args(const char *s, uint32_t *id, uint32_t *arg)
{
    uint32_t v = 0u;
    int digits = 0;

    while (*s == ' ') {
        s++;
    }
    while ((*s >= '0') && (*s <= '9')) {
        v = (v * 10u) + (uint32_t)(*s - '0');
        s++;
        digits++;
    }
    if (digits == 0) {
        return 0;
    }
    *id = v;

    while (*s == ' ') {
        s++;
    }
    if (*s == '\0') {
        *arg = 0u;
        return 1;
    }

    v = 0u;
    digits = 0;
    while ((*s >= '0') && (*s <= '9')) {
        v = (v * 10u) + (uint32_t)(*s - '0');
        s++;
        digits++;
    }
    if ((digits == 0) || (*s != '\0')) {
        return 0;
    }
    *arg = v;
    return 1;
}

static void log_mode(const char *what, const char *name)
{
    pm_cmd_out_uart_write_str("MODE ");
    pm_cmd_out_uart_write_str(what);
    pm_cmd_out_uart_write_str("=");
    pm_cmd_out_uart_write_str(name);
    pm_cmd_out_uart_write_str("\r\n");
}

static void log_key_event(const mode_evt_t *e)
{
    uint8_t id = (uint8_t)(e->arg & 0xFFu);

    pm_cmd_out_uart_write_str((id == 0u) ? "KEY1" : "KEY2");
    pm_cmd_out_uart_write_str(((e->arg & 0x100u) != 0u) ? " pressed\r\n"
                                                         : " released\r\n");
}

static void on_idle_enter(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    s_idle_hb = 0u;
    s_idle_next_ms = now;
    log_mode("enter", "IDLE");
}

static void on_idle_event(mode_dev_t *m, const mode_evt_t *e, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(e);
    PM_UNUSED(now);
}

static void on_idle_tick(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    if ((int32_t)(now - s_idle_next_ms) >= 0) {
        s_idle_next_ms += 500u;
        s_idle_hb++;
    }
}

static void on_idle_exit(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    log_mode("exit", "IDLE");
}

static void on_m1_enter(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    env_mon_enter();
    log_mode("enter", "M1");
}

static void on_m1_event(mode_dev_t *m, const mode_evt_t *e, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(e);
    PM_UNUSED(now);
}

static void on_m1_tick(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    env_mon_tick(now);
}

static void on_m1_exit(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    env_mon_exit();
    log_mode("exit", "M1");
}

static void on_m2_enter(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    m2_dev_enter();
    log_mode("enter", "M2");
}

static void on_m2_event(mode_dev_t *m, const mode_evt_t *e, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(e);
    PM_UNUSED(now);
}

static void on_m2_tick(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    m2_dev_tick(now);
}

static void on_m2_exit(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    m2_dev_exit();
    log_mode("exit", "M2");
}

static void on_m3_enter(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    m3_dev_enter();
    log_mode("enter", "M3");
}

static void on_m3_event(mode_dev_t *m, const mode_evt_t *e, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(e);
    PM_UNUSED(now);
}

static void on_m3_tick(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    m3_dev_tick(now);
}

static void on_m3_exit(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    m3_dev_exit();
    log_mode("exit", "M3");
}

static void on_m4_enter(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    m4_dev_enter();
    log_mode("enter", "M4");
}

static void on_m4_event(mode_dev_t *m, const mode_evt_t *e, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(e);
    PM_UNUSED(now);
}

static void on_m4_tick(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    m4_dev_tick(now);
}

static void on_m4_exit(mode_dev_t *m, uint32_t now)
{
    PM_UNUSED(m);
    PM_UNUSED(now);
    m4_dev_exit();
    log_mode("exit", "M4");
}

static const mode_ops_t s_modes[MODE_COUNT] = {
    { "IDLE", on_idle_enter, on_idle_event, on_idle_tick, on_idle_exit },
    { "M1",   on_m1_enter,   on_m1_event,   on_m1_tick,   on_m1_exit   },
    { "M2",   on_m2_enter,   on_m2_event,   on_m2_tick,   on_m2_exit   },
    { "M3",   on_m3_enter,   on_m3_event,   on_m3_tick,   on_m3_exit   },
    { "M4",   on_m4_enter,   on_m4_event,   on_m4_tick,   on_m4_exit   },
};

static void mode_enter(uint8_t index, uint32_t now_ms)
{
    s_dev.index = index;
    if (s_modes[index].on_enter != NULL) {
        s_modes[index].on_enter(&s_dev, now_ms);
    }
    (void)rgb_dev_set(s_mode_rgb[index][0], s_mode_rgb[index][1],
                      s_mode_rgb[index][2]);
    if (index == 1u) {
        /* Re-apply an active alarm after the mode colour, so red wins. */
        env_mon_tick(now_ms);
    }
}

static void mode_exit(uint8_t index, uint32_t now_ms)
{
    if (s_modes[index].on_exit != NULL) {
        s_modes[index].on_exit(&s_dev, now_ms);
    }
}

static void mode_switch(uint8_t index, uint32_t now_ms)
{
    if (index == s_dev.index) {
        return;
    }
    mode_exit(s_dev.index, now_ms);
    mode_enter(index, now_ms);
}

static void mode_next(uint32_t now_ms)
{
    mode_switch((uint8_t)((s_dev.index + 1u) % s_dev.count), now_ms);
}

/* Keys and the encoder are mode-agnostic: they enter through the same queue as
 * MODE/SET/EVENT, but are consumed here so no business mode has to repeat the
 * navigation rules. KEY1 always changes mode; KEY2/rotation follow the active
 * mode (M1 thresholds, M2 actuators, M4 hour/minute); the encoder push switches
 * mode except inside M2, where it performs the selected actuator action. */
static int handle_control(const mode_evt_t *e, uint32_t now_ms)
{
    if (e->id == MODE_EVT_KEY) {
        uint8_t id = (uint8_t)(e->arg & 0xFFu);
        uint8_t pressed = ((e->arg & 0x100u) != 0u) ? 1u : 0u;

        if (pressed == 0u) {
            return 1;
        }
        if (id == 0u) {
            mode_next(now_ms);
        } else if (id == 1u) {
            if (s_dev.index == 1u) {
                env_mon_select_next();
            } else if (s_dev.index == 2u) {
                m2_dev_select_next();
            } else if (s_dev.index == 4u) {
                m4_dev_select_next();
            }
        }
        return 1;
    }
    if (e->id == MODE_EVT_ENC_BTN) {
        if ((e->arg & 1u) != 0u) {
            if (s_dev.index == 2u) {
                m2_dev_action();
            } else {
                mode_next(now_ms);
            }
        }
        return 1;
    }
    if (e->id == MODE_EVT_ENC) {
        if (s_dev.index == 1u) {
            env_mon_adjust((int32_t)e->arg);
        } else if (s_dev.index == 2u) {
            m2_dev_adjust((int32_t)e->arg);
        } else if (s_dev.index == 4u) {
            m4_dev_adjust((int32_t)e->arg);
        }
        return 1;
    }
    return 0;
}

static void dispatch(const mode_evt_t *e, uint32_t now_ms)
{
    const mode_ops_t *op;

    s_dev.events++;
    if (e->id == MODE_EVT_KEY) {
        log_key_event(e); /* Worker is the only UART writer. */
    }
    if (handle_control(e, now_ms) != 0) {
        return;
    }
    op = &s_modes[s_dev.index];
    if (op->on_event != NULL) {
        op->on_event(&s_dev, e, now_ms);
    }
}

static char *put_i32(char *p, int32_t v)
{
    if (v < 0) {
        *p++ = '-';
        return pm_cmd_sput_u32(p, (uint32_t)(-v));
    }
    return pm_cmd_sput_u32(p, (uint32_t)v);
}

/* Parses "<name> <u32>" into a short name and a value. Returns 1 on success. */
static int parse_name_value(const char *s, char *name, size_t cap, uint32_t *v)
{
    size_t n = 0u;

    while (*s == ' ') {
        s++;
    }
    while ((*s != '\0') && (*s != ' ') && (n + 1u < cap)) {
        name[n] = *s++;
        n++;
    }
    name[n] = '\0';
    if (n == 0u) {
        return 0;
    }
    while (*s == ' ') {
        s++;
    }
    return pm_cmd_parse_u32(s, v);
}

static void tel_emit(uint32_t now_ms)
{
    char *p = s_reply;
    int32_t  rh10 = 0;
    int32_t  t10 = 0;
    int      aht = aht20_reading(&rh10, &t10);
    uint16_t ntc = 0u;
    uint16_t pot = 0u;
    int      adc = adc_dev_last(&ntc, &pot);   // arch-allow: component accessor, not an SPL call

    p = put_s(p, "TEL seq=");
    p = pm_cmd_sput_u32(p, ++s_dev.seq);
    p = put_s(p, " up=");
    p = pm_cmd_sput_u32(p, now_ms);
    p = put_s(p, " mode=");
    p = pm_cmd_sput_u32(p, s_dev.index);
    p = put_s(p, " name=");
    p = put_s(p, s_modes[s_dev.index].name);
    if (s_dev.epoch_fn != NULL) {
        p = put_s(p, " now=");
        p = pm_cmd_sput_u32(p, s_dev.epoch_fn());
    }
    p = put_s(p, " rh10=");
    p = (aht != 0) ? put_i32(p, rh10) : put_i32(p, -1);
    p = put_s(p, " t10=");
    p = (aht != 0) ? put_i32(p, t10) : put_i32(p, -1);
    p = put_s(p, " ntc=");
    p = (adc != 0) ? put_i32(p, (int32_t)ntc) : put_i32(p, -1);
    p = put_s(p, " pot=");
    p = (adc != 0) ? put_i32(p, (int32_t)pot) : put_i32(p, -1);
    p = put_s(p, " ev=");
    p = pm_cmd_sput_u32(p, s_dev.events);
    p = put_s(p, " alm=");
    p = pm_cmd_sput_u32(p, env_mon_alarm_mask());
    p = put_s(p, " out=");
    p = pm_cmd_sput_u32(p, (uint32_t)env_mon_output_on());
    p = put_s(p, " rgb=");
    p = pm_cmd_sput_u32(p, (uint32_t)env_mon_rgb_on());
    p = put_s(p, " sel=");
    p = put_s(p, env_mon_selected_name());
    p = put_s(p, " thr_t=");
    p = pm_cmd_sput_u32(p, env_mon_threshold(ENV_MON_SEL_TEMP));
    p = put_s(p, " thr_rh=");
    p = pm_cmd_sput_u32(p, env_mon_threshold(ENV_MON_SEL_RH));
    p = put_s(p, " thr_ntc=");
    p = pm_cmd_sput_u32(p, env_mon_threshold(ENV_MON_SEL_NTC));
    p = put_s(p, " thr_pot=");
    p = pm_cmd_sput_u32(p, env_mon_threshold(ENV_MON_SEL_POT));
    {
        int32_t cm10 = 0;
        int     trk = track_dev_raw();

        p = put_s(p, " dist=");
        p = (m3_dev_distance(&cm10) != 0) ? put_i32(p, cm10) : put_i32(p, -1);
        p = put_s(p, " trk=");
        p = put_i32(p, (int32_t)trk);
        p = put_s(p, " enc=");
        p = put_i32(p, encoder_dev_count());
    }
    p = put_s(p, "\r\n");
    *p = '\0';

    pm_cmd_out_uart_write_str(s_reply);
}

void mode_dev_init(uint32_t (*epoch_fn)(void))
{
    uint32_t now_ms = pm_osal_now_ms();

    s_dev.index = 0u;
    s_dev.count = MODE_COUNT;
    s_dev.head = 0u;
    s_dev.tail = 0u;
    s_dev.seq = 0u;
    s_dev.events = 0u;
    s_dev.dropped = 0u;
    s_dev.next_tel_ms = now_ms;
    s_dev.tel_ms = MODE_TEL_MS_DEF;
    s_dev.param = MODE_PARAM_DEF;
    s_dev.epoch_fn = epoch_fn;

    env_mon_init();
    m2_dev_init();
    m3_dev_init();
    m4_dev_init();
    mode_enter(0u, now_ms);
}

int mode_dev_post(mode_evt_id_t id, uint32_t arg)
{
    uint8_t next;
    pm_irq_state_t irq = pm_osal_critical_enter();

    if (s_dev.count == 0u) {
        pm_osal_critical_exit(irq);
        return -2;
    }
    next = (uint8_t)((s_dev.head + 1u) % MODE_EVTQ_DEPTH);
    if (next == s_dev.tail) {
        s_dev.dropped++;
        pm_osal_critical_exit(irq);
        return -1;
    }
    s_queue[s_dev.head].id = id;
    s_queue[s_dev.head].arg = arg;
    s_dev.head = next;
    pm_osal_critical_exit(irq);
    return 0;
}

void mode_dev_tick(uint32_t now_ms)
{
    if (s_dev.count == 0u) {
        return;
    }

    for (;;) {
        mode_evt_t e;
        pm_irq_state_t irq = pm_osal_critical_enter();

        if (s_dev.tail == s_dev.head) {
            pm_osal_critical_exit(irq);
            break;
        }
        e = s_queue[s_dev.tail];
        s_dev.tail = (uint8_t)((s_dev.tail + 1u) % MODE_EVTQ_DEPTH);
        pm_osal_critical_exit(irq);
        dispatch(&e, now_ms);
    }

    if (s_modes[s_dev.index].tick != NULL) {
        s_modes[s_dev.index].tick(&s_dev, now_ms);
    }

    /* Signed difference: `next_tel_ms` is in the future, so a plain unsigned
     * compare would wrap and emit on every loop iteration. */
    if ((int32_t)(now_ms - s_dev.next_tel_ms) >= 0) {
        s_dev.next_tel_ms = now_ms + s_dev.tel_ms;
        tel_emit(now_ms);
    }
}

const char *mode_dev_cmd(const char *line)
{
    const char *rest = NULL;
    uint32_t v = 0u;
    uint32_t arg = 0u;
    char *p;

    if (line == NULL) {
        return NULL;
    }

    if (pm_cmd_ci_equal(line, "MODE")) {
        p = s_reply;
        p = put_s(p, "MODE n=");
        p = pm_cmd_sput_u32(p, s_dev.index);
        p = put_s(p, " name=");
        p = put_s(p, s_modes[s_dev.index].name);
        p = put_s(p, "\r\n");
        *p = '\0';
        return s_reply;
    }
    if (pm_cmd_ci_starts(line, "MODE ", &rest)) {
        if (!pm_cmd_parse_u32(rest, &v) || (v >= MODE_COUNT)) {
            return "MODE err=range\r\n";
        }
        (void)mode_dev_post(MODE_EVT_CMD, MODE_CMD_ARG(MODE_CMD_MODE, v));
        mode_switch((uint8_t)v, pm_osal_now_ms());
        return "MODE ok\r\n";
    }
    if (pm_cmd_ci_starts(line, "SET ", &rest)) {
        char     name[8];
        uint32_t val = 0u;
        int      rc;

        if (!parse_name_value(rest, name, sizeof(name), &val)) {
            return "SET err=usage\r\n";
        }
        if (pm_cmd_ci_equal(name, "tel")) {
            if ((val < MODE_TEL_MS_MIN) || (val > MODE_TEL_MS_MAX)) {
                return "SET err=range tel=100..10000\r\n";
            }
            s_dev.tel_ms = val;
            s_dev.next_tel_ms = pm_osal_now_ms();
        } else if (pm_cmd_ci_equal(name, "thr")) {
            if (env_mon_set_selected(val) != 0) {
                return "SET err=range\r\n";
            }
            s_dev.param = val;
        } else if ((pm_cmd_ci_equal(name, "temp") != 0) ||
                   (pm_cmd_ci_equal(name, "rh") != 0) ||
                   (pm_cmd_ci_equal(name, "ntc") != 0) ||
                   (pm_cmd_ci_equal(name, "pot") != 0)) {
            rc = env_mon_set_threshold(name, val);
            if (rc == -2) {
                return "SET err=name\r\n";
            }
            if (rc != 0) {
                return "SET err=range\r\n";
            }
        } else if (pm_cmd_ci_equal(name, "mode")) {
            if (val >= MODE_COUNT) {
                return "SET err=range mode=0..4\r\n";
            }
            mode_switch((uint8_t)val, pm_osal_now_ms());
        } else {
            return "SET err=name\r\n";
        }
        (void)mode_dev_post(MODE_EVT_CMD, MODE_CMD_ARG(MODE_CMD_SET, val));
        p = s_reply;
        p = put_s(p, "SET ok ");
        p = put_s(p, name);
        p = put_s(p, "=");
        p = pm_cmd_sput_u32(p, val);
        p = put_s(p, "\r\n");
        *p = '\0';
        return s_reply;
    }
    if (pm_cmd_ci_equal(line, "GET")) {
        p = s_reply;
        p = put_s(p, "GET tel=");
        p = pm_cmd_sput_u32(p, s_dev.tel_ms);
        p = put_s(p, " mode=");
        p = pm_cmd_sput_u32(p, s_dev.index);
        p = put_s(p, " name=");
        p = put_s(p, s_modes[s_dev.index].name);
        p = put_s(p, " up=");
        p = pm_cmd_sput_u32(p, pm_osal_now_ms());
        p = put_s(p, " ev=");
        p = pm_cmd_sput_u32(p, s_dev.events);
        p = put_s(p, " sel=");
        p = put_s(p, env_mon_selected_name());
        p = put_s(p, " thr=");
        p = pm_cmd_sput_u32(p, env_mon_threshold(env_mon_selected()));
        p = put_s(p, " temp=");
        p = pm_cmd_sput_u32(p, env_mon_threshold(ENV_MON_SEL_TEMP));
        p = put_s(p, " rh=");
        p = pm_cmd_sput_u32(p, env_mon_threshold(ENV_MON_SEL_RH));
        p = put_s(p, " ntc=");
        p = pm_cmd_sput_u32(p, env_mon_threshold(ENV_MON_SEL_NTC));
        p = put_s(p, " pot=");
        p = pm_cmd_sput_u32(p, env_mon_threshold(ENV_MON_SEL_POT));
        p = put_s(p, " alm=");
        p = pm_cmd_sput_u32(p, env_mon_alarm_mask());
        p = put_s(p, " out=");
        p = pm_cmd_sput_u32(p, (uint32_t)env_mon_output_on());
        p = put_s(p, "\r\n");
        *p = '\0';
        (void)mode_dev_post(MODE_EVT_CMD, MODE_CMD_ARG(MODE_CMD_GET, 0u));
        return s_reply;
    }
    if (pm_cmd_ci_starts(line, "GET ", &rest)) {
        while (*rest == ' ') {
            rest++;
        }
        if (pm_cmd_ci_equal(rest, "tel")) {
            v = s_dev.tel_ms;
        } else if ((pm_cmd_ci_equal(rest, "thr")) ||
                   (pm_cmd_ci_equal(rest, "temp")) ||
                   (pm_cmd_ci_equal(rest, "rh")) ||
                   (pm_cmd_ci_equal(rest, "ntc")) ||
                   (pm_cmd_ci_equal(rest, "pot"))) {
            if (env_mon_get_threshold(rest, &v) != 0) {
                v = env_mon_threshold(env_mon_selected());
            }
        } else if (pm_cmd_ci_equal(rest, "mode")) {
            v = s_dev.index;
        } else if (pm_cmd_ci_equal(rest, "sel")) {
            v = env_mon_selected();
        } else if (pm_cmd_ci_equal(rest, "alm")) {
            v = env_mon_alarm_mask();
        } else if (pm_cmd_ci_equal(rest, "out")) {
            v = (uint32_t)env_mon_output_on();
        } else if (pm_cmd_ci_equal(rest, "up")) {
            v = pm_osal_now_ms();
        } else {
            return "GET err=name\r\n";
        }
        (void)mode_dev_post(MODE_EVT_CMD, MODE_CMD_ARG(MODE_CMD_GET, 0u));
        p = s_reply;
        p = put_s(p, "GET ");
        p = put_s(p, rest);
        p = put_s(p, "=");
        p = pm_cmd_sput_u32(p, v);
        p = put_s(p, "\r\n");
        *p = '\0';
        return s_reply;
    }
    if (pm_cmd_ci_equal(line, "TEL")) {
        tel_emit(pm_osal_now_ms());
        return "TEL sent=1\r\n";
    }
    if (pm_cmd_ci_starts(line, "EVENT ", &rest)) {
        if (!parse_event_args(rest, &v, &arg)) {
            return "EVENT err=arg\r\n";
        }
        if (mode_dev_post((mode_evt_id_t)v, arg) != 0) {
            return "EVENT err=queue\r\n";
        }
        return "EVENT ok\r\n";
    }
    return NULL;
}

uint8_t mode_dev_current(void)
{
    return s_dev.index;
}

const char *mode_dev_current_name(void)
{
    if (s_dev.count == 0u) {
        return "NONE";
    }
    return s_modes[s_dev.index].name;
}

uint32_t mode_dev_event_count(void)
{
    return s_dev.events;
}

uint32_t mode_dev_idle_heartbeat(void)
{
    return s_idle_hb;
}
