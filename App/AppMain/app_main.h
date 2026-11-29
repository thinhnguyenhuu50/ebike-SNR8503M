/**
 * @file    app_main.h
 * @brief   Application entry points called from the CubeMX generated code
 *          (only inside USER CODE sections, so regeneration keeps them):
 *
 *   main.c      USER CODE BEGIN 2            -> app_preinit()
 *   freertos.c  USER CODE BEGIN RTOS_THREADS -> app_rtos_init()
 *   freertos.c  StartTask_LedBlinking        -> app_led_period_ms()
 */
#ifndef APP_MAIN_H
#define APP_MAIN_H

#include <stdint.h>

/** Hardware/application init before the scheduler: PWM forced low, time base,
 *  brake state, settings from EEPROM, ADC DMA, UART reception. */
void app_preinit(void);

/** Creates the application tasks and RTOS objects (before osKernelStart). */
void app_rtos_init(void);

/** Debug LED blink half-period: 1000 ms normal, 250 ms on fault/brake. */
uint32_t app_led_period_ms(void);

#endif /* APP_MAIN_H */
