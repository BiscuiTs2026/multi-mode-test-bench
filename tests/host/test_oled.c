#include <stdio.h>
#include <string.h>

#include "oled_ch1116.h"
#include "oled_ui_page.h"
#include "adc_dev.h"
#include "aht20_dev.h"
#include "encoder_dev.h"
#include "env_mon_dev.h"
#include "m2_dev.h"
#include "m3_dev.h"
#include "m4_dev.h"
#include "mode_dev.h"
#include "track_dev.h"

void host_time_advance(uint32_t ms);
void host_time_reset(void);

static int s_checks;
static int s_failures;

#define CHECK(cond)                                                          \
    do {                                                                     \
        s_checks++;                                                          \
        if (!(cond)) {                                                       \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);           \
            s_failures++;                                                    \
        }                                                                    \
    } while (0)

/* Controllable component state used by the real page renderer. */
static uint8_t s_mode;
static uint8_t s_have_aht;
static uint8_t s_have_adc;
static uint8_t s_env_sel;
static uint8_t s_m2_sel;
static uint8_t s_m4_sel;
static uint8_t s_rtc_ok;

int aht20_reading(int32_t *rh10, int32_t *t10)
{
    *rh10 = 518;
    *t10 = 210;
    return s_have_aht;
}

int adc_dev_last(uint16_t *ntc, uint16_t *pot)
{
    *ntc = 2274u;
    *pot = 2451u;
    return s_have_adc;
}

uint8_t mode_dev_current(void) { return s_mode; }
const char *mode_dev_current_name(void)
{
    static const char *const names[5] = { "IDLE", "M1", "M2", "M3", "M4" };
    return names[s_mode % 5u];
}
uint32_t mode_dev_idle_heartbeat(void) { return 42u; }
uint32_t mode_dev_event_count(void) { return 7u; }

uint8_t env_mon_selected(void) { return s_env_sel; }
uint32_t env_mon_threshold(uint8_t sel)
{
    static const uint32_t values[4] = { 300u, 700u, 3500u, 4000u };
    return values[sel & 3u];
}
uint32_t env_mon_alarm_mask(void) { return 0u; }
int env_mon_output_on(void) { return 0; }

void m2_dev_snapshot(m2_dev_snapshot_t *snap)
{
    memset(snap, 0, sizeof(*snap));
    snap->selected = s_m2_sel;
    snap->servo_deg10 = 900;
    snap->motor_dir = 1;
    snap->motor_duty = 50u;
    snap->r = 100u;
    snap->g = 20u;
    snap->b = 0u;
    snap->relay_on = 0;
    snap->beep_on = 0;
}

int m3_dev_distance(int32_t *cm10) { *cm10 = 987; return 1; }
int32_t encoder_dev_count(void) { return 12; }
int track_dev_raw(void) { return 1; }

int m4_dev_now(pm_datetime_t *dt)
{
    dt->year = 2026u;
    dt->month = 12u;
    dt->day = 5u;
    dt->hour = 9u;
    dt->minute = 8u;
    dt->second = 7u;
    dt->weekday = 5u;
    return s_rtc_ok;
}
uint8_t m4_dev_selected(void) { return s_m4_sel; }

static uint8_t s_normal[OLED_CH1116_WIDTH];
static uint8_t s_reverse[OLED_CH1116_WIDTH];
static uint8_t s_data_calls;
static uint8_t s_cmd_calls;
static uint8_t s_last_cmd[32];
static uint16_t s_last_cmd_len;
static int s_fail_next;
static int s_init_applied;

static int capture_bus(void *ctx, uint8_t control, const uint8_t *data, uint16_t len)
{
    uint8_t *capture = (uint8_t *)ctx;

    if (control == OLED_CH1116_CTRL_CMD) {
        s_cmd_calls++;
        if (len <= sizeof(s_last_cmd)) {
            memcpy(s_last_cmd, data, len);
            s_last_cmd_len = len;
        }
    }
    if (s_fail_next != 0) {
        s_fail_next = 0;
        return -1;
    }
    if ((control == OLED_CH1116_CTRL_CMD) && (len == 26u) &&
        (data[0] == 0xAEu) && (data[25] == 0xAFu)) {
        s_init_applied = 1;
    } else if (control == OLED_CH1116_CTRL_DATA) {
        s_data_calls++;
        if ((capture != NULL) && (len == OLED_CH1116_WIDTH)) {
            memcpy(capture, data, len);
        }
    }
    return 0;
}

static void push_one(oled_ch1116_t *o, uint8_t *capture)
{
    o->ctx = capture;
    CHECK(oled_ch1116_start_text(o, 0u, 1u) == 0);
    CHECK(oled_ch1116_service(o) == 0);
    CHECK(oled_ch1116_err(o) == 0);
    CHECK(oled_ch1116_busy(o) == 0);
}

static void test_reverse_bytes(void)
{
    oled_ch1116_t o;
    uint8_t cleared[OLED_CH1116_WIDTH];
    size_t i;

    memset(&o, 0, sizeof(o));
    CHECK(oled_ch1116_init(&o, capture_bus, s_normal) == 0);
    oled_ch1116_stage_line(&o, 0u, "A=12");
    push_one(&o, s_normal);

    o.ctx = s_reverse;
    oled_ch1116_stage_line_ex(&o, 0u, "A=12", 2u, 2u);
    push_one(&o, s_reverse);
    for (i = 0u; i < OLED_CH1116_WIDTH; i++) {
        uint8_t expected = s_normal[i];
        if ((i >= 12u) && (i < 24u)) expected = (uint8_t)~expected;
        CHECK(s_reverse[i] == expected);
    }

    o.ctx = cleared;
    oled_ch1116_stage_line(&o, 0u, "A=12");
    CHECK(o.rev_len[0] == 0u);
    push_one(&o, cleared);
    CHECK(memcmp(cleared, s_normal, sizeof(cleared)) == 0);

    oled_ch1116_stage_line_ex(&o, 0u, "A=12", 20u, 5u);
    CHECK(o.rev_first[0] == 20u);
    CHECK(o.rev_len[0] == 1u);
    oled_ch1116_stage_line_ex(&o, 0u, "A=12", 21u, 5u);
    CHECK(o.rev_len[0] == 0u);
}

static void render(oled_ch1116_t *o, uint32_t now)
{
    oled_ui_view_t view;

    memset(&view, 0, sizeof(view));
    host_time_reset();
    host_time_advance(now);
    oled_ui_page_live(o, &view);
}

static void test_dashboard(void)
{
    oled_ch1116_t a;
    oled_ch1116_t b;
    uint8_t page;
    uint8_t sel;

    s_have_aht = 1u;
    s_have_adc = 1u;
    s_rtc_ok = 1u;
    s_env_sel = 0u;
    s_m2_sel = 0u;
    s_m4_sel = 0u;
    for (s_mode = 0u; s_mode < 5u; s_mode++) {
        memset(&a, 0, sizeof(a));
        render(&a, 399u);
        for (page = 0u; page < OLED_CH1116_PAGES; page++) {
            CHECK(strlen(a.line[page]) == OLED_CH1116_LINE_CHARS);
        }
    }

    s_mode = 1u;
    for (sel = 0u; sel < 4u; sel++) {
        s_env_sel = sel;
        memset(&a, 0, sizeof(a));
        render(&a, 399u);
        for (page = 3u; page < 7u; page++) {
            CHECK(a.rev_len[page] == ((page == (uint8_t)(sel + 3u)) ? 5u : 0u));
        }
        CHECK(a.line[sel + 3u][0] == '>');
    }

    s_env_sel = 0u;
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    render(&a, 399u);
    render(&b, 400u);
    CHECK(a.rev_len[3] == 5u);
    CHECK(b.rev_len[3] == 0u);
    for (page = 0u; page < OLED_CH1116_PAGES; page++) {
        CHECK(strcmp(a.line[page], b.line[page]) == 0);
    }
    render(&b, 799u);
    CHECK(b.rev_len[3] == 0u);
    render(&b, 800u);
    CHECK(b.rev_len[3] == 5u);

    s_mode = 2u;
    for (sel = 0u; sel < 5u; sel++) {
        s_m2_sel = sel;
        memset(&a, 0, sizeof(a));
        render(&a, 0u);
        for (page = 3u; page < 8u; page++) {
            if (page == (uint8_t)(sel + 3u)) {
                CHECK(a.rev_len[page] != 0u);
                CHECK(a.line[page][0] == '>');
            } else {
                CHECK(a.rev_len[page] == 0u);
            }
        }
    }

    s_mode = 4u;
    s_m4_sel = 0u;
    memset(&a, 0, sizeof(a));
    render(&a, 0u);
    CHECK(strstr(a.line[3], "2026-12-05") != NULL);
    CHECK(strstr(a.line[4], "09:08:07") != NULL);
    CHECK(a.rev_first[4] == 9u && a.rev_len[4] == 2u);
    s_m4_sel = 1u;
    render(&a, 0u);
    CHECK(a.rev_first[4] == 12u && a.rev_len[4] == 2u);

    s_have_aht = 0u;
    s_have_adc = 0u;
    s_rtc_ok = 0u;
    render(&a, 0u);
    CHECK(strstr(a.line[1], "--.-") != NULL);
    CHECK(strstr(a.line[2], "----") != NULL);
    CHECK(strstr(a.line[3], "NOT READY") != NULL);
    CHECK(a.rev_len[4] == 0u);
}

static void test_eight_page_job(void)
{
    oled_ch1116_t o;
    uint8_t page;
    uint8_t more = 1u;

    memset(&o, 0, sizeof(o));
    CHECK(oled_ch1116_init(&o, capture_bus, NULL) == 0);
    for (page = 0u; page < OLED_CH1116_PAGES; page++) {
        oled_ch1116_stage_line(&o, page, "123456789012345678901");
    }
    s_cmd_calls = 0u;
    s_data_calls = 0u;
    CHECK(oled_ch1116_start_text(&o, 0u, OLED_CH1116_PAGES) == 0);
    page = 0u;
    while ((more != 0u) && (page < 9u)) {
        more = (uint8_t)oled_ch1116_service(&o);
        page++;
    }
    CHECK(page == 8u);
    CHECK(s_cmd_calls == 8u);
    CHECK(s_data_calls == 8u);
}

static void test_reinit_after_nack(void)
{
    oled_ch1116_t o;

    memset(&o, 0, sizeof(o));
    s_init_applied = 0;
    s_fail_next = 1;
    CHECK(oled_ch1116_init(&o, capture_bus, NULL) != 0);
    CHECK(s_init_applied == 0);
    CHECK(oled_ch1116_err(&o) != 0);

    CHECK(oled_ch1116_reinit(&o) == 0);
    CHECK(s_init_applied == 1);
    CHECK(s_last_cmd_len == 26u);
    CHECK(s_last_cmd[10] == 0x20u && s_last_cmd[11] == 0x02u);
    CHECK(s_last_cmd[12] == 0xA1u && s_last_cmd[13] == 0xC8u);
    CHECK(s_last_cmd[25] == 0xAFu);
    CHECK(oled_ch1116_err(&o) == 0);
}

static void test_boot_page(void)
{
    oled_ch1116_t o;
    uint8_t step;
    uint8_t page;

    memset(&o, 0, sizeof(o));
    for (step = 0u; step < 10u; step++) {
        uint8_t bars = 0u;
        const char *p;

        oled_ui_page_boot(&o, step);
        CHECK(strcmp(o.line[0], "multi-mode-test-bench") == 0);
        CHECK(strcmp(o.line[3], "BOOTING") == 0);
        CHECK(o.line[6][0] == '[' && o.line[6][11] == ']');
        for (p = o.line[6]; *p != '\0'; p++) {
            if (*p == '=') {
                bars++;
            }
        }
        CHECK(bars == (uint8_t)(step + 1u));
        for (page = 0u; page < OLED_CH1116_PAGES; page++) {
            CHECK(o.rev_len[page] == 0u);
        }
        CHECK(o.line[1][0] == '\0' && o.line[2][0] == '\0');
        CHECK(o.line[4][0] == '\0' && o.line[5][0] == '\0');
        CHECK(o.line[7][0] == '\0');
    }
    oled_ui_page_boot(&o, 10u);
    CHECK(strstr(o.line[6], "==========") != NULL);
}

unsigned test_oled_suite(int *failures)
{
    unsigned result;

    test_reverse_bytes();
    test_dashboard();
    test_eight_page_job();
    test_reinit_after_nack();
    test_boot_page();
    *failures += s_failures;
    result = (unsigned)s_checks;
    return result;
}
