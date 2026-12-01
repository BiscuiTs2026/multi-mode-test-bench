/*
 * pm_sonar.h - HC-SR04 echo capture contract (PA11 TRIG, PA10 ECHO).
 *
 * The implementation lives in src/port/stm32f1/pm_sonar_stm32f1.c; that bsp
 * file is the only place allowed to touch GPIOA/AFIO/TIM1 registers and the
 * TIM1_CC interrupt. Callers only see integer time stamps and never a
 * register.
 */
#ifndef PM_SONAR_H
#define PM_SONAR_H

#include <stdint.h>

/* Written by the TIM1 capture handler, read by the measurement state machine.
 * Times are microseconds from TIM1->CNT (1 MHz), already truncated to 16 bits:
 * one echo is < 25 ms, so the 65.5 ms truncation window is safe. */
typedef struct {
    uint16_t          rise_us;
    uint16_t          width_us;
    volatile uint8_t  have_rise;
    volatile uint8_t  done;
} pm_sonar_snapshot_t;

/* GPIOA/TIM1/NVIC setup. PA10 = TIM1_CH3 input capture, PA11 = TRIG output;
 * TIM1 is claimed as a free-running 1 MHz counter (PSC=71, ARR=65535) in the
 * model's timer table. Does not configure TIM2 (motor PWM).
 *
 * Interrupt priority: TIM1_CC is set to 5, numerically lower priority than
 * the encoder's EXTI9_5 at 4 (ARM: larger number = lower priority). A
 * quadrature edge can therefore preempt the echo handler; decision 0020
 * fixes the encoder value and keeps the echo at 5. */
void pm_sonar_init(void);

/* One 10 us TRIG pulse, timed by TIM1->CNT so it does not depend on loop
 * speed. Requires pm_sonar_init() to have claimed and started TIM1. */
void pm_sonar_pulse(void);

/* Clears the pending CC3 flag and the edge snapshot. */
void pm_sonar_clear_edge(void);

/* Copies the current edge snapshot out. */
void pm_sonar_snapshot(pm_sonar_snapshot_t *out);

#endif /* PM_SONAR_H */
