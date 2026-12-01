/*
 * pm_pwm_stm32f1.c - board PWM wiring: dispatch to TIM2 (motor), TIM4
 * (servo), TIM3 (RGB) and the SysTick software-phase buzzer on PB9.
 *
 * The buzzer moved off TIM3 when TIM3 became the RGB time base. It now runs
 * from SysTick at a fixed 200 Hz / 20% (1 ms high in every 5 ms); no timer
 * interrupt and no PWM channel are spent on it.
 */
#include "pm_servo.h"

#include "stm32f1xx.h"

#include "pm_pwm.h"
#include "pm_pwm_tim2_stm32f1.h"
#include "pm_pwm_tim3_stm32f1.h"
#include "pm_pwm_tim4_stm32f1.h"
#include "pm_timer_stm32f1.h"

#define BUZ_PERIOD_MS  5u   /* 200 Hz */
#define BUZ_HIGH_MS    1u   /* 20% */

static uint8_t s_buz_on;
static uint8_t s_buz_ms;

void pm_pwm_board_init(void)
{
    /* Must run before the first claim: pm_pwm_init() for the servo happens
     * right after this call, and motor_dev_init() later. */
    pm_f1_timer_probe_install();

    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    /* PB9: plain push-pull output 2 MHz, driven from SysTick. */
    GPIOB->CRH = (GPIOB->CRH & ~(0xFu << 4)) | (0x2u << 4);
    GPIOB->BRR = GPIO_BRR_BR9;
    s_buz_on = 0u;
    s_buz_ms = 0u;
}

int pm_pwm_buzzer_set(uint32_t hz, uint8_t duty_pct)
{
    if ((hz < PM_PWM_BUZ_MIN_HZ) || (hz > PM_PWM_BUZ_MAX_HZ) ||
        (duty_pct < 1u) || (duty_pct > 99u)) {
        return -1;
    }
    /* Fixed output by requirement; the arguments only keep the command
     * surface compatible. */
    s_buz_ms = 0u;
    s_buz_on = 1u;
    GPIOB->BSRR = GPIO_BSRR_BS9;
    return 0;
}

void pm_pwm_buzzer_off(void)
{
    s_buz_on = 0u;
    s_buz_ms = 0u;
    GPIOB->BRR = GPIO_BRR_BR9;
}

uint32_t pm_pwm_buzzer_hz(void)
{
    return (s_buz_on != 0u) ? (uint32_t)PM_PWM_BUZ_FIXED_HZ : 0u;
}

uint8_t pm_pwm_buzzer_duty(void)
{
    return (s_buz_on != 0u) ? (uint8_t)PM_PWM_BUZ_FIXED_DUTY : 0u;
}

int pm_pwm_buzzer_on(void)
{
    return (int)s_buz_on;
}

void pm_pwm_buzzer_tick_1ms(void)
{
    if (s_buz_on == 0u) {
        return;
    }
    s_buz_ms++;
    if (s_buz_ms >= BUZ_PERIOD_MS) {
        s_buz_ms = 0u;
    }
    if (s_buz_ms < BUZ_HIGH_MS) {
        GPIOB->BSRR = GPIO_BSRR_BS9;
    } else {
        GPIOB->BRR = GPIO_BRR_BR9;
    }
}

/* --------------------------------------------------------- channel dispatch */

static const pm_pwm_ops_t *ops_for(uint8_t hw_id)
{
    if (hw_id < PM_F1_PWM_TIM2_COUNT) {
        return &pm_f1_tim2_pwm_ops;
    }
    if (hw_id == PM_PWM_HW_SERVO) {
        return &pm_f1_tim4_pwm_ops;
    }
    if ((hw_id >= PM_PWM_HW_RGB_R) && (hw_id <= PM_PWM_HW_RGB_B)) {
        return &pm_f1_tim3_pwm_ops;
    }
    return NULL;
}

static pm_err_t pwm_open(void *ctx, pm_pwm_t *p, const pm_pwm_cfg_t *cfg,
                         uint32_t *actual_hz)
{
    const pm_pwm_ops_t *ops = (p == NULL) ? NULL : ops_for(p->hw_id);

    return (ops == NULL) ? PM_ERR_RANGE : ops->open(ctx, p, cfg, actual_hz);
}

static void pwm_close(void *ctx, pm_pwm_t *p)
{
    const pm_pwm_ops_t *ops = (p == NULL) ? NULL : ops_for(p->hw_id);

    if (ops != NULL) {
        ops->close(ctx, p);
    }
}

static pm_err_t pwm_set_freq(void *ctx, pm_pwm_t *p, uint32_t freq_hz,
                             uint32_t *actual_hz)
{
    const pm_pwm_ops_t *ops = (p == NULL) ? NULL : ops_for(p->hw_id);

    return (ops == NULL) ? PM_ERR_RANGE
                         : ops->set_freq(ctx, p, freq_hz, actual_hz);
}

static pm_err_t pwm_set_duty(void *ctx, pm_pwm_t *p, uint16_t permille)
{
    const pm_pwm_ops_t *ops = (p == NULL) ? NULL : ops_for(p->hw_id);

    return (ops == NULL) ? PM_ERR_RANGE : ops->set_duty(ctx, p, permille);
}

static pm_err_t pwm_enable(void *ctx, pm_pwm_t *p, bool on)
{
    const pm_pwm_ops_t *ops = (p == NULL) ? NULL : ops_for(p->hw_id);

    return (ops == NULL) ? PM_ERR_RANGE : ops->enable(ctx, p, on);
}

const pm_pwm_ops_t pm_f1_pwm_ops = {
    .open     = pwm_open,
    .close    = pwm_close,
    .set_freq = pwm_set_freq,
    .set_duty = pwm_set_duty,
    .enable   = pwm_enable,
};

/* ------------------------------------------------------------- diagnostics */

void pm_pwm_dbg_read(pm_pwm_dbg_t *out)
{
    uint32_t div;

    out->rcc_apb1enr = RCC->APB1ENR;
    out->rcc_apb2enr = RCC->APB2ENR;
    out->tim4_cr1    = TIM4->CR1;
    out->tim4_psc    = TIM4->PSC;
    out->tim4_arr    = TIM4->ARR;
    out->tim4_ccmr2  = TIM4->CCMR2;
    out->tim4_ccer   = TIM4->CCER;
    out->tim4_ccr3   = TIM4->CCR3;
    out->gpiob_crh   = GPIOB->CRH;
    out->afio_mapr   = AFIO->MAPR;

    /* Frame frequency implied by PSC/ARR; 0.1 Hz units so 50.0 is 500. */
    div = ((TIM4->PSC + 1u) * (TIM4->ARR + 1u));
    out->frame_hz10 = (div == 0u) ? 0u : (72000000u * 10u) / div;
}

uint32_t pm_pwm_counter(void)
{
    return TIM4->CNT;
}

void pm_pwm_test_begin(void)
{
    TIM4->CCER &= ~TIM_CCER_CC3E;
    GPIOB->CRH = (GPIOB->CRH & ~(0xFu << 0)) | (0x2u << 0);
    GPIOB->BRR = (1u << 8);
}

void pm_pwm_test_level(int high)
{
    if (high != 0) {
        GPIOB->BSRR = (1u << 8);
    } else {
        GPIOB->BRR = (1u << 8);
    }
}

void pm_pwm_test_end(void)
{
    GPIOB->CRH = (GPIOB->CRH & ~(0xFu << 0)) | (0xBu << 0);
    TIM4->CCR3 = 1500u;
    TIM4->CCER |= TIM_CCER_CC3E;
}
