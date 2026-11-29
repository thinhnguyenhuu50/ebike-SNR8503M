/**
 * @file    app_time.c
 * @brief   1 MHz free-running TIM5 time base (configured by CubeMX as
 *          "Internal clock, prescaler 84-1, period 0xFFFFFFFF"; the prescaler
 *          is recomputed here from the real clock tree so the time base stays
 *          correct even if the RCC settings change).
 */
#include "app_time.h"
#include "tim.h"

uint32_t app_time_apb1_timer_clock_hz(void)
{
    uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();
    /* RM0090 6.2: if the APB prescaler is not 1, timer clocks run at 2x PCLK. */
    if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1) {
        pclk1 *= 2U;
    }
    return pclk1;
}

void app_time_init(void)
{
    uint32_t psc = (app_time_apb1_timer_clock_hz() / 1000000U) - 1U;

    __HAL_TIM_SET_PRESCALER(&htim5, psc);
    __HAL_TIM_SET_AUTORELOAD(&htim5, 0xFFFFFFFFU);
    /* Load the new prescaler immediately (update event), then start. */
    htim5.Instance->EGR = TIM_EGR_UG;
    __HAL_TIM_SET_COUNTER(&htim5, 0U);
    (void)HAL_TIM_Base_Start(&htim5);
}
