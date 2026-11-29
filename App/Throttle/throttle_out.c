/**
 * @file    throttle_out.c
 * @brief   TIM3 CH1 PWM generation for the SNR8503M throttle input.
 *
 * Mapping (SNR8503M manual: "PWM speed regulation 1-20 kHz, duty 10-100 %"):
 *   duty 0 %                        -> pin held low  -> motor stopped
 *   duty CFG_PWM_DUTY_MIN..MAX      -> minimum .. full speed (done by control)
 * This module only converts a duty in 0.1 % into CCR1 = (ARR+1) * duty / 1000.
 * CCR1 = ARR+1 gives a constant high level (100 %).
 */
#include "throttle_out.h"

#include "config.h"
#include "main.h"
#include "tim.h"
#include "app_crit.h"
#include "app_time.h"

#define OC1M_FORCED_INACTIVE  (TIM_CCMR1_OC1M_2)
#define OC1M_PWM1             (TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1)

static volatile bool     s_forced = true;
static volatile uint16_t s_duty;
static uint32_t          s_period = 1U; /* ARR + 1 */
static uint32_t          s_freq_hz;

static inline void set_oc1m(uint32_t mode)
{
    uint32_t v = TIM3->CCMR1;
    v &= ~TIM_CCMR1_OC1M;
    v |= mode;
    TIM3->CCMR1 = v;
}

void throttle_out_init(void)
{
    const uint32_t clk = app_time_apb1_timer_clock_hz(); /* TIM3 is on APB1 */
    /* Smallest prescaler that keeps ARR within 16 bits. */
    const uint32_t presc = (clk / (CFG_PWM_FREQ_HZ * 65536UL)) + 1U;
    const uint32_t period = clk / (presc * CFG_PWM_FREQ_HZ);

    throttle_out_force_off();

    s_period = period;
    s_freq_hz = clk / (presc * period);
    __HAL_TIM_SET_PRESCALER(&htim3, presc - 1U);
    __HAL_TIM_SET_AUTORELOAD(&htim3, period - 1U);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U);
    htim3.Instance->EGR = TIM_EGR_UG; /* load PSC/ARR/CCR now */

    (void)HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    throttle_out_force_off(); /* stay low until the control task releases */
}

void throttle_out_force_off(void)
{
    /* Two independent measures: compare value 0 (takes effect at the next
     * update event) and "forced inactive" output mode (takes effect now). */
    TIM3->CCR1 = 0U;
    set_oc1m(OC1M_FORCED_INACTIVE);
    s_duty = 0U;
    s_forced = true;
}

void throttle_out_release(void)
{
    app_crit_t c = app_crit_enter();
    if (s_forced) {
        TIM3->CCR1 = 0U;
        set_oc1m(OC1M_PWM1);
        s_duty = 0U;
        s_forced = false;
    }
    app_crit_exit(c);
}

void throttle_out_set_duty(uint16_t permille)
{
    if (permille > 1000U) {
        permille = 1000U;
    }
    app_crit_t c = app_crit_enter();
    if (!s_forced) {
        TIM3->CCR1 = (s_period * permille) / 1000U;
        s_duty = permille;
    }
    app_crit_exit(c);
}

uint16_t throttle_out_get_duty(void)
{
    return s_forced ? 0U : s_duty;
}

bool throttle_out_is_forced_off(void)
{
    return s_forced;
}

void throttle_out_hard_kill(void)
{
    throttle_out_force_off();
    /* THROTTLE_PWM pin -> general purpose output (MODER = 01), driven low. */
    const uint32_t pos = (uint32_t)__builtin_ctz(THROTTLE_PWM_Pin);
    THROTTLE_PWM_GPIO_Port->BSRR = (uint32_t)THROTTLE_PWM_Pin << 16U;
    uint32_t moder = THROTTLE_PWM_GPIO_Port->MODER;
    moder &= ~(3UL << (pos * 2U));
    moder |= (1UL << (pos * 2U));
    THROTTLE_PWM_GPIO_Port->MODER = moder;
}

uint32_t throttle_out_freq_hz(void)
{
    return s_freq_hz;
}
