/**
 * @file    app_crit.h
 * @brief   Critical sections that work both before and after the FreeRTOS
 *          scheduler has started.
 *
 * Calling taskENTER_CRITICAL() before vTaskStartScheduler() leaves BASEPRI
 * raised (FreeRTOS initialises the nesting counter to a non-zero value), which
 * would mask the HAL time base and break HAL timeouts during early init.
 * Before the scheduler runs we therefore fall back to PRIMASK.
 *
 * Task context only (never call from an ISR). Interrupts with a priority
 * numerically >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (5) - which
 * includes all EXTI/UART/DMA interrupts of this project - are masked inside.
 */
#ifndef APP_CRIT_H
#define APP_CRIT_H

#include <stdint.h>
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

typedef uint32_t app_crit_t;

#define APP_CRIT_RTOS  0xC0DEC0DEu

static inline app_crit_t app_crit_enter(void)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        taskENTER_CRITICAL();
        return APP_CRIT_RTOS;
    }
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static inline void app_crit_exit(app_crit_t state)
{
    if (state == APP_CRIT_RTOS) {
        taskEXIT_CRITICAL();
    } else if (state == 0U) {
        __enable_irq();
    }
}

/** True when called from an interrupt handler. */
static inline int app_in_isr(void)
{
    return (__get_IPSR() != 0U);
}

#endif /* APP_CRIT_H */
