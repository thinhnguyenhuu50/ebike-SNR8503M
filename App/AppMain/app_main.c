/**
 * @file    app_main.c
 * @brief   Application bring-up and task creation.
 *
 * Task overview (CMSIS-RTOS2 priorities):
 *   Supervisor   Realtime (48)    heartbeats + IWDG              this file
 *   Control      High (40)        100 Hz throttle loop           Control/
 *   EspLink      AboveNormal (32) USART2 <-> ESP8266             Link/
 *   GUI_Task     Normal (24)      LVGL (CubeMX task)             GUI/
 *   CommandParser Normal (24)     RS232 console (CubeMX task)    Log/
 *   ledBlinking  Normal (24)      debug LED (CubeMX task)        freertos.c
 *   LogTx        BelowNormal (16) log ring -> RS232              Log/
 *   Service      Low (8)          EEPROM saves, statistics       this file
 * Stacks of the application tasks are static and live in internal SRAM, so
 * the safety-relevant tasks do not depend on the external FSMC SRAM.
 */
#include "app_main.h"

#include "cmsis_os.h"
#include "config.h"
#include "app_time.h"
#include "board.h"
#include "console.h"
#include "control.h"
#include "esp_link.h"
#include "log.h"
#include "motor_sense.h"
#include "analog_in.h"
#include "safety.h"
#include "settings.h"
#include "supervisor.h"
#include "telemetry.h"
#include "throttle_out.h"

/* -------------------------------------------------------------------------- */
/* Static task memory                                                         */
/* -------------------------------------------------------------------------- */
#define DEFINE_TASK(var, stack_bytes)                                   \
    static StaticTask_t var##_tcb;                                      \
    static uint64_t     var##_stack[(stack_bytes) / sizeof(uint64_t)]

DEFINE_TASK(supervisor, 1536);
DEFINE_TASK(control, 2048);
DEFINE_TASK(esplink, 2048);
DEFINE_TASK(logtx, 1536);
DEFINE_TASK(service, 1536);

#define TASK_ATTR(var, task_name, prio)                                 \
    (osThreadAttr_t) {                                                  \
        .name = (task_name),                                            \
        .cb_mem = &var##_tcb, .cb_size = sizeof(var##_tcb),             \
        .stack_mem = var##_stack, .stack_size = sizeof(var##_stack),    \
        .priority = (prio),                                             \
    }

/* -------------------------------------------------------------------------- */
/* Service task                                                               */
/* -------------------------------------------------------------------------- */
static void service_task(void *argument)
{
    (void)argument;
    uint32_t last_stats = HAL_GetTick();

    supervisor_register(HB_SERVICE, CFG_WDG_TASK_TIMEOUT_MS);
    for (;;) {
        osDelay(100);
        supervisor_kick(HB_SERVICE);
        const uint32_t now = HAL_GetTick();

        settings_service(now);

        if ((now - last_stats) >= 60000U) {
            last_stats = now;
            LOG_D("SYS", "heap free %u (min %u) bytes", (unsigned)xPortGetFreeHeapSize(),
                  (unsigned)xPortGetMinimumEverFreeHeapSize());
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Entry points                                                               */
/* -------------------------------------------------------------------------- */
void app_preinit(void)
{
    char buf[96];

    board_preinit();
    app_time_init();
    throttle_out_init();   /* PWM running at 0 %, output forced low */
    safety_init();         /* brake state before anything else      */
    motor_sense_init();

    LOG_I("SYS", "e-bike throttle controller fw %s (SNR8503M), reset cause: %s", CFG_FW_VERSION,
          board_reset_cause_name(board_reset_cause()));
    if (board_previous_crash(buf, sizeof(buf))) {
        LOG_E("SYS", "previous run crashed: %s", buf);
    }
    if (board_reset_cause() == RST_IWDG) {
        LOG_E("SYS", "last reset was caused by the independent watchdog");
    }

    settings_init();
    (void)analog_in_init();
    console_init();
    esp_link_init();
    board_wdg_refresh();
}

void app_rtos_init(void)
{
    board_rtos_init();

    osThreadAttr_t a;
    a = TASK_ATTR(supervisor, "Supervisor", osPriorityRealtime);
    (void)osThreadNew(supervisor_task, NULL, &a);
    a = TASK_ATTR(control, "Control", osPriorityHigh);
    (void)osThreadNew(control_task, NULL, &a);
    a = TASK_ATTR(esplink, "EspLink", osPriorityAboveNormal);
    (void)osThreadNew(esp_link_task, NULL, &a);
    a = TASK_ATTR(logtx, "LogTx", osPriorityBelowNormal);
    (void)osThreadNew(logtx_task, NULL, &a);
    a = TASK_ATTR(service, "Service", osPriorityLow);
    (void)osThreadNew(service_task, NULL, &a);
}

uint32_t app_led_period_ms(void)
{
    telemetry_t t;
    telemetry_get(&t);
    if (t.state == CTRL_ST_FAULT || t.state == CTRL_ST_BRAKE) {
        return 250U;
    }
    return 1000U;
}
