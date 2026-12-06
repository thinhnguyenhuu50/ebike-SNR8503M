/**
 * @file    speed_cal.h
 * @brief   Open-loop speed limit: converts a km/h limit into the PWM duty that
 *          produces that wheel speed, using the measured calibration table
 *          CFG_SPEED_CAL_TABLE (config.h). Pure functions, host-testable.
 */
#ifndef APP_SPEED_CAL_H
#define APP_SPEED_CAL_H

#include <stdbool.h>
#include <stdint.h>

/** One calibration point: steady no-load wheel speed at a given PWM duty. */
typedef struct {
    uint16_t duty_permille;   /**< PWM duty on VSP/PWM, 0..1000 */
    uint16_t speed_dkmh;      /**< measured speed, 0.1 km/h     */
} speed_cal_point_t;

/** true if the table has >= 2 points, strictly increasing in duty and speed,
 *  and every duty lies within CFG_PWM_DUTY_MIN..MAX. */
bool speed_cal_table_valid(void);

/** PWM duty (permille) expected to give @p speed_dkmh with no load. Piecewise
 *  linear through the table, extrapolated from the end segments, clamped to
 *  CFG_PWM_DUTY_MIN..CFG_PWM_DUTY_MAX. */
uint16_t speed_cal_duty_for_speed(uint16_t speed_dkmh);

/** Throttle-output cap (0..1000, the scale output_to_duty() maps onto
 *  DMIN..DMAX) for a limit of @p max_kmh. 1000 if the limit is at or above
 *  the full-duty speed; 0 if the table is invalid (fail safe). */
uint16_t speed_cal_output_cap(uint8_t max_kmh);

/** Speed at 100 % duty from the table (0.1 km/h), for information frames. */
uint16_t speed_cal_full_duty_dkmh(void);

#endif /* APP_SPEED_CAL_H */
