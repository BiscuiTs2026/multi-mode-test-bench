/*
 * adc_dev.c - ADC command and live-page sampling, moved out of src/app/main.c
 * (split step S7b).
 *
 * 2026-12-01: the port now runs a continuous two-channel scan with DMA. This
 * file only starts it once and copies the DMA cache; no call blocks on a
 * conversion. The 200 ms service refreshes the cache used by the dashboard
 * and the telemetry frame, and the ADC command reports the same values.
 */
#include "adc_dev.h"

#include "pm_adc1.h"

#define ADC_DEV_PERIOD_MS 200u

static uint16_t s_last_ntc;
static uint16_t s_last_pot;
static uint8_t  s_have;
static uint32_t s_next_ms;

void adc_dev_boot(void)
{
    int rc = pm_adc1_init();

    if (rc != 0) {
        pm_cmd_out_uart_write_str("ADC1 scan+DMA init FAILED\r\n");
        return;
    }
    if (pm_adc1_start_scan() == 0) {
        pm_cmd_out_uart_write_str("ADC1 scan+DMA start FAILED\r\n");
        return;
    }
    pm_cmd_out_uart_write_str("ADC1 PA4=IN4 ntc, PA5=IN5 pot, scan+DMA\r\n");
}

uint32_t adc_dev_to_mv(uint16_t raw)
{
    return ((uint32_t)raw * 3300u + 2047u) / 4095u;
}

int adc_dev_read_now(uint16_t *ntc, uint16_t *pot)
{
    return pm_adc1_read_scan(ntc, pot);
}

void adc_dev_cmd(cmd_port_t *c)
{
    uint16_t pot = 0u;
    uint16_t ntc = 0u;

    if (pm_adc1_ready() == 0) {
        pm_cmd_out_last_set("ADC err=init");
        pm_cmd_out_tx_str(c, "ADC err=init\r\n");
        return;
    }
    if (pm_adc1_read_scan(&ntc, &pot) == 0) {
        pm_cmd_out_last_set("ADC err=tout scan");
        pm_cmd_out_tx_str(c, "ADC err=timeout scan\r\n");
        return;
    }
    pm_cmd_out_last_num("ADC ok ", adc_dev_to_mv(pot), "mV");
    pm_cmd_out_tx_str(c, "ADC pot=");
    pm_cmd_out_tx_u32(c, pot);
    pm_cmd_out_tx_str(c, " pot_mv=");
    pm_cmd_out_tx_u32(c, adc_dev_to_mv(pot));
    pm_cmd_out_tx_str(c, " ntc=");
    pm_cmd_out_tx_u32(c, ntc);
    pm_cmd_out_tx_str(c, " ntc_mv=");
    pm_cmd_out_tx_u32(c, adc_dev_to_mv(ntc));
    pm_cmd_out_tx_str(c, " vref=3300\r\n");
}

void adc_dev_service(uint32_t now)
{
    uint16_t ntc = 0u;
    uint16_t pot = 0u;

    if ((int32_t)(now - s_next_ms) < 0) {
        return;
    }
    s_next_ms = now + ADC_DEV_PERIOD_MS;
    if (pm_adc1_ready() == 0) {
        return;
    }
    if (pm_adc1_scan_done() == 0) {
        return;
    }
    if (adc_dev_read_now(&ntc, &pot) != 0) {
        s_last_ntc = ntc;
        s_last_pot = pot;
        s_have = 1u;
    }
}

int adc_dev_last(uint16_t *ntc, uint16_t *pot)
{
    if (s_have == 0u) {
        return 0;
    }
    if (ntc != NULL) {
        *ntc = s_last_ntc;
    }
    if (pot != NULL) {
        *pot = s_last_pot;
    }
    return 1;
}
