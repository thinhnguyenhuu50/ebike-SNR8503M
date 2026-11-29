/**
 * @file    throttle_out.h
 * @brief   Throttle PWM to the SNR8503M VSP/PWM input (TIM3 CH1, PC6).
 *
 * The output starts "forced off" (channel forced to its inactive = low level)
 * and only the control task may release it once all safety conditions are met.
 * Any context - including ISRs and CPU fault handlers - can force it off.
 */
#ifndef THROTTLE_OUT_H
#define THROTTLE_OUT_H

#include <stdbool.h>
#include <stdint.h>

/** Configures frequency from CFG_PWM_FREQ_HZ, 0 % duty, forced off. */
void throttle_out_init(void);

/** Sets the duty in 0.1 % (0..1000). Ignored (output stays low) while forced
 *  off. Task context only. */
void throttle_out_set_duty(uint16_t permille);

/** Duty currently applied (0 while forced off). */
uint16_t throttle_out_get_duty(void);

/** Immediately drives the PWM pin low and blocks further duty updates.
 *  ISR safe, idempotent. */
void throttle_out_force_off(void);

/** Re-enables PWM generation (duty 0). Task context, control task only. */
void throttle_out_release(void);

bool throttle_out_is_forced_off(void);

/** Last-resort kill for fault handlers: force off AND switch PC6 to a plain
 *  GPIO output driven low. Never undone (the MCU resets afterwards). */
void throttle_out_hard_kill(void);

/** Actual PWM frequency after prescaler rounding. */
uint32_t throttle_out_freq_hz(void);

#endif /* THROTTLE_OUT_H */
