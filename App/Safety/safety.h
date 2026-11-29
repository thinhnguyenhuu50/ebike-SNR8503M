/**
 * @file    safety.h
 * @brief   Brake input handling and fault evaluation.
 *
 * Brake (PD2, active LOW): the EXTI interrupt forces the PWM low within
 * microseconds of the lever being pulled; the control task then keeps the
 * output at zero until the lever has been released for
 * CFG_BRAKE_RELEASE_DEBOUNCE_MS.
 */
#ifndef SAFETY_H
#define SAFETY_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool     adc_ok;
    bool     ext_selected;     /**< external throttle is the active source */
    bool     ext_in_range;
    bool     batt_valid;
    uint32_t batt_mv;
    bool     curr_valid;
    int32_t  curr_ma;
    uint8_t  module_fault;     /**< SNR8503M FG fault code                */
    bool     hall_enabled;
    bool     hall_invalid;
    bool     sensor_noise;
    bool     remote_selected;
    bool     remote_fresh;
} safety_in_t;

void safety_init(void);

/** EXTI handler for the brake line (ISR context). */
void safety_brake_isr(void);

/** Debounced brake state (task context, once per control cycle). */
bool safety_brake_update(uint32_t now_ms);

/** Raw brake pin level (true = lever pulled). ISR safe. */
bool safety_brake_pin_active(void);

/** Evaluates all fault conditions; returns the FLT_* bitmask. */
uint32_t safety_evaluate(const safety_in_t *in, uint32_t now_ms);

#endif /* SAFETY_H */
