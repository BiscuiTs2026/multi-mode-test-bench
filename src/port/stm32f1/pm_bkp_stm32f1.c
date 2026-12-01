/*
 * pm_bkp_stm32f1.c - F1 backup data registers BKP_DR1..DR10 (index 0..9).
 * Each register is a 32-bit word but only the low 16 bits are data.
 */
#include "pm_bkp.h"
#include "stm32f1xx_hal.h"

#define PM_F1_BKP_COUNT 1u
#define PM_F1_BKP_REGS  10u

static volatile uint32_t *bkp_reg(uint8_t index)
{
    switch (index) {
    case 0u: return &BKP->DR1;
    case 1u: return &BKP->DR2;
    case 2u: return &BKP->DR3;
    case 3u: return &BKP->DR4;
    case 4u: return &BKP->DR5;
    case 5u: return &BKP->DR6;
    case 6u: return &BKP->DR7;
    case 7u: return &BKP->DR8;
    case 8u: return &BKP->DR9;
    case 9u: return &BKP->DR10;
    default: return NULL;
    }
}

static pm_err_t f1_bkp_open(void *ctx, pm_bkp_t *b, const pm_bkp_cfg_t *cfg)
{
    PM_UNUSED(ctx);
    if ((b == NULL) || (cfg == NULL)) {
        return PM_ERR_NULL;
    }
    if (cfg->count > PM_F1_BKP_REGS) {
        return PM_ERR_PARAM;
    }

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_BKP_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();
    return PM_OK;
}

static void f1_bkp_close(void *ctx, pm_bkp_t *b)
{
    /* RTC and BKP share the backup-domain write protection; leave it open so
     * closing one block cannot lock out the other. */
    PM_UNUSED(ctx);
    PM_UNUSED(b);
}

static pm_err_t f1_bkp_read(void *ctx, pm_bkp_t *b, uint8_t index,
                            uint16_t *value)
{
    volatile uint32_t *reg;

    PM_UNUSED(ctx);
    if ((b == NULL) || (value == NULL)) {
        return PM_ERR_NULL;
    }
    reg = bkp_reg(index);
    if (reg == NULL) {
        return PM_ERR_RANGE;
    }
    *value = (uint16_t)(*reg & 0xFFFFu);
    return PM_OK;
}

static pm_err_t f1_bkp_write(void *ctx, pm_bkp_t *b, uint8_t index,
                             uint16_t value)
{
    volatile uint32_t *reg;

    PM_UNUSED(ctx);
    if (b == NULL) {
        return PM_ERR_NULL;
    }
    reg = bkp_reg(index);
    if (reg == NULL) {
        return PM_ERR_RANGE;
    }
    *reg = (uint32_t)value;
    return PM_OK;
}

const pm_bkp_ops_t pm_f1_bkp_ops = {
    .open  = f1_bkp_open,
    .close = f1_bkp_close,
    .read  = f1_bkp_read,
    .write = f1_bkp_write,
};
