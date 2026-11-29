/**
 * @file    motor_sense.h
 * @brief   Motor feedback from the SNR8503M:
 *          - FG output (control port pin 9, PC7): speed and fault codes
 *          - optional taps of the motor Hall lines H1/H2/H3 (PG12/13/14)
 *
 * SNR8503M manual (sections 2 and 6.1):
 *   normal operation: RPM = FG frequency [Hz] * 60 / pole pairs
 *   standby:          FG low
 *   fault N:          N low pulses of 200 ms, then 2 s high, repeating
 */
#ifndef MOTOR_SENSE_H
#define MOTOR_SENSE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool     speed_valid;      /**< FG usable (no noise mask, no fault code)  */
    uint16_t motor_rpm;        /**< rotor RPM from FG                         */
    uint16_t speed_dkmh;       /**< road speed in 0.1 km/h                    */
    uint32_t fg_period_us;     /**< last full FG period                       */
    uint32_t fg_edges_total;   /**< rising edges since boot (calibration)     */
    uint8_t  module_fault;     /**< confirmed SNR8503M fault code, 0 = none   */
    bool     noise;            /**< interrupt storm seen, line masked         */

    bool     hall_enabled;     /**< CFG_HALL_TAP_ENABLE                       */
    bool     hall_seen;        /**< at least one transition observed          */
    uint8_t  hall_state;       /**< H3:H2:H1 bits, 1..6 valid                 */
    bool     hall_invalid;     /**< state is 000 or 111                       */
    uint16_t hall_rpm;         /**< rotor RPM from Hall transitions           */
} motor_t;

/** Disables the Hall EXTI lines when the taps are not enabled. */
void motor_sense_init(void);

/** EXTI handlers (called from HAL_GPIO_EXTI_Callback). */
void motor_sense_fg_isr(void);
void motor_sense_hall_isr(void);

/** Periodic bookkeeping + snapshot (control task, every cycle). */
void motor_sense_update(motor_t *out, uint32_t now_ms);

#endif /* MOTOR_SENSE_H */
