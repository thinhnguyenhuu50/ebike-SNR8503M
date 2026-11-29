/**
 * @file    control.h
 * @brief   Throttle control loop (100 Hz, highest-but-one priority).
 *
 * Signal chain per cycle:
 *   source (POT / EXT / REMOTE) -> deadband -> arming interlock
 *   -> speed-limit mapping (open-loop cap) -> over-speed governor
 *   -> ramp limiter -> duty mapping (CFG_PWM_DUTY_MIN..MAX) -> TIM3 PWM
 * Brake and cutting faults bypass the ramp and force the PWM low at once.
 */
#ifndef CONTROL_H
#define CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#include "app_types.h"

/** FreeRTOS task entry. */
void control_task(void *argument);

/** Requests a throttle source change. The new source only drives the motor
 *  after its throttle has returned to zero (re-arm). Returns false (and a
 *  reason) if the request is not allowed. Thread safe. */
bool control_request_source(thr_src_t src, cmd_origin_t origin, const char **why);

thr_src_t control_get_requested_source(void);

/** Remote throttle value (THR command). Only accepted when
 *  CFG_ALLOW_REMOTE_THROTTLE is 1; must be refreshed within
 *  CFG_REMOTE_TIMEOUT_MS or the output drops to zero. */
bool control_set_remote_throttle(uint16_t permille);

#endif /* CONTROL_H */
