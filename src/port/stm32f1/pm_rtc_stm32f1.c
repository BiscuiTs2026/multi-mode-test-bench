/*
 * pm_rtc_stm32f1.c - F1 RTC backend: LSE 32.768 kHz divided to 1 Hz, 32-bit
 * seconds counter in the backup domain. Register-level on purpose: the HAL
 * RTC module is not vendored, and the model only needs open/get/set.
 */
#include "pm_rtc.h"
#include "stm32f1xx_hal.h"

#define PM_F1_RTC_COUNT     1u
#define PM_F1_RTC_PRESCALER 32767u

static pm_err_t rtc_wait_rtoff(void)
{
    uint32_t spin = 0x100000u;

    while ((RTC->CRL & RTC_CRL_RTOFF) == 0u) {
        if (--spin == 0u) {
            return PM_ERR_TIMEOUT;
        }
    }
    return PM_OK;
}

static pm_err_t f1_rtc_open(void *ctx, pm_rtc_t *r, const pm_rtc_cfg_t *cfg,
                            bool *was_running)
{
    uint32_t bdcr;
    uint32_t spin;
    pm_err_t rc;

    PM_UNUSED(ctx);
    if ((r == NULL) || (cfg == NULL) || (was_running == NULL)) {
        return PM_ERR_NULL;
    }
    if (cfg->hw_id >= PM_F1_RTC_COUNT) {
        return PM_ERR_RANGE;
    }

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_BKP_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();

    bdcr = RCC->BDCR;
    if (((bdcr & RCC_BDCR_RTCEN) != 0u) &&
        ((bdcr & RCC_BDCR_RTCSEL) != RCC_BDCR_RTCSEL_0)) {
        return PM_ERR_CONFLICT;
    }
    *was_running = ((bdcr & RCC_BDCR_RTCEN) != 0u);

    if ((bdcr & RCC_BDCR_LSERDY) == 0u) {
        RCC->BDCR |= RCC_BDCR_LSEON;
        spin = 0x100000u;
        while (((RCC->BDCR & RCC_BDCR_LSERDY) == 0u) && (spin != 0u)) {
            spin--;
        }
        if ((RCC->BDCR & RCC_BDCR_LSERDY) == 0u) {
            return PM_ERR_IO;
        }
    }

    if (!*was_running) {
        RCC->BDCR = (RCC->BDCR & ~RCC_BDCR_RTCSEL) | RCC_BDCR_RTCSEL_0;

        rc = rtc_wait_rtoff();
        if (rc != PM_OK) {
            return rc;
        }
        RTC->CRL |= RTC_CRL_CNF;
        RTC->PRLH = 0u;
        RTC->PRLL = (uint16_t)PM_F1_RTC_PRESCALER;
        RTC->CRL &= ~RTC_CRL_CNF;
        (void)rtc_wait_rtoff();
    }

    RCC->BDCR |= RCC_BDCR_RTCEN;

    /* APB-to-RTC shadow synchronization: clear RSF, wait until the counter
     * registers are readable. Without this the first CNT read can be stale. */
    RTC->CRL &= ~RTC_CRL_RSF;
    spin = 0x100000u;
    while (((RTC->CRL & RTC_CRL_RSF) == 0u) && (spin != 0u)) {
        spin--;
    }
    if ((RTC->CRL & RTC_CRL_RSF) == 0u) {
        return PM_ERR_TIMEOUT;
    }
    return PM_OK;
}

static void f1_rtc_close(void *ctx, pm_rtc_t *r)
{
    PM_UNUSED(ctx);
    PM_UNUSED(r);
}

static pm_err_t f1_rtc_get_seconds(void *ctx, pm_rtc_t *r, uint32_t *seconds)
{
    uint32_t hi;
    uint32_t lo;
    uint32_t hi2;

    PM_UNUSED(ctx);
    if ((r == NULL) || (seconds == NULL)) {
        return PM_ERR_NULL;
    }

    do {
        hi  = RTC->CNTH;
        lo  = RTC->CNTL;
        hi2 = RTC->CNTH;
    } while (hi != hi2);

    *seconds = (hi << 16) | (lo & 0xFFFFu);
    return PM_OK;
}

static pm_err_t f1_rtc_set_seconds(void *ctx, pm_rtc_t *r, uint32_t seconds)
{
    pm_err_t rc;

    PM_UNUSED(ctx);
    if (r == NULL) {
        return PM_ERR_NULL;
    }
    if (seconds == 0u) {
        return PM_ERR_PARAM;
    }

    rc = rtc_wait_rtoff();
    if (rc != PM_OK) {
        return rc;
    }
    RTC->CRL |= RTC_CRL_CNF;
    RTC->CNTH = (uint16_t)(seconds >> 16);
    RTC->CNTL = (uint16_t)(seconds & 0xFFFFu);
    RTC->CRL &= ~RTC_CRL_CNF;
    return rtc_wait_rtoff();
}

const pm_rtc_ops_t pm_f1_rtc_ops = {
    .open        = f1_rtc_open,
    .close       = f1_rtc_close,
    .get_seconds = f1_rtc_get_seconds,
    .set_seconds = f1_rtc_set_seconds,
};
