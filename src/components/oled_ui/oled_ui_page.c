/*
 * oled_ui_page.c - OLED page content staging (component layer).
 *
 * The live dashboard uses all eight pages. Text and reverse-video ranges are
 * staged separately: dump always reports the real value while the selected
 * field alternates between reverse and normal video every 400 ms.
 */
#include "oled_ui_page.h"

#include "pm_common.h"
#include "pm_cmd.h"
#include "pm_cmd_out.h"
#include "pm_osal.h"
#include "pm_env_alarm.h"
#include "adc_dev.h"
#include "aht20_dev.h"
#include "encoder_dev.h"
#include "env_mon_dev.h"
#include "m2_dev.h"
#include "m3_dev.h"
#include "m4_dev.h"
#include "mode_dev.h"
#include "track_dev.h"

#define OLED_BLINK_HALF_MS 400u

static void stage_ex(oled_ch1116_t *o, uint8_t page, char *b, char *p,
                     uint8_t rev_first, uint8_t rev_len)
{
    while ((size_t)(p - b) < OLED_CH1116_LINE_CHARS) {
        *p++ = ' ';
    }
    *p = '\0';
    oled_ch1116_stage_line_ex(o, page, b, rev_first, rev_len);
}

static void stage(oled_ch1116_t *o, uint8_t page, char *b, char *p)
{
    stage_ex(o, page, b, p, 0u, 0u);
}

void oled_ui_page_boot(oled_ch1116_t *o, uint8_t step)
{
    char    bar[13];
    uint8_t page;
    uint8_t i;

    if (step > 9u) {
        step = 9u;
    }
    for (page = 0u; page < (uint8_t)OLED_CH1116_PAGES; page++) {
        oled_ch1116_stage_line(o, page, "");
    }
    oled_ch1116_stage_line(o, 0u, "multi-mode-test-bench");
    oled_ch1116_stage_line(o, 3u, "BOOTING");
    bar[0] = '[';
    for (i = 0u; i < 10u; i++) {
        bar[i + 1u] = (i <= step) ? '=' : '-';
    }
    bar[11] = ']';
    bar[12] = '\0';
    oled_ch1116_stage_line(o, 6u, bar);
}

static char *put_f1_width(char *p, int32_t value, uint8_t width)
{
    char   tmp[12];
    char  *end = pm_cmd_sput_f1(tmp, value);
    size_t n = (size_t)(end - tmp);
    size_t i;

    while (n < width) {
        *p++ = ' ';
        width--;
    }
    for (i = 0u; i < n; i++) {
        *p++ = tmp[i];
    }
    return p;
}

static char *put_2(char *p, uint32_t value)
{
    *p++ = (char)('0' + ((value / 10u) % 10u));
    *p++ = (char)('0' + (value % 10u));
    return p;
}

static char *put_i32(char *p, int32_t value)
{
    if (value < 0) {
        *p++ = '-';
        value = -value;
    }
    return pm_cmd_sput_u32(p, (uint32_t)value);
}

const char *oled_ui_page_mode_name(oled_ch1116_t *o, const oled_ui_view_t *v, uint32_t now)
{
    PM_UNUSED(o);

    if (v->live == 0u) {
        return "off";
    }
    if ((v->hold_until != 0u) &&
        ((int32_t)(v->hold_until - now) > 0)) {
        return "static";
    }
    return "live";
}

/* One M1 row: cursor, label, threshold, separator, current value. Numeric
 * columns stay at fixed positions; only the threshold's five cells reverse. */
static void stage_m1(oled_ch1116_t *o, uint8_t page, const char *label,
                     uint8_t selected, uint8_t reverse, uint8_t raw,
                     uint32_t threshold, int have_now, int32_t now_value)
{
    char     b[OLED_CH1116_LINE_CHARS + 1u];
    char    *p = b;
    uint8_t  rev_len = 0u;

    *p++ = (selected != 0u) ? '>' : ' ';
    p = pm_cmd_sput_s(p, label, 4u);
    while ((size_t)(p - b) < 6u) {
        *p++ = ' ';
    }
    if (raw != 0u) {
        p = pm_cmd_sput_pad(p, threshold, 5u);
    } else {
        p = put_f1_width(p, (int32_t)threshold, 5u);
    }
    p = pm_cmd_sput_s(p, " | ", 3u);
    if (have_now != 0) {
        if (raw != 0u) {
            p = pm_cmd_sput_pad(p, (uint32_t)now_value, 5u);
        } else {
            p = put_f1_width(p, now_value, 5u);
        }
    } else {
        p = pm_cmd_sput_s(p, (raw != 0u) ? " ----" : " --.-", 5u);
    }
    if ((selected != 0u) && (reverse != 0u)) {
        rev_len = 5u;
    }
    stage_ex(o, page, b, p, 6u, rev_len);
}

static void page_idle(oled_ch1116_t *o)
{
    char  b[OLED_CH1116_LINE_CHARS + 1u];
    char *p;

    p = pm_cmd_sput_s(b, "---------------------", 21u);
    stage(o, 3u, b, p);
    p = pm_cmd_sput_s(b, "HEARTBEAT     ", 14u);
    p = pm_cmd_sput_pad(p, mode_dev_idle_heartbeat(), 6u);
    stage(o, 4u, b, p);
    p = pm_cmd_sput_s(b, "EVENTS        ", 14u);
    p = pm_cmd_sput_pad(p, mode_dev_event_count(), 6u);
    stage(o, 5u, b, p);
    p = pm_cmd_sput_s(b, "KEY1       NEXT MODE", 20u);
    stage(o, 6u, b, p);
    p = pm_cmd_sput_s(b, "ENC PUSH   NEXT MODE", 20u);
    stage(o, 7u, b, p);
}

static void page_m1(oled_ch1116_t *o, uint32_t now, int have_aht,
                    int32_t t10, int32_t rh10, int have_adc,
                    uint16_t ntc, uint16_t pot)
{
    uint8_t sel = env_mon_selected();
    uint8_t reverse = (uint8_t)(((now / OLED_BLINK_HALF_MS) & 1u) == 0u);
    uint32_t mask = env_mon_alarm_mask();
    char  b[OLED_CH1116_LINE_CHARS + 1u];
    char *p;

    stage_m1(o, 3u, "TEMP", (uint8_t)(sel == ENV_MON_SEL_TEMP), reverse, 0u,
             env_mon_threshold(ENV_MON_SEL_TEMP), have_aht, t10);
    stage_m1(o, 4u, "RH", (uint8_t)(sel == ENV_MON_SEL_RH), reverse, 0u,
             env_mon_threshold(ENV_MON_SEL_RH), have_aht, rh10);
    stage_m1(o, 5u, "NTC", (uint8_t)(sel == ENV_MON_SEL_NTC), reverse, 1u,
             env_mon_threshold(ENV_MON_SEL_NTC), have_adc, (int32_t)ntc);
    stage_m1(o, 6u, "POT", (uint8_t)(sel == ENV_MON_SEL_POT), reverse, 1u,
             env_mon_threshold(ENV_MON_SEL_POT), have_adc, (int32_t)pot);

    p = pm_cmd_sput_s(b, (mask != 0u) ? "ALARM " : "NORMAL ", (mask != 0u) ? 6u : 7u);
    if (mask != 0u) {
        if ((mask & PM_ENV_ALARM_TEMP) != 0u) p = pm_cmd_sput_s(p, "T ", 2u);
        if ((mask & PM_ENV_ALARM_RH) != 0u) p = pm_cmd_sput_s(p, "RH ", 3u);
        if ((mask & PM_ENV_ALARM_NTC) != 0u) p = pm_cmd_sput_s(p, "N ", 2u);
        if ((mask & PM_ENV_ALARM_POT) != 0u) p = pm_cmd_sput_s(p, "P ", 2u);
    } else {
        p = pm_cmd_sput_s(p, "SET|NOW ", 8u);
    }
    p = pm_cmd_sput_s(p, "RLY=", 4u);
    p = pm_cmd_sput_s(p, (env_mon_output_on() != 0) ? "1" : "0", 1u);
    stage(o, 7u, b, p);
}

static void stage_m2(oled_ch1116_t *o, uint8_t page, const char *label,
                     uint8_t selected, uint8_t reverse,
                     const m2_dev_snapshot_t *snap)
{
    char    b[OLED_CH1116_LINE_CHARS + 1u];
    char   *p = b;
    uint8_t rev_len = 0u;
    uint8_t index = (uint8_t)(page - 3u);

    *p++ = (selected != 0u) ? '>' : ' ';
    p = pm_cmd_sput_s(p, label, 6u);
    while ((size_t)(p - b) < 8u) {
        *p++ = ' ';
    }
    if (index == 0u) {
        p = put_f1_width(p, snap->servo_deg10, 5u);
        p = pm_cmd_sput_s(p, " deg", 4u);
    } else if (index == 1u) {
        p = pm_cmd_sput_s(p, (snap->motor_dir > 0) ? "FWD " :
                             ((snap->motor_dir < 0) ? "REV " : "STOP"), 4u);
        p = pm_cmd_sput_pad(p, snap->motor_duty, 4u);
        *p++ = '%';
    } else if (index == 2u) {
        p = pm_cmd_sput_pad(p, snap->r, 3u);
        *p++ = ',';
        p = pm_cmd_sput_pad(p, snap->g, 3u);
        *p++ = ',';
        p = pm_cmd_sput_pad(p, snap->b, 3u);
    } else if (index == 3u) {
        p = pm_cmd_sput_s(p, (snap->relay_on != 0) ? "ON" : "OFF", 3u);
    } else {
        p = pm_cmd_sput_s(p, (snap->beep_on != 0) ? "BEEP" : "READY", 5u);
    }
    if ((selected != 0u) && (reverse != 0u)) {
        rev_len = (uint8_t)(p - b - 8u);
    }
    stage_ex(o, page, b, p, 8u, rev_len);
}

static void page_m2(oled_ch1116_t *o, uint32_t now)
{
    static const char *const labels[5] = { "SERVO", "MOTOR", "RGB", "RELAY", "BUZZER" };
    m2_dev_snapshot_t snap;
    uint8_t reverse = (uint8_t)(((now / OLED_BLINK_HALF_MS) & 1u) == 0u);
    uint8_t i;

    m2_dev_snapshot(&snap);
    for (i = 0u; i < 5u; i++) {
        stage_m2(o, (uint8_t)(i + 3u), labels[i],
                 (uint8_t)(snap.selected == i), reverse, &snap);
    }
}

static void page_m3(oled_ch1116_t *o)
{
    int32_t cm10 = 0;
    int32_t enc = encoder_dev_count();
    int trk = track_dev_raw();
    char  b[OLED_CH1116_LINE_CHARS + 1u];
    char *p;

    p = pm_cmd_sput_s(b, "DISTANCE   ", 11u);
    if (m3_dev_distance(&cm10) != 0) {
        p = put_f1_width(p, cm10, 6u);
    } else {
        p = pm_cmd_sput_s(p, "  ---.-", 7u);
    }
    p = pm_cmd_sput_s(p, " cm", 3u);
    stage(o, 3u, b, p);
    p = pm_cmd_sput_s(b, "TRACK      ", 11u);
    p = pm_cmd_sput_s(p, (trk < 0) ? "--" : ((trk != 0) ? "HIGH" : "LOW"), 4u);
    stage(o, 4u, b, p);
    p = pm_cmd_sput_s(b, "ENCODER    ", 11u);
    p = put_i32(p, enc);
    stage(o, 5u, b, p);
    p = pm_cmd_sput_s(b, "---------------------", 21u);
    stage(o, 6u, b, p);
    p = pm_cmd_sput_s(b, "LIVE SENSING   500 ms", 21u);
    stage(o, 7u, b, p);
}

static void page_m4(oled_ch1116_t *o, uint32_t now)
{
    pm_datetime_t dt;
    uint8_t sel = m4_dev_selected();
    uint8_t reverse = (uint8_t)(((now / OLED_BLINK_HALF_MS) & 1u) == 0u);
    char  b[OLED_CH1116_LINE_CHARS + 1u];
    char *p;
    uint8_t first = 0u;
    uint8_t len = 0u;

    if (m4_dev_now(&dt) == 0) {
        p = pm_cmd_sput_s(b, "RTC         NOT READY", 21u);
        stage(o, 3u, b, p);
        p = pm_cmd_sput_s(b, "TIME       --:--:--", 19u);
        stage(o, 4u, b, p);
        p = pm_cmd_sput_s(b, "CHECK LSE / RTC", 15u);
        stage(o, 5u, b, p);
    } else {
        static const char *const wd[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };

        p = pm_cmd_sput_s(b, "DATE     ", 9u);
        p = pm_cmd_sput_pad(p, dt.year, 4u);
        *p++ = '-';
        p = put_2(p, dt.month);
        *p++ = '-';
        p = put_2(p, dt.day);
        stage(o, 3u, b, p);

        p = pm_cmd_sput_s(b, "TIME     ", 9u);
        first = 9u;
        p = put_2(p, dt.hour);
        *p++ = ':';
        if (sel != 0u) first = 12u;
        p = put_2(p, dt.minute);
        *p++ = ':';
        p = put_2(p, dt.second);
        if (reverse != 0u) len = 2u;
        stage_ex(o, 4u, b, p, first, len);

        p = pm_cmd_sput_s(b, "WEEK     ", 9u);
        p = pm_cmd_sput_s(p, wd[dt.weekday % 7u], 3u);
        stage(o, 5u, b, p);
    }
    p = pm_cmd_sput_s(b, "KEY2 SEL   ENC SET", 18u);
    stage(o, 6u, b, p);
    p = pm_cmd_sput_s(b, "EDIT     ", 9u);
    p = pm_cmd_sput_s(p, (sel == 0u) ? "HOUR" : "MINUTE", 6u);
    stage(o, 7u, b, p);
}

void oled_ui_page_live(oled_ch1116_t *o, const oled_ui_view_t *v)
{
    char     b[OLED_CH1116_LINE_CHARS + 1u];
    char    *p;
    uint32_t now = pm_osal_now_ms();
    uint32_t up_s = now / 1000u;
    int32_t  rh10 = 0;
    int32_t  t10  = 0;
    int      have_aht = aht20_reading(&rh10, &t10);
    uint16_t ntc  = 0u;
    uint16_t pot  = 0u;
    int      have_adc;
    uint8_t  mode = mode_dev_current();

    PM_UNUSED(v);
    if (up_s > 99999u) up_s = 99999u;

    p = pm_cmd_sput_s(b, "MODE ", 5u);
    p = pm_cmd_sput_s(p, mode_dev_current_name(), 4u);
    p = pm_cmd_sput_s(p, "   UP ", 6u);
    p = pm_cmd_sput_pad(p, up_s, 5u);
    *p++ = 's';
    stage(o, 0u, b, p);

    p = pm_cmd_sput_s(b, "T ", 2u);
    p = (have_aht != 0) ? put_f1_width(p, t10, 5u) : pm_cmd_sput_s(p, " --.-", 5u);
    p = pm_cmd_sput_s(p, " C   RH ", 8u);
    p = (have_aht != 0) ? put_f1_width(p, rh10, 5u) : pm_cmd_sput_s(p, " --.-", 5u);
    *p++ = '%';
    stage(o, 1u, b, p);

    have_adc = adc_dev_last(&ntc, &pot);   // arch-allow: component accessor, not an SPL call
    p = pm_cmd_sput_s(b, "NTC ", 4u);
    p = (have_adc != 0) ? pm_cmd_sput_pad(p, ntc, 4u) : pm_cmd_sput_s(p, "----", 4u);
    p = pm_cmd_sput_s(p, "   POT ", 7u);
    p = (have_adc != 0) ? pm_cmd_sput_pad(p, pot, 4u) : pm_cmd_sput_s(p, "----", 4u);
    stage(o, 2u, b, p);

    if (mode == 1u) {
        page_m1(o, now, have_aht, t10, rh10, have_adc, ntc, pot);
    } else if (mode == 2u) {
        page_m2(o, now);
    } else if (mode == 3u) {
        page_m3(o);
    } else if (mode == 4u) {
        page_m4(o, now);
    } else {
        page_idle(o);
    }
}

void oled_ui_page_dump(cmd_port_t *c, oled_ch1116_t *o, const oled_ui_view_t *v,
                       const char *screen, int with_lines)
{
    uint32_t now = pm_osal_now_ms();
    uint8_t  pg;

    pm_cmd_out_tx_str(c, "OLED dump mode=");
    pm_cmd_out_tx_str(c, oled_ui_page_mode_name(o, v, now));
    if ((v->live != 0u) && (v->hold_until != 0u) &&
        ((int32_t)(v->hold_until - now) > 0)) {
        pm_cmd_out_tx_str(c, " left=");
        pm_cmd_out_tx_u32(c, ((v->hold_until - now) + 999u) / 1000u);
        pm_cmd_out_tx_str(c, "s");
    }
    pm_cmd_out_tx_str(c, "\r\n");
    pm_cmd_out_tx_str(c, "screen=");
    pm_cmd_out_tx_str(c, screen);
    pm_cmd_out_tx_str(c, "\r\n");
    if (with_lines != 0) {
        for (pg = 0u; pg < (uint8_t)OLED_CH1116_PAGES; pg++) {
            pm_cmd_out_tx_str(c, "OLED L");
            pm_cmd_out_tx_u32(c, pg);
            pm_cmd_out_tx_str(c, "=");
            pm_cmd_out_tx_str(c, o->line[pg]);
            pm_cmd_out_tx_str(c, "\r\n");
        }
    }
}
