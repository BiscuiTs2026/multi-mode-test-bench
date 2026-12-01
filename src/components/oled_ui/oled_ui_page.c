/*
 * oled_ui_page.c - OLED page content staging (component layer).
 *
 * S9a move: the four page functions come from src/app/main.c unchanged except
 * for their state source. They read the panel through `o` and the live/static
 * values through `v`; no other logic was touched. S9b removes `v` again by
 * moving the job state into this component.
 */
#include "oled_ui_page.h"

#include "pm_common.h"
#include "pm_cmd.h"
#include "pm_cmd_out.h"
#include "pm_osal.h"
#include "adc_dev.h"
#include "aht20_dev.h"
#include "encoder_dev.h"
#include "env_mon_dev.h"
#include "m2_dev.h"
#include "m3_dev.h"
#include "m4_dev.h"
#include "mode_dev.h"
#include "track_dev.h"

/* Pads one staged line to exactly 21 characters, then hands it to the driver.
 * Whole-line padding is what removes ghosting: every refresh rewrites all 21
 * character cells, so a shorter value can never leave old pixels behind. */
static void stage_padded(oled_ch1116_t *o, uint8_t page, char *b, char *p)
{
    while ((size_t)(p - b) < OLED_CH1116_LINE_CHARS) {
        *p++ = ' ';
    }
    *p = '\0';
    oled_ch1116_stage_line(o, page, b);
}

/* Two decimal digits with a leading zero; used by the M4 calendar rows. */
static char *put_u32_2(char *p, uint32_t v)
{
    *p++ = (char)('0' + ((v / 10u) % 10u));
    *p++ = (char)('0' + (v % 10u));
    return p;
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

/* Status line: rewritten when a short job starts, so the panel always says
 * what the main loop is doing without touching the other three rows. */
void oled_ui_page_now_row(oled_ch1116_t *o, const oled_ui_view_t *v)
{
    char  b[OLED_CH1116_LINE_CHARS + 1u];
    char *p = pm_cmd_sput_s(b, "ST=", 3u);

    p = pm_cmd_sput_s(p, v->job, 12u);
    stage_padded(o, 3u, b, p);
}

/* Four-line dashboard, 8 pages x 8 rows. Rows 0..3 carry the live values and
 * rows 4..7 are written blank every frame:
 *   MODE=<name> UP=<s>S
 *   T=<t>C RH=<rh>%
 *   NTC=<raw> POT=<raw>
 *   AHT=OK ADC=OK E=<events>
 */
void oled_ui_page_live(oled_ch1116_t *o, const oled_ui_view_t *v)
{
    char     b[OLED_CH1116_LINE_CHARS + 1u];
    char    *p;
    uint32_t now = pm_osal_now_ms();
    uint32_t up_s = now / 1000u;
    int32_t  rh10 = 0;
    int32_t  t10  = 0;
    int      have = aht20_reading(&rh10, &t10);
    uint16_t ntc  = 0u;
    uint16_t pot  = 0u;
    int      adc_ok;
    uint8_t  mode = mode_dev_current();

    PM_UNUSED(v);
    if (up_s > 99999u) {
        up_s = 99999u;
    }

    /* Row 0: mode layer name + seconds since boot. */
    p = pm_cmd_sput_s(b, "MODE=", 5u);
    p = pm_cmd_sput_s(p, mode_dev_current_name(), 4u);
    p = pm_cmd_sput_s(p, " UP=", 4u);
    p = pm_cmd_sput_pad(p, up_s, 5u);
    *p++ = 'S';
    stage_padded(o, 0u, b, p);

    /* Row 1: M3 shows distance, M4 shows the date; other modes show AHT20
     * temperature/humidity. */
    if (mode == 3u) {
        int32_t cm10 = 0;

        p = pm_cmd_sput_s(b, "DIST=", 5u);
        if (m3_dev_distance(&cm10) != 0) {
            p = pm_cmd_sput_f1(p, cm10);
        } else {
            p = pm_cmd_sput_s(p, "---.-", 5u);
        }
        p = pm_cmd_sput_s(p, "cm", 2u);
    } else if (mode == 4u) {
        pm_datetime_t dt;

        p = pm_cmd_sput_s(b, "DATE=", 5u);
        if (m4_dev_now(&dt) != 0) {
            p = pm_cmd_sput_pad(p, dt.year, 4u);
            *p++ = '-';
            p = put_u32_2(p, dt.month);
            *p++ = '-';
            p = put_u32_2(p, dt.day);
        } else {
            p = pm_cmd_sput_s(p, "---- -- --", 10u);
        }
    } else {
        p = pm_cmd_sput_s(b, "T=", 2u);
        p = (have != 0) ? pm_cmd_sput_f1(p, t10) : pm_cmd_sput_s(p, " --.-", 5u);
        p = pm_cmd_sput_s(p, "C RH=", 5u);
        p = (have != 0) ? pm_cmd_sput_f1(p, rh10) : pm_cmd_sput_s(p, " --.-", 5u);
        *p++ = '%';
    }
    stage_padded(o, 1u, b, p);

    /* Row 2: M3 shows PB14 tracking and the encoder count, M4 shows the time
     * with weekday; other modes show the 12-bit ADC raw values. */
    if (mode == 3u) {
        int32_t trk = (int32_t)track_dev_raw();
        int32_t enc = encoder_dev_count();

        p = pm_cmd_sput_s(b, "TRK=", 4u);
        p = (trk >= 0) ? pm_cmd_sput_pad(p, (uint32_t)trk, 1u)
                       : pm_cmd_sput_s(p, "-", 1u);
        p = pm_cmd_sput_s(p, " ENC=", 5u);
        if (enc < 0) {
            *p++ = '-';
            p = pm_cmd_sput_u32(p, (uint32_t)(-enc));
        } else {
            p = pm_cmd_sput_u32(p, (uint32_t)enc);
        }
    } else if (mode == 4u) {
        static const char *const wd[7] = {
            "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"
        };
        pm_datetime_t dt;

        p = pm_cmd_sput_s(b, "TIME=", 5u);
        if (m4_dev_now(&dt) != 0) {
            p = put_u32_2(p, dt.hour);
            *p++ = ':';
            p = put_u32_2(p, dt.minute);
            *p++ = ':';
            p = put_u32_2(p, dt.second);
            *p++ = ' ';
            p = pm_cmd_sput_s(p, wd[dt.weekday % 7u], 3u);
        } else {
            p = pm_cmd_sput_s(p, "--:--:-- ---", 12u);
        }
    } else {
        adc_ok = adc_dev_last(&ntc, &pot);   // arch-allow: component accessor, not an SPL call
        p = pm_cmd_sput_s(b, "NTC=", 4u);
        p = (adc_ok != 0) ? pm_cmd_sput_pad(p, ntc, 4u)
                          : pm_cmd_sput_s(p, "----", 4u);
        p = pm_cmd_sput_s(p, " POT=", 5u);
        p = (adc_ok != 0) ? pm_cmd_sput_pad(p, pot, 4u)
                          : pm_cmd_sput_s(p, "----", 4u);
    }
    stage_padded(o, 2u, b, p);

    /* Row 3: the active mode owns it. */
    if (mode == 1u) {
        env_mon_status(b, sizeof(b));
        p = b;
        while (*p != '\0') {
            p++;
        }
    } else if (mode == 2u) {
        m2_dev_status(b, sizeof(b));
        p = b;
        while (*p != '\0') {
            p++;
        }
    } else if (mode == 3u) {
        m3_dev_status(b, sizeof(b));
        p = b;
        while (*p != '\0') {
            p++;
        }
    } else if (mode == 4u) {
        m4_dev_status(b, sizeof(b));
        p = b;
        while (*p != '\0') {
            p++;
        }
    } else {
        p = pm_cmd_sput_s(b, "AHT=", 4u);
        p = (have != 0) ? pm_cmd_sput_s(p, "OK", 2u)
                        : pm_cmd_sput_s(p, "--", 2u);
        p = pm_cmd_sput_s(p, " ADC=", 5u);
        p = (adc_ok != 0) ? pm_cmd_sput_s(p, "OK", 2u)
                          : pm_cmd_sput_s(p, "--", 2u);
        p = pm_cmd_sput_s(p, " E=", 3u);
        p = pm_cmd_sput_pad(p, mode_dev_event_count(), 3u);
    }
    stage_padded(o, 3u, b, p);

    /* Rows 4..7 are always blank; the page push writes them too. */
    b[0] = '\0';
    p = b;
    stage_padded(o, 4u, b, p);
    stage_padded(o, 5u, b, p);
    stage_padded(o, 6u, b, p);
    stage_padded(o, 7u, b, p);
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
    pm_cmd_out_tx_str(c, " screen=");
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
