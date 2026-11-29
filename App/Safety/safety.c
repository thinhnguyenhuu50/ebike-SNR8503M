/**
 * @file    safety.c
 * @brief   Brake handling and fault evaluation with persistence/hysteresis.
 */
#include "safety.h"

#include "main.h"
#include "config.h"
#include "app_types.h"
#include "throttle_out.h"
#include "log.h"

static volatile bool s_brake_latched;   /* set by the ISR */
static bool          s_brake_active;
static uint32_t      s_release_since;   /* 0 = not timing */

/* Persistence timers (0 = condition not present). */
typedef struct {
    uint32_t since;
    bool     active;
} persist_t;

static persist_t s_uv, s_ov, s_oc, s_thr, s_hall;
static uint32_t  s_oc_clear_since;

/** Returns true once 'cond' has been continuously true for 'time_ms'. */
static bool persist(persist_t *p, bool cond, uint32_t now, uint32_t time_ms)
{
    if (!cond) {
        p->since = 0U;
        return false;
    }
    if (p->since == 0U) {
        p->since = now | 1U; /* never 0 while timing */
    }
    return (now - p->since) >= time_ms;
}

void safety_init(void)
{
    s_brake_latched = safety_brake_pin_active();
    s_brake_active = s_brake_latched;
    if (s_brake_active) {
        throttle_out_force_off();
    }
}

bool safety_brake_pin_active(void)
{
    /* Active LOW: lever switch / Hall brake sensor pulls PD2 to GND. */
    return HAL_GPIO_ReadPin(BRAKE_IN_GPIO_Port, BRAKE_IN_Pin) == GPIO_PIN_RESET;
}

void safety_brake_isr(void)
{
    if (safety_brake_pin_active()) {
        throttle_out_force_off(); /* immediate, before any task runs */
        s_brake_latched = true;
    }
}

bool safety_brake_update(uint32_t now_ms)
{
    if (safety_brake_pin_active()) {
        s_brake_active = true;
        s_release_since = 0U;
    } else if (s_brake_active || s_brake_latched) {
        if (s_release_since == 0U) {
            s_release_since = now_ms | 1U;
        }
        if ((now_ms - s_release_since) >= CFG_BRAKE_RELEASE_DEBOUNCE_MS) {
            s_brake_active = false;
            s_brake_latched = false;
            s_release_since = 0U;
        }
    }
    return s_brake_active || s_brake_latched;
}

uint32_t safety_evaluate(const safety_in_t *in, uint32_t now)
{
    uint32_t f = 0U;

    /* ---- battery under/over-voltage (with hysteresis) ---- */
    if (in->batt_valid) {
        if (s_uv.active) {
            if (in->batt_mv >= CFG_BATT_UV_RECOVER_MV) {
                s_uv.active = false;
                LOG_I("SAFE", "battery undervoltage cleared (%lu mV)", (unsigned long)in->batt_mv);
            }
        } else if (persist(&s_uv, in->batt_mv < CFG_BATT_UV_MV, now, CFG_BATT_FAULT_TIME_MS)) {
            s_uv.active = true;
            LOG_E("SAFE", "battery undervoltage %lu mV < %u mV", (unsigned long)in->batt_mv,
                  (unsigned)CFG_BATT_UV_MV);
        }
        if (s_ov.active) {
            if (in->batt_mv <= CFG_BATT_OV_RECOVER_MV) {
                s_ov.active = false;
                LOG_I("SAFE", "battery overvoltage cleared (%lu mV)", (unsigned long)in->batt_mv);
            }
        } else if (persist(&s_ov, in->batt_mv > CFG_BATT_OV_MV, now, CFG_BATT_FAULT_TIME_MS)) {
            s_ov.active = true;
            LOG_E("SAFE", "battery overvoltage %lu mV > %u mV", (unsigned long)in->batt_mv,
                  (unsigned)CFG_BATT_OV_MV);
        }
    } else {
        s_uv = (persist_t){ 0 };
        s_ov = (persist_t){ 0 };
    }
    if (s_uv.active) {
        f |= FLT_BATT_UV;
    }
    if (s_ov.active) {
        f |= FLT_BATT_OV;
    }

    /* ---- over-current (latched until below half the limit for 1 s) ---- */
    if (in->curr_valid) {
        int32_t mag = (in->curr_ma < 0) ? -in->curr_ma : in->curr_ma;
        if (s_oc.active) {
            if (mag < (int32_t)(CFG_OC_LIMIT_MA / 2U)) {
                if (s_oc_clear_since == 0U) {
                    s_oc_clear_since = now | 1U;
                }
                if ((now - s_oc_clear_since) >= 1000U) {
                    s_oc.active = false;
                    s_oc_clear_since = 0U;
                    LOG_I("SAFE", "overcurrent cleared");
                }
            } else {
                s_oc_clear_since = 0U;
            }
        } else if (persist(&s_oc, mag > (int32_t)CFG_OC_LIMIT_MA, now, CFG_OC_TIME_MS)) {
            s_oc.active = true;
            s_oc_clear_since = 0U;
            LOG_E("SAFE", "overcurrent %ld mA > %u mA", (long)in->curr_ma, (unsigned)CFG_OC_LIMIT_MA);
        }
        if (s_oc.active) {
            f |= FLT_OVERCURRENT;
        }
    }

    /* ---- external throttle signal plausibility (open/short wire) ---- */
    if (in->ext_selected) {
        if (s_thr.active) {
            if (in->ext_in_range) {
                s_thr.active = false;
                LOG_I("SAFE", "external throttle signal back in range");
            }
        } else if (persist(&s_thr, !in->ext_in_range, now, CFG_EXT_THR_FAULT_TIME_MS)) {
            s_thr.active = true;
            LOG_E("SAFE", "external throttle signal out of range (wire open/short?)");
        }
    } else {
        s_thr = (persist_t){ 0 };
    }
    if (s_thr.active) {
        f |= FLT_THROTTLE;
    }

    /* ---- SNR8503M fault reported on FG ---- */
    if (in->module_fault != 0U) {
        f |= FLT_MODULE;
    }

    /* ---- Hall tap plausibility (warning unless configured to cut) ---- */
    if (in->hall_enabled) {
        bool bad = persist(&s_hall, in->hall_invalid, now, CFG_HALL_FAULT_TIME_MS);
        if (bad != s_hall.active) {
            s_hall.active = bad;
            if (bad) {
                LOG_W("SAFE", "Hall sensors report an invalid state (000/111)");
            }
        }
        if (s_hall.active) {
            f |= FLT_HALL;
        }
    }

    if (!in->adc_ok) {
        f |= FLT_ADC;
    }
    if (in->remote_selected && !in->remote_fresh) {
        f |= FLT_REMOTE_LINK;
    }
    if (in->sensor_noise) {
        f |= FLT_SENSOR_NOISE;
    }
    return f;
}
