/*
 * pm_adc1.h - ADC1 dual-channel scan + DMA contract (PA4 NTC, PA5 pot).
 *
 * The implementation lives in src/port/stm32f1/pm_adc1_stm32f1.c; that bsp
 * file is the only place allowed to touch ADC1/DMA1/GPIOA registers and the
 * vendor HAL types. Callers get raw 12-bit values only.
 *
 * 2026-12-01: single-shot polling was replaced by a continuous two-channel
 * scan driven by DMA1_Channel1. Rank 1 = PA4/IN4 (NTC), rank 2 = PA5/IN5
 * (potentiometer); the cache is refreshed by hardware, so neither the
 * dashboard nor the telemetry frame blocks on a conversion.
 */
#ifndef PM_ADC1_H
#define PM_ADC1_H

#include <stdint.h>

#define PM_ADC1_SCAN_COUNT 2u

/* Channel numbering matches ADC1_IN4 / ADC1_IN5. */
typedef enum { PM_ADC1_PA4_NTC = 4, PM_ADC1_PA5_POT = 5 } pm_adc1_ch_t;

/* 0 = ok, 1 = HAL_ADC_Init failed, 2 = calibration failed,
 * 3 = DMA init failed, 4 = channel config failed, 5 = start DMA failed. */
int pm_adc1_init(void);

/* Starts the continuous scan/DMA transfer once. 1 = ok, 0 = failure. */
int pm_adc1_start_scan(void);

/* Non-zero once at least one DMA transfer has completed. */
int pm_adc1_scan_done(void);

/* Copies rank 1 (NTC) and rank 2 (pot); 1 = ok, 0 = not ready. */
int pm_adc1_read_scan(uint16_t *ntc, uint16_t *pot);

/* Compatibility wrapper: returns the cached value of one channel.
 * 1 = ok, 0 = the scan has not produced data yet. */
int pm_adc1_sample(pm_adc1_ch_t ch, uint16_t *raw);

/* Non-zero after a successful pm_adc1_init(). */
int pm_adc1_ready(void);

#endif /* PM_ADC1_H */
