/* FreeRTOS task startup and peripheral completion waits.  All RTOS types stay
 * inside the OSAL; callers use only pm_osal.h. */
#include "pm_osal.h"

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#define PM_RTOS_WAIT_SLOTS       2u
#define PM_RTOS_INPUT_STACK      128u
#define PM_RTOS_WORKER_STACK     512u
#define PM_RTOS_INPUT_PRIORITY   2u
#define PM_RTOS_WORKER_PRIORITY  1u

typedef struct {
    const void       *key;
    SemaphoreHandle_t sem;
    StaticSemaphore_t storage;
    volatile uint8_t  early_signal;
} pm_rtos_wait_slot_t;

static pm_rtos_wait_slot_t s_wait_slots[PM_RTOS_WAIT_SLOTS];
static pm_osal_task_fn_t s_input_fn;
static pm_osal_task_fn_t s_worker_fn;

static StaticTask_t s_input_tcb;
static StaticTask_t s_worker_tcb;
static StaticTask_t s_idle_tcb;
static StackType_t s_input_stack[PM_RTOS_INPUT_STACK];
static StackType_t s_worker_stack[PM_RTOS_WORKER_STACK];
static StackType_t s_idle_stack[configMINIMAL_STACK_SIZE];

/* Kept as named ELF symbols for on-target scheduler inspection. */
static TaskHandle_t s_input_task;
static TaskHandle_t s_worker_task;

static pm_rtos_wait_slot_t *wait_slot_from_handle(pm_osal_wait_t wait)
{
    pm_rtos_wait_slot_t *slot = (pm_rtos_wait_slot_t *)wait;

    if (slot == NULL) {
        return NULL;
    }
    if ((slot < &s_wait_slots[0]) ||
        (slot >= &s_wait_slots[PM_RTOS_WAIT_SLOTS])) {
        return NULL;
    }
    return slot;
}

pm_osal_wait_t pm_osal_wait_prepare(const void *key)
{
    pm_rtos_wait_slot_t *slot = NULL;
    pm_irq_state_t irq;
    size_t i;

    if (key == NULL) {
        return NULL;
    }

    irq = pm_osal_critical_enter();
    for (i = 0u; i < PM_RTOS_WAIT_SLOTS; i++) {
        if (s_wait_slots[i].key == key) {
            slot = &s_wait_slots[i];
            break;
        }
        if ((slot == NULL) && (s_wait_slots[i].key == NULL)) {
            slot = &s_wait_slots[i];
        }
    }
    if (slot != NULL) {
        slot->sem = xSemaphoreCreateBinaryStatic(&slot->storage);
        slot->early_signal = 0u;
        slot->key = key; /* Publish only after the semaphore is ready. */
    }
    pm_osal_critical_exit(irq);
    return (pm_osal_wait_t)slot;
}

void pm_osal_wait_finish(pm_osal_wait_t wait)
{
    pm_rtos_wait_slot_t *slot = wait_slot_from_handle(wait);

    if (slot == NULL) {
        return;
    }
    slot->key = NULL;
    slot->early_signal = 0u;
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        (void)xSemaphoreTake(slot->sem, 0u);
    }
}

void pm_osal_wait_event(pm_osal_wait_t wait, uint32_t remaining_ms)
{
    pm_rtos_wait_slot_t *slot = wait_slot_from_handle(wait);

    if (slot == NULL) {
        pm_osal_delay_ms(1u);
        return;
    }
    if (xTaskGetSchedulerState() != taskSCHEDULER_RUNNING) {
        uint32_t start = pm_osal_now_ms();

        while ((slot->early_signal == 0u) &&
               ((uint32_t)(pm_osal_now_ms() - start) < remaining_ms)) {
            pm_osal_delay_ms(1u);
        }
        slot->early_signal = 0u;
        return;
    }

    if (slot->early_signal != 0u) {
        slot->early_signal = 0u;
        (void)xSemaphoreTake(slot->sem, 0u);
        return;
    }
    if (remaining_ms != 0u) {
        (void)xSemaphoreTake(slot->sem, pdMS_TO_TICKS(remaining_ms));
    }
}

void pm_osal_signal_from_isr(const void *key)
{
    size_t i;

    for (i = 0u; i < PM_RTOS_WAIT_SLOTS; i++) {
        pm_rtos_wait_slot_t *slot = &s_wait_slots[i];

        if (slot->key != key) {
            continue;
        }
        if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
            BaseType_t higher_priority_woken = pdFALSE;

            (void)xSemaphoreGiveFromISR(slot->sem, &higher_priority_woken);
            portYIELD_FROM_ISR(higher_priority_woken);
        } else {
            slot->early_signal = 1u;
        }
        return;
    }
}

static void input_entry(void *arg)
{
    PM_UNUSED(arg);
    s_input_fn();
    configASSERT(0);
    for (;;) {
    }
}

static void worker_entry(void *arg)
{
    PM_UNUSED(arg);
    s_worker_fn();
    configASSERT(0);
    for (;;) {
    }
}

void pm_osal_start_tasks(pm_osal_task_fn_t input, pm_osal_task_fn_t worker)
{
    s_input_fn = input;
    s_worker_fn = worker;
    configASSERT((input != NULL) && (worker != NULL));

    s_worker_task = xTaskCreateStatic(worker_entry, "worker",
                                      PM_RTOS_WORKER_STACK, NULL,
                                      PM_RTOS_WORKER_PRIORITY,
                                      s_worker_stack, &s_worker_tcb);
    s_input_task = xTaskCreateStatic(input_entry, "input",
                                     PM_RTOS_INPUT_STACK, NULL,
                                     PM_RTOS_INPUT_PRIORITY,
                                     s_input_stack, &s_input_tcb);
    configASSERT((s_worker_task != NULL) && (s_input_task != NULL));
    vTaskStartScheduler();
    for (;;) {
    }
}

void vApplicationGetIdleTaskMemory(StaticTask_t **tcb,
                                   StackType_t **stack,
                                   uint32_t *stack_size)
{
    *tcb = &s_idle_tcb;
    *stack = s_idle_stack;
    *stack_size = configMINIMAL_STACK_SIZE;
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    PM_UNUSED(task);
    PM_UNUSED(name);
    portDISABLE_INTERRUPTS();
    for (;;) {
    }
}
