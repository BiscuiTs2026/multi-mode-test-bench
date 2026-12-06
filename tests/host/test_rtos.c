#include <stdio.h>
#include <string.h>

#include "mode_dev.h"
#include "keypad_dev.h"
#include "env_mon_dev.h"
#include "m2_dev.h"
#include "m3_dev.h"
#include "m4_dev.h"
#include "aht20_dev.h"
#include "adc_dev.h"
#include "encoder_dev.h"
#include "track_dev.h"
#include "rgb_dev.h"
#include "pm_cmd_out.h"
#include "pm_cmd.h"
#include "pm_osal.h"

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

static uint32_t s_now;
static int s_irq_depth;
static int s_irq_max;
static pm_gpio_level_t s_keys[2];
static char s_log[4096];
static char s_reply[512];
static int s_inject_during_log;

uint32_t pm_osal_now_ms(void) { return s_now; }
pm_irq_state_t pm_osal_critical_enter(void)
{
    s_irq_depth++;
    if (s_irq_depth > s_irq_max) s_irq_max = s_irq_depth;
    return 0u;
}
void pm_osal_critical_exit(pm_irq_state_t state)
{
    (void)state;
    CHECK(s_irq_depth > 0);
    s_irq_depth--;
}

static void append(char *dst, size_t cap, const char *s)
{
    size_t used = strlen(dst);
    size_t n = strlen(s);

    if ((used + n + 1u) > cap) n = cap - used - 1u;
    memcpy(dst + used, s, n);
    dst[used + n] = '\0';
}

void pm_cmd_out_uart_write_str(const char *s)
{
    CHECK(s_irq_depth == 0); /* Dispatch and UART output are outside locks. */
    append(s_log, sizeof(s_log), s);
    if (s_inject_during_log && (strcmp(s, " pressed\r\n") == 0)) {
        s_inject_during_log = 0;
        CHECK(mode_dev_post(MODE_EVT_USER, 1234u) == 0);
    }
}
void pm_cmd_out_tx_str(cmd_port_t *c, const char *s)
{
    (void)c;
    append(s_reply, sizeof(s_reply), s);
}
void pm_cmd_out_tx_u32(cmd_port_t *c, uint32_t v)
{
    char b[16];
    char *p = pm_cmd_sput_u32(b, v);
    *p = '\0';
    pm_cmd_out_tx_str(c, b);
}

pm_err_t pm_gpio_configure(pm_gpio_pin_t pin, const pm_gpio_cfg_t *cfg)
{
    (void)pin; (void)cfg; return PM_OK;
}
pm_err_t pm_gpio_write(pm_gpio_pin_t pin, pm_gpio_level_t level)
{
    (void)pin; (void)level; return PM_OK;
}
pm_err_t pm_gpio_read(pm_gpio_pin_t pin, pm_gpio_level_t *level)
{
    *level = (pin.id < 2) ? s_keys[pin.id] : PM_GPIO_LEVEL_HIGH;
    return PM_OK;
}

int aht20_reading(int32_t *rh10, int32_t *t10)
{ *rh10 = 500; *t10 = 250; return 1; }
int adc_dev_last(uint16_t *ntc, uint16_t *pot)
{ *ntc = 1000u; *pot = 2000u; return 1; }
int32_t encoder_dev_count(void) { return 0; }
int track_dev_raw(void) { return 1; }

void env_mon_init(void) {}
void env_mon_enter(void) {}
void env_mon_exit(void) {}
void env_mon_tick(uint32_t now_ms) { (void)now_ms; }
void env_mon_refresh(void) {}
uint32_t env_mon_alarm_mask(void) { return 0u; }
int env_mon_output_on(void) { return 0; }
int env_mon_rgb_on(void) { return 0; }
uint8_t env_mon_selected(void) { return 0u; }
const char *env_mon_selected_name(void) { return "T"; }
void env_mon_select_next(void) {}
void env_mon_adjust(int32_t steps) { (void)steps; }
int env_mon_set_threshold(const char *name, uint32_t value)
{ (void)name; (void)value; return 0; }
int env_mon_get_threshold(const char *name, uint32_t *value)
{ (void)name; *value = 300u; return 0; }
int env_mon_set_selected(uint32_t value) { (void)value; return 0; }
uint32_t env_mon_threshold(uint8_t sel) { return 300u + sel; }

void m2_dev_init(void) {}
void m2_dev_enter(void) {}
void m2_dev_exit(void) {}
void m2_dev_tick(uint32_t now_ms) { (void)now_ms; }
void m2_dev_select_next(void) {}
void m2_dev_adjust(int32_t steps) { (void)steps; }
void m2_dev_action(void) {}

void m3_dev_init(void) {}
void m3_dev_enter(void) {}
void m3_dev_exit(void) {}
void m3_dev_tick(uint32_t now_ms) { (void)now_ms; }
int m3_dev_distance(int32_t *cm10) { *cm10 = 100; return 1; }

void m4_dev_init(void) {}
void m4_dev_enter(void) {}
void m4_dev_exit(void) {}
void m4_dev_tick(uint32_t now_ms) { (void)now_ms; }
void m4_dev_select_next(void) {}
void m4_dev_adjust(int32_t steps) { (void)steps; }
int m4_dev_now(pm_datetime_t *dt) { memset(dt, 0, sizeof(*dt)); return 0; }

int rgb_dev_set(uint8_t r, uint8_t g, uint8_t b)
{ (void)r; (void)g; (void)b; return 0; }

static uint32_t test_epoch(void) { return 0u; }

int main(void)
{
    static const pm_keypad_map_t map[2] = {
        { { 0u }, { 2u }, "KEY1" },
        { { 1u }, { 3u }, "KEY2" }
    };
    cmd_port_t port;
    uint32_t k1;
    uint32_t k2;
    int i;

    memset(&port, 0, sizeof(port));
    s_keys[0] = PM_GPIO_LEVEL_HIGH;
    s_keys[1] = PM_GPIO_LEVEL_HIGH;

    CHECK(mode_dev_post(MODE_EVT_USER, 0u) == -2);
    mode_dev_init(test_epoch);
    CHECK(keypad_dev_init(map, 2u) == 0);
    s_log[0] = '\0';

    s_keys[0] = PM_GPIO_LEVEL_LOW;
    keypad_dev_service(0u);
    keypad_dev_service(21u);
    keypad_dev_counts(&k1, &k2);
    CHECK((k1 == 1u) && (k2 == 0u));

    s_inject_during_log = 1;
    mode_dev_tick(22u);
    CHECK(s_inject_during_log == 0);
    CHECK(strstr(s_log, "KEY1 pressed\r\n") != NULL);
    CHECK(mode_dev_event_count() == 2u); /* key + event injected from log hook */

    s_reply[0] = '\0';
    keypad_dev_cmd(&port);
    CHECK(strcmp(s_reply, "KEYS k1=1 k2=0 last=k1\r\n") == 0);
    keypad_dev_counts(&k1, &k2);
    CHECK((k1 == 0u) && (k2 == 0u));

    s_keys[0] = PM_GPIO_LEVEL_HIGH;
    keypad_dev_service(23u);
    keypad_dev_service(44u);
    mode_dev_tick(45u);
    CHECK(strstr(s_log, "KEY1 released\r\n") != NULL);

    for (i = 0; i < 7; i++) CHECK(mode_dev_post(MODE_EVT_USER, (uint32_t)i) == 0);
    CHECK(mode_dev_post(MODE_EVT_USER, 99u) == -1);
    mode_dev_tick(50u);
    CHECK(s_irq_depth == 0);
    CHECK(s_irq_max == 1);

    printf("%d checks, %d failure(s)\n", s_checks, s_failures);
    return (s_failures == 0) ? 0 : 1;
}
