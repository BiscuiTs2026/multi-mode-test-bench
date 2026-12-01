/*
 * pm_adc1_stm32f1.c - ADC1 dual-channel scan with DMA for PA4 (NTC) and
 * PA5 (potentiometer).
 *
 * 2026-12-01: single-shot polling was replaced by a continuous two-rank scan
 * (rank 1 = IN4, rank 2 = IN5) transferred by DMA1_Channel1 in circular mode.
 * ADCCLK = PCLK2 / 6 = 12 MHz (limit 14 MHz). The timer conflict is avoided
 * because no timer is used: the scan is free-running and the cache is read by
 * the 200 ms service.
 */
#include "pm_adc1.h"

#include "stm32f1xx.h"

static ADC_HandleTypeDef s_adc1;
static DMA_HandleTypeDef s_dma;
static uint16_t          s_dma_buf[PM_ADC1_SCAN_COUNT];
static volatile uint8_t  s_dma_done;
static uint8_t           s_adc_ok;

int pm_adc1_init(void)
{
    GPIO_InitTypeDef g = { 0 };
    ADC_ChannelConfTypeDef ch = { 0 };

    __HAL_RCC_ADC1_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_ADC_CONFIG(RCC_ADCPCLK2_DIV6);

    g.Pin  = GPIO_PIN_4 | GPIO_PIN_5;
    g.Mode = GPIO_MODE_ANALOG;
    HAL_GPIO_Init(GPIOA, &g);

    s_dma.Instance                 = DMA1_Channel1;
    s_dma.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    s_dma.Init.PeriphInc           = DMA_PINC_DISABLE;
    s_dma.Init.MemInc              = DMA_MINC_ENABLE;
    s_dma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    s_dma.Init.MemDataAlignment    = DMA_MDATAALIGN_HALFWORD;
    s_dma.Init.Mode                = DMA_CIRCULAR;
    s_dma.Init.Priority            = DMA_PRIORITY_HIGH;
    if (HAL_DMA_Init(&s_dma) != HAL_OK) {
        return 3;
    }

    s_adc1.Instance                   = ADC1;
    s_adc1.Init.ScanConvMode          = ADC_SCAN_ENABLE;
    s_adc1.Init.ContinuousConvMode    = ENABLE;
    s_adc1.Init.DiscontinuousConvMode = DISABLE;
    s_adc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    s_adc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    s_adc1.Init.NbrOfConversion       = PM_ADC1_SCAN_COUNT;
    __HAL_LINKDMA(&s_adc1, DMA_Handle, s_dma);
    if (HAL_ADC_Init(&s_adc1) != HAL_OK) {
        return 1;
    }
    if (HAL_ADCEx_Calibration_Start(&s_adc1) != HAL_OK) {
        return 2;
    }

    ch.Channel      = ADC_CHANNEL_4;
    ch.Rank         = ADC_REGULAR_RANK_1;
    ch.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    if (HAL_ADC_ConfigChannel(&s_adc1, &ch) != HAL_OK) {
        return 4;
    }
    ch.Channel      = ADC_CHANNEL_5;
    ch.Rank         = ADC_REGULAR_RANK_2;
    ch.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    if (HAL_ADC_ConfigChannel(&s_adc1, &ch) != HAL_OK) {
        return 4;
    }

    HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 5u, 0u);
    HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    s_dma_done = 0u;
    s_adc_ok   = 1u;
    return 0;
}

int pm_adc1_start_scan(void)
{
    if (s_adc_ok == 0u) {
        return 0;
    }
    if (HAL_ADC_Start_DMA(&s_adc1, (uint32_t *)s_dma_buf,
                          PM_ADC1_SCAN_COUNT) != HAL_OK) {
        return 0;
    }
    return 1;
}

int pm_adc1_scan_done(void)
{
    return (s_dma_done != 0u) ? 1 : 0;
}

int pm_adc1_read_scan(uint16_t *ntc, uint16_t *pot)
{
    if ((s_adc_ok == 0u) || (s_dma_done == 0u)) {
        return 0;
    }
    if (ntc != NULL) {
        *ntc = s_dma_buf[0];
    }
    if (pot != NULL) {
        *pot = s_dma_buf[1];
    }
    return 1;
}

int pm_adc1_sample(pm_adc1_ch_t ch, uint16_t *raw)
{
    if ((raw == NULL) || (s_adc_ok == 0u) || (s_dma_done == 0u)) {
        return 0;
    }
    if (ch == PM_ADC1_PA4_NTC) {
        *raw = s_dma_buf[0];
    } else if (ch == PM_ADC1_PA5_POT) {
        *raw = s_dma_buf[1];
    } else {
        return 0;
    }
    return 1;
}

int pm_adc1_ready(void)
{
    return (s_adc_ok != 0u) ? 1 : 0;
}

void DMA1_Channel1_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&s_dma);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        s_dma_done = 1u;
    }
}
