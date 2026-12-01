/*
 * pm_sonar_stm32f1.c - HC-SR04 TRIG/ECHO port layer.
 *
 * Header 1=GND, 2=PA10 (ECHO), 3=PA11 (TRIG), 4=3.3V. PA10/PA11 are FT
 * (5 V tolerant) and the header feeds an HC-SR04P at 3.3 V, so ECHO swings
 * 0..3.3 V; no divider is fitted.
 *
 * 2026-12-01: the DWT cycle counter was replaced by TIM1 input capture.
 * PA10 is TIM1_CH3 (default mapping), so the echo width is measured by the
 * timer that is dedicated to this module; PA11 stays a plain TRIG output.
 * TIM1 runs at 1 MHz (PSC=71, ARR=0xFFFF) and is claimed as a free-running
 * counter in the model's timer table, so another module cannot silently
 * retime it. The ISR toggles CC3P to catch both edges.
 *
 * Interrupt priority 5 matches the old EXTI choice: below the encoder's
 * EXTI9_5 at 4, above the UARTs, and TIM1_CC is not shared with anything else.
 */
#include "pm_sonar.h"

#include "stm32f1xx.h"

#include "pm_timer.h"
#include "pm_timer_stm32f1.h"

#define SONAR_TRIG_BIT    (1u << 11)
#define SONAR_IRQ_PRIO    5u
#define SONAR_PSC         71u          /* 72 MHz / (71+1) = 1 MHz */
#define SONAR_ARR         0xFFFFu

static pm_sonar_snapshot_t s_sonar;
static uint8_t             s_ready;

static uint16_t now_us(void)
{
    return (uint16_t)TIM1->CNT;
}

void pm_sonar_init(void)
{
    pm_timer_claim_t claim;
    pm_err_t rc;

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

    /* PA11 push-pull output 2 MHz, PA10 floating input (TIM1_CH3). */
    GPIOA->CRH = (GPIOA->CRH & ~((0xFu << 12) | (0xFu << 8)))
               | (0x2u << 12) | (0x4u << 8);
    GPIOA->BRR = SONAR_TRIG_BIT;

    claim.hw_id    = PM_F1_TIMER_TIM1;
    claim.owner_id = PM_F1_TIMER_OWNER_TIM1_SONAR;
    claim.role     = PM_TIMER_ROLE_COUNTER;
    claim.psc      = SONAR_PSC;
    claim.arr      = SONAR_ARR;
    claim.channels = 0u;
    rc = pm_timer_claim(&claim);
    if (rc != PM_OK) {
        s_ready = 0u;
        return;
    }

    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    /* 1 MHz free-running counter; no output, no MOE. */
    TIM1->CR1   = 0u;
    TIM1->PSC   = SONAR_PSC;
    TIM1->ARR   = SONAR_ARR;
    TIM1->CNT   = 0u;
    TIM1->EGR   = TIM_EGR_UG;
    TIM1->SR    = 0u;

    /* CH3: IC3 mapped on TI3, no prescaler, no filter, rising edge first. */
    TIM1->CCMR2 = 0x0001u;
    TIM1->CCER  = TIM_CCER_CC3E;
    TIM1->DIER  = TIM_DIER_CC3IE;

    NVIC_ClearPendingIRQ(TIM1_CC_IRQn);
    NVIC_SetPriority(TIM1_CC_IRQn, SONAR_IRQ_PRIO);
    NVIC_EnableIRQ(TIM1_CC_IRQn);

    TIM1->CR1 = TIM_CR1_CEN;
    s_ready = 1u;
}

void pm_sonar_pulse(void)
{
    uint16_t t0;

    if (s_ready == 0u) {
        return;
    }
    t0 = now_us();
    GPIOA->BSRR = SONAR_TRIG_BIT;
    while ((uint16_t)(now_us() - t0) < 10u) {
    }
    GPIOA->BRR = SONAR_TRIG_BIT;
}

void pm_sonar_clear_edge(void)
{
    if (s_ready == 0u) {
        return;
    }
    TIM1->SR = ~TIM_SR_CC3IF;          /* write 0 to clear CC3IF */
    TIM1->CCER &= ~TIM_CCER_CC3P;      /* next capture: rising */
    NVIC_ClearPendingIRQ(TIM1_CC_IRQn);
    s_sonar.rise_us   = 0u;
    s_sonar.width_us  = 0u;
    s_sonar.have_rise = 0u;
    s_sonar.done      = 0u;
}

void pm_sonar_snapshot(pm_sonar_snapshot_t *out)
{
    /* done first: once it reads 1, width_us is stable until the next pulse. */
    out->done      = s_sonar.done;
    out->width_us  = s_sonar.width_us;
    out->rise_us   = s_sonar.rise_us;
    out->have_rise = s_sonar.have_rise;
}

void TIM1_CC_IRQHandler(void)
{
    uint16_t t;

    if ((TIM1->SR & TIM_SR_CC3IF) == 0u) {
        return;
    }
    TIM1->SR = ~TIM_SR_CC3IF;          /* write 0 to clear CC3IF */
    t = (uint16_t)TIM1->CCR3;

    if ((TIM1->CCER & TIM_CCER_CC3P) == 0u) {
        /* Rising edge: latch the start, arm the falling edge. */
        s_sonar.rise_us   = t;
        s_sonar.have_rise = 1u;
        TIM1->CCER |= TIM_CCER_CC3P;
    } else {
        /* Falling edge: measure and re-arm the rising edge. */
        TIM1->CCER &= ~TIM_CCER_CC3P;
        if (s_sonar.have_rise != 0u) {
            s_sonar.width_us  = (uint16_t)(t - s_sonar.rise_us);
            s_sonar.have_rise = 0u;
            s_sonar.done      = 1u;
        }
    }
}
