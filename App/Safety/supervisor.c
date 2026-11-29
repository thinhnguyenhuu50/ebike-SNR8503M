/**
 * @file    supervisor.c
 * @brief   Heartbeat supervision + IWDG refresh.
 */
#include "supervisor.h"

#include "cmsis_os.h"
#include "config.h"
#include "board.h"
#include "log.h"
#include "throttle_out.h"

static const char *const k_names[HB_COUNT] = {
    [HB_CONTROL] = "Control",
    [HB_ESPLINK] = "EspLink",
    [HB_LOGTX]   = "LogTx",
    [HB_GUI]     = "GUI",
    [HB_SERVICE] = "Service",
};

static volatile uint32_t s_last_kick[HB_COUNT];
static volatile uint32_t s_timeout[HB_COUNT]; /* 0 = not monitored */

void supervisor_register(hb_id_t id, uint32_t timeout_ms)
{
    if (id < HB_COUNT) {
        s_last_kick[id] = osKernelGetTickCount();
        s_timeout[id] = timeout_ms;
    }
}

void supervisor_kick(hb_id_t id)
{
    if (id < HB_COUNT) {
        s_last_kick[id] = osKernelGetTickCount();
    }
}

void supervisor_task(void *argument)
{
    (void)argument;
    uint32_t next = osKernelGetTickCount();
    hb_id_t failed = HB_COUNT;
    uint32_t failed_at = 0U;

    for (;;) {
        next += CFG_SUPERVISOR_PERIOD_MS;
        (void)osDelayUntil(next);
        const uint32_t now = osKernelGetTickCount();

        if (failed == HB_COUNT) {
            for (uint32_t i = 0; i < HB_COUNT; i++) {
                const uint32_t to = s_timeout[i];
                if (to != 0U && (now - s_last_kick[i]) > to) {
                    failed = (hb_id_t)i;
                    failed_at = now;
                    break;
                }
            }
            if (failed == HB_COUNT) {
                board_wdg_refresh();
                continue;
            }
            /* A task stopped responding: throttle off first, then report. */
            throttle_out_force_off();
            LOG_E("WDG", "task %s stalled for >%lu ms - resetting", k_names[failed],
                  (unsigned long)s_timeout[failed]);
        }

        /* Keep the PWM low and give the logger ~100 ms to flush, then reset
         * (records a crash entry). The IWDG resets anyway if this fails. */
        throttle_out_force_off();
        if ((now - failed_at) >= 100U) {
            board_cpu_fault(BOARD_FAULT_SUPERVISOR, k_names[failed]);
        }
    }
}
