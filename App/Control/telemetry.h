/**
 * @file    telemetry.h
 * @brief   Snapshot of the controller state, published by the control task
 *          every cycle and read by the GUI, the ESP link and the console.
 */
#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdbool.h>
#include <stdint.h>

#include "app_types.h"

typedef struct {
    uint32_t uptime_ms;
    uint8_t  state;            /**< ctrl_state_t                          */
    uint8_t  src;              /**< active thr_src_t                      */
    uint8_t  src_requested;    /**< requested thr_src_t                   */
    bool     armed;
    uint16_t demand_permille;  /**< active source after deadband          */
    uint16_t out_permille;     /**< after limiter + ramp                  */
    uint16_t duty_permille;    /**< PWM duty actually applied             */
    uint16_t cap_permille;     /**< open-loop cap from the speed limit    */
    uint16_t gov_permille;     /**< closed-loop governor cap              */
    uint8_t  max_speed_kmh;
    bool     limiting;         /**< limiter reduced the output            */

    bool     speed_valid;
    uint16_t speed_dkmh;
    uint16_t motor_rpm;
    uint32_t fg_edges;

    bool     hall_enabled;
    bool     hall_seen;
    uint8_t  hall_state;
    uint16_t hall_rpm;

    bool     batt_valid;
    uint32_t batt_mv;
    bool     curr_valid;
    int32_t  curr_ma;
    uint16_t vdda_mv;

    bool     brake;
    uint32_t faults;           /**< FLT_* bits                            */
    uint8_t  module_fault;     /**< SNR8503M FG blink code                */

    uint16_t pot_permille;     /**< diagnostics: raw inputs              */
    uint16_t ext_permille;
    uint16_t ext_mv;
} telemetry_t;

void telemetry_publish(const telemetry_t *t);
void telemetry_get(telemetry_t *t);

#endif /* TELEMETRY_H */
