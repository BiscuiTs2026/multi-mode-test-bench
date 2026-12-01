/*
 * pm_servo.h - servo, RGB and buzzer outputs used by the KEYSKING board.
 *
 * Servo is PB8 (TIM4_CH3, 50 Hz). RGB is TIM3 CH1/CH2/CH3 = PA6/PA7/PB0.
 * The buzzer is PB9, driven by a SysTick software phase at a fixed 200 Hz /
 * 20% duty (1 ms high in every 5 ms). TIM3 no longer carries the buzzer.
 */
#ifndef PM_SERVO_H
#define PM_SERVO_H

#include <stdint.h>

#define PM_PWM_SERVO_MIN_DEG10   0
#define PM_PWM_SERVO_MAX_DEG10   1800

/* Logical PWM channel ids in the port registry: TIM2 CH1/CH2 are 0/1,
 * TIM4_CH3 is 2, TIM3 CH1/CH2/CH3 (RGB) are 3/4/5. */
#define PM_PWM_HW_SERVO          2u
#define PM_PWM_HW_RGB_R          3u
#define PM_PWM_HW_RGB_G          4u
#define PM_PWM_HW_RGB_B          5u

#define PM_PWM_BUZ_MIN_HZ        100u
#define PM_PWM_BUZ_MAX_HZ        5000u
#define PM_PWM_BUZ_DUTY_DEFAULT  20u
#define PM_PWM_BUZ_FIXED_HZ      200u
#define PM_PWM_BUZ_FIXED_DUTY    20u

/* Board bring-up: PB9 as a plain output and the timer probe. The servo and
 * RGB channels open through pm_pwm_init(). */
void pm_pwm_board_init(void);

/* The buzzer is fixed at 200 Hz / 20%; hz and duty are validated for command
 * compatibility but do not change the output. Returns 0 or -1 when out of
 * range. */
int pm_pwm_buzzer_set(uint32_t hz, uint8_t duty_pct);
void pm_pwm_buzzer_off(void);

/* Effective values: 200/20 while on, 0/0 while off. */
uint32_t pm_pwm_buzzer_hz(void);
uint8_t  pm_pwm_buzzer_duty(void);
int      pm_pwm_buzzer_on(void);

/* Called from SysTick_Handler once per millisecond. */
void pm_pwm_buzzer_tick_1ms(void);

/* Read-only snapshot for `PWM dbg`. STM32F1 has no MODER/OSPEEDR/AFRH; the
 * PB8 pin mode lives in GPIOB->CRH bits 3:0 and remap state in AFIO->MAPR. */
typedef struct {
    uint32_t rcc_apb1enr;
    uint32_t rcc_apb2enr;
    uint32_t tim4_cr1;
    uint32_t tim4_psc;
    uint32_t tim4_arr;
    uint32_t tim4_ccmr2;
    uint32_t tim4_ccer;
    uint32_t tim4_ccr3;
    uint32_t gpiob_crh;
    uint32_t afio_mapr;
    uint32_t frame_hz10;   /* PWM frame frequency from PSC/ARR, 0.1 Hz */
} pm_pwm_dbg_t;

void     pm_pwm_dbg_read(pm_pwm_dbg_t *out);
uint32_t pm_pwm_counter(void);

/* Temporary PB8 test: begin() detaches TIM4_CH3 and turns PB8 into a plain
 * push-pull GPIO; end() restores alternate function and 90 degrees. */
void pm_pwm_test_begin(void);
void pm_pwm_test_level(int high);
void pm_pwm_test_end(void);

#endif /* PM_SERVO_H */
