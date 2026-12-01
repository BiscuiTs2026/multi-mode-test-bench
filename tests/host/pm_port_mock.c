/*
 * pm_port_mock.c - a fully in-memory port used by the host tests.
 *
 * It proves the contract claim "the model does not need hardware": the exact
 * same pm_core sources are compiled for the host against this file.
 *
 * TX behaviour: start_tx() copies the chunk into a capture buffer and returns
 * immediately. The test decides when to call pm_uart_hw_tx_complete(), which
 * is what the real TX interrupt would do.
 */
#include "pm_port_mock.h"
#include "pm_uart.h"
#include "pm_rtc.h"
#include "pm_bkp.h"
#include <string.h>

static pm_gpio_level_t s_level[MOCK_GPIO_COUNT];
static uint8_t         s_configured[MOCK_GPIO_COUNT];

static uint8_t s_uart_open[MOCK_UART_COUNT];
static uint8_t s_tx_capture[MOCK_TX_CAPTURE_SIZE];
static size_t  s_tx_len;

/* ------------------------------------------------------------------ GPIO */

static pm_err_t mock_gpio_configure(void *ctx, pm_gpio_pin_t pin,
                                    const pm_gpio_cfg_t *cfg)
{
    (void)ctx;
    if (cfg == NULL) {
        return PM_ERR_NULL;
    }
    if (pin.id >= MOCK_GPIO_COUNT) {
        return PM_ERR_RANGE;
    }
    s_configured[pin.id] = 1u;
    s_level[pin.id] = cfg->initial_level;
    return PM_OK;
}

static pm_err_t mock_gpio_write(void *ctx, pm_gpio_pin_t pin, pm_gpio_level_t level)
{
    (void)ctx;
    if (pin.id >= MOCK_GPIO_COUNT) {
        return PM_ERR_RANGE;
    }
    s_level[pin.id] = level;
    return PM_OK;
}

static pm_err_t mock_gpio_read(void *ctx, pm_gpio_pin_t pin, pm_gpio_level_t *level)
{
    (void)ctx;
    if ((pin.id >= MOCK_GPIO_COUNT) || (level == NULL)) {
        return PM_ERR_RANGE;
    }
    *level = s_level[pin.id];
    return PM_OK;
}

static const pm_gpio_ops_t s_gpio_ops = {
    .configure = mock_gpio_configure,
    .write     = mock_gpio_write,
    .read      = mock_gpio_read,
};

/* ------------------------------------------------------------------ UART */

static pm_err_t mock_uart_open(void *ctx, pm_uart_t *u, const pm_uart_cfg_t *cfg)
{
    (void)ctx;
    (void)u;
    if (cfg->hw_id >= MOCK_UART_COUNT) {
        return PM_ERR_RANGE;
    }
    if (s_uart_open[cfg->hw_id] != 0u) {
        return PM_ERR_BUSY;
    }
    s_uart_open[cfg->hw_id] = 1u;
    return PM_OK;
}

static void mock_uart_close(void *ctx, pm_uart_t *u)
{
    (void)ctx;
    if (u->hw_id < MOCK_UART_COUNT) {
        s_uart_open[u->hw_id] = 0u;
    }
}

static pm_err_t mock_uart_start_tx(void *ctx, pm_uart_t *u,
                                   const uint8_t *data, uint16_t len)
{
    (void)ctx;
    (void)u;

    if ((data == NULL) || (len == 0u)) {
        return PM_ERR_PARAM;
    }
    if ((s_tx_len + len) > MOCK_TX_CAPTURE_SIZE) {
        return PM_ERR_NOMEM;
    }
    memcpy(&s_tx_capture[s_tx_len], data, len);
    s_tx_len += len;
    return PM_OK;
}

static void mock_uart_enable_rx(void *ctx, pm_uart_t *u)
{
    (void)ctx;
    (void)u;
}

static void mock_uart_disable_rx(void *ctx, pm_uart_t *u)
{
    (void)ctx;
    (void)u;
}

static const pm_uart_ops_t s_uart_ops = {
    .open       = mock_uart_open,
    .close      = mock_uart_close,
    .start_tx   = mock_uart_start_tx,
    .enable_rx  = mock_uart_enable_rx,
    .disable_rx = mock_uart_disable_rx,
};

/* ---------------------------------------------------------- port registry */

#if defined(MOCK_RTC_COUNT)
static uint8_t  s_rtc_open[MOCK_RTC_COUNT];
static uint8_t  s_rtc_running[MOCK_RTC_COUNT];
static uint32_t s_rtc_seconds[MOCK_RTC_COUNT];

static pm_err_t mock_rtc_open(void *ctx, pm_rtc_t *r, const pm_rtc_cfg_t *cfg,
                              bool *was_running)
{
    (void)ctx;
    (void)r;
    if ((cfg == NULL) || (was_running == NULL)) {
        return PM_ERR_NULL;
    }
    if (cfg->hw_id >= MOCK_RTC_COUNT) {
        return PM_ERR_RANGE;
    }
    s_rtc_open[cfg->hw_id] = 1u;
    *was_running = (s_rtc_running[cfg->hw_id] != 0u);
    return PM_OK;
}

static void mock_rtc_close(void *ctx, pm_rtc_t *r)
{
    (void)ctx;
    if (r != NULL) {
        s_rtc_open[r->hw_id] = 0u;
    }
}

static pm_err_t mock_rtc_get(void *ctx, pm_rtc_t *r, uint32_t *seconds)
{
    (void)ctx;
    if ((r == NULL) || (seconds == NULL)) {
        return PM_ERR_NULL;
    }
    if (r->hw_id >= MOCK_RTC_COUNT) {
        return PM_ERR_RANGE;
    }
    *seconds = s_rtc_seconds[r->hw_id];
    return PM_OK;
}

static pm_err_t mock_rtc_set(void *ctx, pm_rtc_t *r, uint32_t seconds)
{
    (void)ctx;
    if (r == NULL) {
        return PM_ERR_NULL;
    }
    if (r->hw_id >= MOCK_RTC_COUNT) {
        return PM_ERR_RANGE;
    }
    s_rtc_seconds[r->hw_id] = seconds;
    s_rtc_running[r->hw_id] = 1u;
    return PM_OK;
}

static const pm_rtc_ops_t s_rtc_ops = {
    .open        = mock_rtc_open,
    .close       = mock_rtc_close,
    .get_seconds = mock_rtc_get,
    .set_seconds = mock_rtc_set,
};

static uint8_t  s_bkp_open[MOCK_BKP_COUNT];
static uint16_t s_bkp[MOCK_BKP_COUNT][MOCK_BKP_REGS];

static pm_err_t mock_bkp_open(void *ctx, pm_bkp_t *b, const pm_bkp_cfg_t *cfg)
{
    (void)ctx;
    (void)b;
    if (cfg == NULL) {
        return PM_ERR_NULL;
    }
    if (cfg->hw_id >= MOCK_BKP_COUNT) {
        return PM_ERR_RANGE;
    }
    if ((cfg->count == 0u) || (cfg->count > MOCK_BKP_REGS)) {
        return PM_ERR_PARAM;
    }
    s_bkp_open[cfg->hw_id] = 1u;
    return PM_OK;
}

static void mock_bkp_close(void *ctx, pm_bkp_t *b)
{
    (void)ctx;
    if (b != NULL) {
        s_bkp_open[b->hw_id] = 0u;
    }
}

static pm_err_t mock_bkp_read(void *ctx, pm_bkp_t *b, uint8_t index,
                              uint16_t *value)
{
    (void)ctx;
    if ((b == NULL) || (value == NULL)) {
        return PM_ERR_NULL;
    }
    if ((b->hw_id >= MOCK_BKP_COUNT) || (index >= MOCK_BKP_REGS)) {
        return PM_ERR_RANGE;
    }
    *value = s_bkp[b->hw_id][index];
    return PM_OK;
}

static pm_err_t mock_bkp_write(void *ctx, pm_bkp_t *b, uint8_t index,
                               uint16_t value)
{
    (void)ctx;
    if (b == NULL) {
        return PM_ERR_NULL;
    }
    if ((b->hw_id >= MOCK_BKP_COUNT) || (index >= MOCK_BKP_REGS)) {
        return PM_ERR_RANGE;
    }
    s_bkp[b->hw_id][index] = value;
    return PM_OK;
}

static const pm_bkp_ops_t s_bkp_ops = {
    .open  = mock_bkp_open,
    .close = mock_bkp_close,
    .read  = mock_bkp_read,
    .write = mock_bkp_write,
};
#endif

static const pm_port_t s_port = {
    .gpio           = &s_gpio_ops,
    .gpio_ctx       = NULL,
    .gpio_pin_count = (uint16_t)MOCK_GPIO_COUNT,
    .uart           = &s_uart_ops,
    .uart_ctx       = NULL,
    .uart_count     = (uint8_t)MOCK_UART_COUNT,
#if defined(MOCK_RTC_COUNT)
    .rtc            = &s_rtc_ops,
    .rtc_ctx        = NULL,
    .rtc_count      = (uint8_t)MOCK_RTC_COUNT,
    .bkp            = &s_bkp_ops,
    .bkp_ctx        = NULL,
    .bkp_count      = (uint8_t)MOCK_BKP_COUNT,
#endif
};

const pm_port_t *pm_port_get(void)
{
    return &s_port;
}

/* ------------------------------------------------------------ test controls */

void mock_reset(void)
{
    memset(s_level, 0, sizeof(s_level));
    memset(s_configured, 0, sizeof(s_configured));
    memset(s_uart_open, 0, sizeof(s_uart_open));
    memset(s_tx_capture, 0, sizeof(s_tx_capture));
    memset(s_rtc_open, 0, sizeof(s_rtc_open));
    memset(s_rtc_running, 0, sizeof(s_rtc_running));
    memset(s_rtc_seconds, 0, sizeof(s_rtc_seconds));
    memset(s_bkp_open, 0, sizeof(s_bkp_open));
    memset(s_bkp, 0, sizeof(s_bkp));
    s_tx_len = 0u;
}

int mock_gpio_is_configured(uint16_t id)
{
    return (id < MOCK_GPIO_COUNT) ? (int)s_configured[id] : 0;
}

pm_gpio_level_t mock_gpio_level(uint16_t id)
{
    return (id < MOCK_GPIO_COUNT) ? s_level[id] : PM_GPIO_LEVEL_LOW;
}

int mock_uart_is_open(uint8_t hw_id)
{
    return (hw_id < MOCK_UART_COUNT) ? (int)s_uart_open[hw_id] : 0;
}

size_t mock_uart_tx_len(void)
{
    return s_tx_len;
}

const uint8_t *mock_uart_tx_data(void)
{
    return s_tx_capture;
}

int mock_rtc_is_open(uint8_t hw_id)
{
    return (hw_id < MOCK_RTC_COUNT) ? (int)s_rtc_open[hw_id] : 0;
}

void mock_rtc_set_running(uint8_t hw_id, int running)
{
    if (hw_id < MOCK_RTC_COUNT) {
        s_rtc_running[hw_id] = (running != 0) ? 1u : 0u;
    }
}

uint32_t mock_rtc_seconds(uint8_t hw_id)
{
    return (hw_id < MOCK_RTC_COUNT) ? s_rtc_seconds[hw_id] : 0u;
}

void mock_rtc_advance(uint8_t hw_id, uint32_t seconds)
{
    if (hw_id < MOCK_RTC_COUNT) {
        s_rtc_seconds[hw_id] += seconds;
    }
}

int mock_bkp_is_open(uint8_t hw_id)
{
    return (hw_id < MOCK_BKP_COUNT) ? (int)s_bkp_open[hw_id] : 0;
}

uint16_t mock_bkp_value(uint8_t hw_id, uint8_t index)
{
    if ((hw_id >= MOCK_BKP_COUNT) || (index >= MOCK_BKP_REGS)) {
        return 0u;
    }
    return s_bkp[hw_id][index];
}
