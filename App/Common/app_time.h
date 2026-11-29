/**
 * @file    app_time.h
 * @brief   Time bases: 1 us free-running TIM5 (32 bit, wraps after ~71 min)
 *          for interrupt timestamps, and the 1 ms HAL tick.
 *
 * Always compare timestamps with unsigned subtraction: (now - then) is
 * correct across a counter wrap.
 */
#ifndef APP_TIME_H
#define APP_TIME_H

#include <stdint.h>
#include "main.h"

/** Configures TIM5 for exactly 1 MHz from the actual APB1 clock and starts it. */
void app_time_init(void);

/** Microsecond timestamp (ISR safe). */
static inline uint32_t app_time_us(void)
{
    return TIM5->CNT;
}

/** Millisecond timestamp (ISR safe, wraps after ~49 days). */
static inline uint32_t app_time_ms(void)
{
    return HAL_GetTick();
}

/** Timer kernel clock of APB1 timers (TIM2..7, 12..14) in Hz. */
uint32_t app_time_apb1_timer_clock_hz(void);

#endif /* APP_TIME_H */
