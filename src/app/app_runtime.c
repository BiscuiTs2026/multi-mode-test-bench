/* Application scheduling.  Components remain RTOS-independent; task creation
 * and delays go through pm_osal. */
#include "app_runtime.h"

#include "pm_osal.h"
#include "pm_cmd_console.h"
#include "pm_cmd_out.h"
#include "keypad_dev.h"
#include "encoder_dev.h"
#include "aht20_dev.h"
#include "adc_dev.h"
#include "sonar_dev.h"
#include "oled_ui.h"
#include "mode_dev.h"
#include "heartbeat_dev.h"

static void input_task(void)
{
    for (;;) {
        uint32_t now = pm_osal_now_ms();

        keypad_dev_service(now);
        encoder_dev_service(now);
        pm_osal_task_sleep_ms(5u);
    }
}

static void worker_task(void)
{
    uint32_t next_hb_ms = pm_osal_now_ms();

    for (;;) {
        uint32_t now = pm_osal_now_ms();
        uint32_t t;

        pm_cmd_console_service_debug();
        pm_cmd_console_service_bt();

        /* Fresh timestamp: console feed and AHT start stamp their own time. */
        t = pm_osal_now_ms();
        pm_cmd_console_flush_idle(t);
        aht20_bg_tick(t);
        aht20_service(t);
        adc_dev_service(t);
        sonar_dev_service(t);
        oled_ui_service();
        mode_dev_tick(now);
        heartbeat_dev_service(now);
        oled_ui_live_tick(pm_osal_now_ms());

        if ((uint32_t)(now - next_hb_ms) >= 1000u) {
            next_hb_ms += 1000u;
            pm_cmd_out_uart_write_str("hb\r\n");
        }

        /* Let the input task run between OLED pages and other blocking work. */
        pm_osal_task_sleep_ms(1u);
    }
}

void app_runtime_start(void)
{
    pm_osal_start_tasks(input_task, worker_task);
    for (;;) {
    }
}
