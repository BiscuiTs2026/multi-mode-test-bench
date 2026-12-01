/*
 * pm_pwm_tim3_stm32f1.c - three-channel RGB PWM on TIM3 CH1/CH2/CH3.
 *
 * Pins (default mapping, no AFIO remap): PA6 = CH1, PA7 = CH2, PB0 = CH3.
 * The three channels share one time base, so the first open computes PSC/ARR
 * and claims TIM3; later channels must request the same period and claim the
 * remaining compare channels. The buzzer no longer uses TIM3.
 */
#include "pm_pwm_tim3_stm32f1.h"

#include "stm32f1xx.h"

#include "pm_pwm.h"
#include "pm_pwm_math.h"
#include "pm_servo.h"
#include "pm_timer_stm32f1.h"

#define TIM3_CLK_HZ        72000000u
#define TIM3_TOL_PERMILLE  10u

typedef struct {
    uint8_t  opened_mask;   /* bit 0..2 = CH1..CH3 */
    uint8_t  permille[3];
    uint16_t psc;
    uint16_t arr;
    uint32_t freq_hz;
} tim3_state_t;

static tim3_state_t s_t3;

static uint8_t ch_of(uint8_t hw_id)
{
    return (uint8_t)(hw_id - PM_PWM_HW_RGB_R);
}

static uint8_t owner_of(uint8_t ch)
{
    static const uint8_t owners[3] = {
        PM_F1_TIMER_OWNER_TIM3_CH1,
        PM_F1_TIMER_OWNER_TIM3_CH2,
        PM_F1_TIMER_OWNER_TIM3_CH3
    };

    return owners[ch];
}

static void gpio_init(uint8_t ch)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;

    if (ch == 0u) {
        /* PA6: alternate-function push-pull 50 MHz. */
        GPIOA->CRL = (GPIOA->CRL & ~(0xFu << 24)) | (0xBu << 24);
    } else if (ch == 1u) {
        /* PA7: alternate-function push-pull 50 MHz. */
        GPIOA->CRL = (GPIOA->CRL & ~(0xFu << 28)) | (0xBu << 28);
    } else {
        /* PB0: alternate-function push-pull 50 MHz. */
        GPIOB->CRL = (GPIOB->CRL & ~0xFu) | 0xBu;
    }
}

static void channel_config(uint8_t ch, uint16_t arr, uint16_t permille)
{
    uint16_t ccr = pm_pwm_compare_count(arr, permille);

    if (ch == 0u) {
        TIM3->CCMR1 = (TIM3->CCMR1 & ~(0x7u << 4)) | (0x6u << 4);
        TIM3->CCMR1 |= (0x1u << 3);          /* OC1 preload */
        TIM3->CCR1  = ccr;
        TIM3->CCER |= TIM_CCER_CC1E;
    } else if (ch == 1u) {
        TIM3->CCMR1 = (TIM3->CCMR1 & ~(0x7u << 12)) | (0x6u << 12);
        TIM3->CCMR1 |= (0x1u << 11);         /* OC2 preload */
        TIM3->CCR2  = ccr;
        TIM3->CCER |= TIM_CCER_CC2E;
    } else {
        TIM3->CCMR2 = (TIM3->CCMR2 & ~(0x7u << 4)) | (0x6u << 4);
        TIM3->CCMR2 |= (0x1u << 3);          /* OC3 preload */
        TIM3->CCR3  = ccr;
        TIM3->CCER |= TIM_CCER_CC3E;
    }
}

static pm_err_t tim3_open(void *ctx, pm_pwm_t *p, const pm_pwm_cfg_t *cfg,
                          uint32_t *actual_hz)
{
    pm_pwm_timing_t t;
    pm_timer_claim_t claim;
    pm_err_t rc;
    uint8_t ch;

    (void)ctx;
    if ((p == NULL) || (cfg == NULL)) {
        return PM_ERR_NULL;
    }
    if ((p->hw_id < PM_PWM_HW_RGB_R) || (p->hw_id > PM_PWM_HW_RGB_B)) {
        return PM_ERR_RANGE;
    }
    ch = ch_of(p->hw_id);
    if ((s_t3.opened_mask & (uint8_t)(1u << ch)) != 0u) {
        return PM_ERR_BUSY;
    }

    rc = pm_pwm_timing_compute(TIM3_CLK_HZ, cfg->freq_hz, &t);
    if (rc != PM_OK) {
        return rc;
    }
    if (!pm_pwm_timing_matches(TIM3_CLK_HZ, t.psc, t.arr, cfg->freq_hz,
                               TIM3_TOL_PERMILLE)) {
        return PM_ERR_PARAM;
    }

    if (s_t3.opened_mask == 0u) {
        claim.hw_id    = PM_F1_TIMER_TIM3;
        claim.owner_id = owner_of(ch);
        claim.role     = PM_TIMER_ROLE_PWM;
        claim.psc      = t.psc;
        claim.arr      = t.arr;
        claim.channels = (uint8_t)(1u << ch);
        rc = pm_timer_claim(&claim);
        if (rc != PM_OK) {
            return rc;
        }

        RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
        TIM3->CR1 = 0u;
        TIM3->PSC = t.psc;
        TIM3->ARR = t.arr;
        TIM3->CNT = 0u;
        TIM3->EGR = TIM_EGR_UG;
        TIM3->SR  = 0u;
        s_t3.psc     = t.psc;
        s_t3.arr     = t.arr;
        s_t3.freq_hz = t.actual_hz;
    } else {
        if ((t.psc != s_t3.psc) || (t.arr != s_t3.arr)) {
            return PM_ERR_BUSY;     /* sibling channels share one period */
        }
        claim.hw_id    = PM_F1_TIMER_TIM3;
        claim.owner_id = owner_of(ch);
        claim.role     = PM_TIMER_ROLE_PWM;
        claim.psc      = s_t3.psc;
        claim.arr      = s_t3.arr;
        claim.channels = (uint8_t)(1u << ch);
        rc = pm_timer_claim(&claim);
        if (rc != PM_OK) {
            return rc;
        }
    }

    gpio_init(ch);
    channel_config(ch, s_t3.arr, cfg->duty_permille);
    s_t3.permille[ch] = cfg->duty_permille;
    s_t3.opened_mask |= (uint8_t)(1u << ch);
    TIM3->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;

    if (actual_hz != NULL) {
        *actual_hz = s_t3.freq_hz;
    }
    return PM_OK;
}

static void tim3_close(void *ctx, pm_pwm_t *p)
{
    uint8_t ch;

    (void)ctx;
    if ((p == NULL) || (p->hw_id < PM_PWM_HW_RGB_R) ||
        (p->hw_id > PM_PWM_HW_RGB_B)) {
        return;
    }
    ch = ch_of(p->hw_id);
    if ((s_t3.opened_mask & (uint8_t)(1u << ch)) == 0u) {
        return;
    }

    if (ch == 0u) {
        TIM3->CCR1 = 0u;
        TIM3->CCER &= ~TIM_CCER_CC1E;
    } else if (ch == 1u) {
        TIM3->CCR2 = 0u;
        TIM3->CCER &= ~TIM_CCER_CC2E;
    } else {
        TIM3->CCR3 = 0u;
        TIM3->CCER &= ~TIM_CCER_CC3E;
    }
    (void)pm_timer_release(PM_F1_TIMER_TIM3, owner_of(ch));
    s_t3.opened_mask &= (uint8_t)~(1u << ch);
    s_t3.permille[ch] = 0u;

    if (s_t3.opened_mask == 0u) {
        TIM3->CR1 &= ~TIM_CR1_CEN;
        s_t3.psc = 0u;
        s_t3.arr = 0u;
        s_t3.freq_hz = 0u;
    }
}

static pm_err_t tim3_set_freq(void *ctx, pm_pwm_t *p, uint32_t freq_hz,
                              uint32_t *actual_hz)
{
    pm_pwm_timing_t t;
    pm_err_t rc;
    uint8_t i;

    (void)ctx;
    if (p == NULL) {
        return PM_ERR_NULL;
    }
    if ((p->hw_id < PM_PWM_HW_RGB_R) || (p->hw_id > PM_PWM_HW_RGB_B)) {
        return PM_ERR_RANGE;
    }
    if (s_t3.opened_mask == 0u) {
        return PM_ERR_STATE;
    }

    rc = pm_pwm_timing_compute(TIM3_CLK_HZ, freq_hz, &t);
    if (rc != PM_OK) {
        return rc;
    }
    if (!pm_pwm_timing_matches(TIM3_CLK_HZ, t.psc, t.arr, freq_hz,
                               TIM3_TOL_PERMILLE)) {
        return PM_ERR_PARAM;
    }
    if ((t.psc == s_t3.psc) && (t.arr == s_t3.arr)) {
        if (actual_hz != NULL) {
            *actual_hz = s_t3.freq_hz;
        }
        return PM_OK;
    }

    rc = pm_timer_retime(PM_F1_TIMER_TIM3, owner_of(ch_of(p->hw_id)),
                         t.psc, t.arr);
    if (rc != PM_OK) {
        return rc;
    }

    TIM3->CR1 &= ~TIM_CR1_CEN;
    TIM3->PSC = t.psc;
    TIM3->ARR = t.arr;
    for (i = 0u; i < 3u; i++) {
        if ((s_t3.opened_mask & (uint8_t)(1u << i)) != 0u) {
            channel_config(i, t.arr, s_t3.permille[i]);
        }
    }
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR  = 0u;
    TIM3->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
    s_t3.psc     = t.psc;
    s_t3.arr     = t.arr;
    s_t3.freq_hz = t.actual_hz;

    if (actual_hz != NULL) {
        *actual_hz = s_t3.freq_hz;
    }
    return PM_OK;
}

static pm_err_t tim3_set_duty(void *ctx, pm_pwm_t *p, uint16_t permille)
{
    uint8_t ch;

    (void)ctx;
    if (p == NULL) {
        return PM_ERR_NULL;
    }
    if ((p->hw_id < PM_PWM_HW_RGB_R) || (p->hw_id > PM_PWM_HW_RGB_B)) {
        return PM_ERR_RANGE;
    }
    ch = ch_of(p->hw_id);
    if ((s_t3.opened_mask & (uint8_t)(1u << ch)) == 0u) {
        return PM_ERR_STATE;
    }

    if (ch == 0u) {
        TIM3->CCR1 = pm_pwm_compare_count(s_t3.arr, permille);
    } else if (ch == 1u) {
        TIM3->CCR2 = pm_pwm_compare_count(s_t3.arr, permille);
    } else {
        TIM3->CCR3 = pm_pwm_compare_count(s_t3.arr, permille);
    }
    s_t3.permille[ch] = permille;
    return PM_OK;
}

static pm_err_t tim3_enable(void *ctx, pm_pwm_t *p, bool on)
{
    uint8_t ch;

    (void)ctx;
    if (p == NULL) {
        return PM_ERR_NULL;
    }
    if ((p->hw_id < PM_PWM_HW_RGB_R) || (p->hw_id > PM_PWM_HW_RGB_B)) {
        return PM_ERR_RANGE;
    }
    ch = ch_of(p->hw_id);

    if (ch == 0u) {
        TIM3->CCER = on ? (TIM3->CCER | TIM_CCER_CC1E)
                        : (TIM3->CCER & ~TIM_CCER_CC1E);
    } else if (ch == 1u) {
        TIM3->CCER = on ? (TIM3->CCER | TIM_CCER_CC2E)
                        : (TIM3->CCER & ~TIM_CCER_CC2E);
    } else {
        TIM3->CCER = on ? (TIM3->CCER | TIM_CCER_CC3E)
                        : (TIM3->CCER & ~TIM_CCER_CC3E);
    }
    return PM_OK;
}

const pm_pwm_ops_t pm_f1_tim3_pwm_ops = {
    .open     = tim3_open,
    .close    = tim3_close,
    .set_freq = tim3_set_freq,
    .set_duty = tim3_set_duty,
    .enable   = tim3_enable,
};
