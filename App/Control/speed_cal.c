/**
 * @file    speed_cal.c
 * @brief   km/h limit -> PWM duty cap from the measured calibration table.
 *
 * The SNR8503M runs open loop: the wheel speed is roughly linear in duty, but
 * it does NOT start at the module's minimum duty (10 %). On the real motor the
 * wheel only starts turning at ~30 % duty, so the old "speed proportional to
 * (duty - 10 %)" assumption gave caps that were far too low (10 km/h limit ->
 * 5.5 km/h). A table of measured points follows the real curve instead.
 */
#include "speed_cal.h"

#include <stddef.h>

#include "config.h"

static const speed_cal_point_t k_cal[] = CFG_SPEED_CAL_TABLE;
#define CAL_N (sizeof(k_cal) / sizeof(k_cal[0]))

_Static_assert(sizeof(k_cal) / sizeof(k_cal[0]) >= 2U,
               "CFG_SPEED_CAL_TABLE needs at least two points");

bool speed_cal_table_valid(void)
{
    for (size_t i = 0U; i < CAL_N; i++) {
        if (k_cal[i].duty_permille < CFG_PWM_DUTY_MIN_PERMILLE ||
            k_cal[i].duty_permille > CFG_PWM_DUTY_MAX_PERMILLE) {
            return false;
        }
        if (i > 0U && (k_cal[i].duty_permille <= k_cal[i - 1U].duty_permille ||
                       k_cal[i].speed_dkmh <= k_cal[i - 1U].speed_dkmh)) {
            return false;
        }
    }
    return true;
}

/** Linear interpolation y(x) through (x0,y0)-(x1,y1), rounded to nearest.
 *  Requires x1 != x0 (guaranteed by speed_cal_table_valid()). */
static int32_t lerp(int32_t x, int32_t x0, int32_t x1, int32_t y0, int32_t y1)
{
    const int32_t num = (x - x0) * (y1 - y0);
    const int32_t den = x1 - x0;
    const int32_t half = (num >= 0) ? den / 2 : -den / 2;
    return y0 + (num + half) / den;
}

uint16_t speed_cal_duty_for_speed(uint16_t speed_dkmh)
{
    /* Segment i..i+1 containing the speed; end segments extrapolate. */
    size_t i = 0U;
    while (i + 2U < CAL_N && speed_dkmh > k_cal[i + 1U].speed_dkmh) {
        i++;
    }
    int32_t duty = lerp((int32_t)speed_dkmh,
                        (int32_t)k_cal[i].speed_dkmh, (int32_t)k_cal[i + 1U].speed_dkmh,
                        (int32_t)k_cal[i].duty_permille, (int32_t)k_cal[i + 1U].duty_permille);
    if (duty < (int32_t)CFG_PWM_DUTY_MIN_PERMILLE) {
        duty = (int32_t)CFG_PWM_DUTY_MIN_PERMILLE;
    }
    if (duty > (int32_t)CFG_PWM_DUTY_MAX_PERMILLE) {
        duty = (int32_t)CFG_PWM_DUTY_MAX_PERMILLE;
    }
    return (uint16_t)duty;
}

uint16_t speed_cal_output_cap(uint8_t max_kmh)
{
    if (!speed_cal_table_valid()) {
        return 0U; /* broken calibration: do not drive at an unknown speed */
    }
    const uint32_t duty = speed_cal_duty_for_speed((uint16_t)(max_kmh * 10U));
    const uint32_t span = CFG_PWM_DUTY_MAX_PERMILLE - CFG_PWM_DUTY_MIN_PERMILLE;
    /* Inverse of output_to_duty(): out = (duty - DMIN) * 1000 / span, rounded. */
    uint32_t cap = ((duty - CFG_PWM_DUTY_MIN_PERMILLE) * 1000U + span / 2U) / span;
    return (uint16_t)((cap > 1000U) ? 1000U : cap);
}

uint16_t speed_cal_full_duty_dkmh(void)
{
    const size_t i = CAL_N - 2U;
    const int32_t v = lerp((int32_t)CFG_PWM_DUTY_MAX_PERMILLE,
                           (int32_t)k_cal[i].duty_permille, (int32_t)k_cal[i + 1U].duty_permille,
                           (int32_t)k_cal[i].speed_dkmh, (int32_t)k_cal[i + 1U].speed_dkmh);
    return (uint16_t)((v < 0) ? 0 : v);
}
