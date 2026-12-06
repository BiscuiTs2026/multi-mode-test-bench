/*
 * pm_osal_port_cm3.c - time, delay and critical sections for Cortex-M3.
 * FreeRTOS scheduling is entered only through the OSAL interface.
 */
#include "pm_osal.h"
#include "stm32f1xx.h"

#if defined(PM_OSAL_FREERTOS)
#include "FreeRTOS.h"
#include "task.h"

extern void xPortSysTickHandler(void);
#endif

static volatile uint32_t s_ms;

pm_err_t pm_osal_init(void)
{
    s_ms = 0u;
    return PM_OK;
}

uint32_t pm_osal_now_ms(void)
{
    return s_ms;
}

void pm_osal_delay_ms(uint32_t ms)
{
    uint32_t start;

#if defined(PM_OSAL_FREERTOS)
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        if (ms != 0u) {
            vTaskDelay(pdMS_TO_TICKS(ms));
        }
        return;
    }
#endif

    start = s_ms;
    while ((uint32_t)(s_ms - start) < ms) {
        __WFI();
    }
}

void pm_osal_task_sleep_ms(uint32_t ms)
{
    pm_osal_delay_ms(ms);
}

pm_irq_state_t pm_osal_critical_enter(void)
{
#if defined(PM_OSAL_FREERTOS)
    pm_irq_state_t state = (pm_irq_state_t)__get_BASEPRI();

    __set_BASEPRI(configMAX_SYSCALL_INTERRUPT_PRIORITY);
#else
    pm_irq_state_t state = (pm_irq_state_t)__get_PRIMASK();

    __disable_irq();
#endif
    __DMB();
    return state;
}

void pm_osal_critical_exit(pm_irq_state_t state)
{
    __DMB();
#if defined(PM_OSAL_FREERTOS)
    __set_BASEPRI((uint32_t)state);
#else
    __set_PRIMASK(state);
#endif
}

void pm_osal_tick_inc(void)
{
    s_ms++;
#if defined(PM_OSAL_FREERTOS)
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        xPortSysTickHandler();
    }
#endif
}

#if !defined(PM_OSAL_FREERTOS)
pm_osal_wait_t pm_osal_wait_prepare(const void *key)
{
    PM_UNUSED(key);
    return NULL;
}

void pm_osal_wait_finish(pm_osal_wait_t wait)
{
    PM_UNUSED(wait);
}

void pm_osal_wait_event(pm_osal_wait_t wait, uint32_t remaining_ms)
{
    PM_UNUSED(wait);
    PM_UNUSED(remaining_ms);
    pm_osal_delay_ms(1u);
}

void pm_osal_signal_from_isr(const void *key)
{
    PM_UNUSED(key);
}

void pm_osal_start_tasks(pm_osal_task_fn_t input, pm_osal_task_fn_t worker)
{
    PM_UNUSED(input);
    worker();
    for (;;) {
    }
}
#endif
