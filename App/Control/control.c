/**
 * @file    control.c
 * @brief   Throttle control loop. See control.h for the signal chain and
 *          docs/FIRMWARE.md for the throttle mapping rationale.
 */
#include "control.h"

#include "cmsis_os.h"
#include "config.h"
#include "app_types.h"
#include "analog_in.h"
#include "board.h"
#include "log.h"
#include "motor_sense.h"
#include "safety.h"
#include "settings.h"
#include "speed_cal.h"
#include "supervisor.h"
#include "telemetry.h"
#include "throttle_out.h"

/* Internal fixed point: 0.01 per mille (0..100000 = 0..100 %). */
#define X100(pm)   ((int32_t)(pm) * 100)

static volatile uint8_t  s_req_src = CFG_DEFAULT_SOURCE;
static volatile uint16_t s_remote_permille;
static volatile uint32_t s_remote_stamp_ms;

typedef struct {
    thr_src_t    active_src;
    bool         armed;
    uint32_t     zero_since_ms;   /* 0 = demand not at zero */
    int32_t      out_x100;        /* ramped output          */
    int32_t      gov_x100;        /* governor cap           */
    ctrl_state_t state;
    uint32_t     faults_prev;
    uint32_t     start_ms;
} ctrl_t;

static ctrl_t s_ctrl;

/* -------------------------------------------------------------------------- */
/* Public API (any task)                                                      */
/* -------------------------------------------------------------------------- */
bool control_request_source(thr_src_t src, cmd_origin_t origin, const char **why)
{
    if (src >= THR_SRC_COUNT) {
        if (why) *why = "invalid source";
        return false;
    }
#if !CFG_ALLOW_REMOTE_THROTTLE
    if (src == THR_SRC_REMOTE) {
        if (why) *why = "remote throttle disabled";
        return false;
    }
#endif
    if (src != (thr_src_t)s_req_src) {
        s_req_src = (uint8_t)src;
        settings_note_source(src);
        LOG_I("CTRL", "source -> %s requested by %s", app_src_name(src), app_origin_name(origin));
    }
    return true;
}

thr_src_t control_get_requested_source(void)
{
    return (thr_src_t)s_req_src;
}

bool control_set_remote_throttle(uint16_t permille)
{
#if CFG_ALLOW_REMOTE_THROTTLE
    if (permille > 1000U) {
        return false;
    }
    s_remote_permille = permille;
    s_remote_stamp_ms = HAL_GetTick();
    return true;
#else
    (void)permille;
    return false;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helpers                                                                    */
/* -------------------------------------------------------------------------- */
static void disarm(const char *why)
{
    if (s_ctrl.armed) {
        LOG_I("CTRL", "disarmed: %s - release throttle to re-arm", why);
    }
    s_ctrl.armed = false;
}

/** Removes the deadband and rescales so the output starts smoothly at 0. */
static uint16_t apply_deadband(uint16_t demand)
{
    if (demand <= CFG_THROTTLE_DEADBAND_PERMILLE) {
        return 0U;
    }
    return (uint16_t)(((uint32_t)(demand - CFG_THROTTLE_DEADBAND_PERMILLE) * 1000U) /
                      (1000U - CFG_THROTTLE_DEADBAND_PERMILLE));
}

/** Maps the ramped throttle output (0..1000) to the PWM duty the SNR8503M
 *  expects: 0 = stopped, otherwise CFG_PWM_DUTY_MIN..CFG_PWM_DUTY_MAX. */
static uint16_t output_to_duty(uint16_t out)
{
    if (out < CFG_OUTPUT_ZERO_PERMILLE) {
        return 0U;
    }
    return (uint16_t)(CFG_PWM_DUTY_MIN_PERMILLE +
                      ((uint32_t)out * (CFG_PWM_DUTY_MAX_PERMILLE - CFG_PWM_DUTY_MIN_PERMILLE)) / 1000U);
}

static int32_t ramp_towards(int32_t cur, int32_t target)
{
    /* rate [permille/s] * dt [ms] / 1000 * 100 (x100 units) = rate * dt / 10 */
    const int32_t up = (int32_t)((CFG_RAMP_UP_PERMILLE_PER_S * CFG_CONTROL_PERIOD_MS) / 10U);
    const int32_t down = (int32_t)((CFG_RAMP_DOWN_PERMILLE_PER_S * CFG_CONTROL_PERIOD_MS) / 10U);
    if (target > cur) {
        return APP_MIN(cur + up, target);
    }
    return APP_MAX(cur - down, target);
}

/** Over-speed governor: only ever lowers the allowed output. */
static void governor_update(const motor_t *m, uint8_t max_kmh)
{
#if CFG_GOV_ENABLE
    if (m->speed_valid) {
        const int32_t over = (int32_t)m->speed_dkmh - (int32_t)max_kmh * 10;
        if (over > 0) {
            /* rate [permille/(km/h s)] * over [0.1 km/h] * dt [ms] -> x100 units */
            s_ctrl.gov_x100 -= (int32_t)CFG_GOV_DOWN_PERMILLE_PER_KMH_S * over *
                               (int32_t)CFG_CONTROL_PERIOD_MS / 100;
        } else if (over < -(int32_t)CFG_GOV_HYST_DKMH) {
            s_ctrl.gov_x100 += (int32_t)(CFG_GOV_UP_PERMILLE_PER_S * CFG_CONTROL_PERIOD_MS / 10U);
        }
    } else {
        /* No trustworthy speed: open-loop cap only, governor relaxes. */
        s_ctrl.gov_x100 += (int32_t)(CFG_GOV_UP_PERMILLE_PER_S * CFG_CONTROL_PERIOD_MS / 10U);
    }
    s_ctrl.gov_x100 = APP_CLAMP(s_ctrl.gov_x100, 0, X100(1000));
#else
    (void)m;
    (void)max_kmh;
    s_ctrl.gov_x100 = X100(1000);
#endif
}

/* -------------------------------------------------------------------------- */
/* Task                                                                       */
/* -------------------------------------------------------------------------- */
void control_task(void *argument)
{
    (void)argument;
    analog_t in;
    motor_t mot;
    telemetry_t tel;

    s_ctrl.active_src = settings_get_boot_source();
    s_req_src = (uint8_t)s_ctrl.active_src;
    s_ctrl.gov_x100 = X100(1000);
    s_ctrl.state = CTRL_ST_INIT;
    s_ctrl.start_ms = HAL_GetTick();
    LOG_I("CTRL", "control loop started, source %s, max %u km/h, PWM %lu Hz",
          app_src_name(s_ctrl.active_src), (unsigned)settings_get_max_speed(),
          (unsigned long)throttle_out_freq_hz());
    if (!speed_cal_table_valid()) {
        LOG_E("CTRL", "CFG_SPEED_CAL_TABLE invalid (order/duty range): output held at 0");
    }

    supervisor_register(HB_CONTROL, CFG_WDG_CONTROL_TIMEOUT_MS);
    uint32_t next = osKernelGetTickCount();

    for (;;) {
        next += CFG_CONTROL_PERIOD_MS;
        if ((int32_t)(next - osKernelGetTickCount()) <= 0) {
            next = osKernelGetTickCount() + 1U; /* overrun: resynchronise */
        }
        (void)osDelayUntil(next);
        supervisor_kick(HB_CONTROL);

        const uint32_t now = HAL_GetTick();
        const bool settled = (now - s_ctrl.start_ms) >= CFG_INPUT_SETTLE_MS;

        /* ---------------- inputs ---------------- */
        analog_in_read(&in);
        motor_sense_update(&mot, now);
        const bool brake = safety_brake_update(now);
        const uint8_t max_kmh = settings_get_max_speed();

        /* ---------------- source selection ---------------- */
        const thr_src_t req = (thr_src_t)s_req_src;
        if (req != s_ctrl.active_src) {
            s_ctrl.active_src = req;
            disarm("throttle source changed");
            s_ctrl.zero_since_ms = 0U;
        }

        uint16_t demand_raw = 0U;
        bool remote_fresh = false;
        switch (s_ctrl.active_src) {
        case THR_SRC_POT:
            demand_raw = in.pot_permille;
            break;
        case THR_SRC_EXT:
            demand_raw = in.ext_in_range ? in.ext_permille : 0U;
            break;
        case THR_SRC_REMOTE:
            remote_fresh = (now - s_remote_stamp_ms) < CFG_REMOTE_TIMEOUT_MS;
            demand_raw = remote_fresh ? s_remote_permille : 0U;
            break;
        default:
            break;
        }
        if (!in.ok) {
            demand_raw = 0U;
        }
        const uint16_t demand = apply_deadband(demand_raw);

        /* ---------------- faults ---------------- */
        const safety_in_t sin = {
            .adc_ok          = in.ok,
            .ext_selected    = (s_ctrl.active_src == THR_SRC_EXT),
            .ext_in_range    = in.ext_in_range,
            .batt_valid      = in.batt_valid,
            .batt_mv         = in.batt_mv,
            .curr_valid      = in.curr_valid,
            .curr_ma         = in.curr_ma,
            .module_fault    = mot.module_fault,
            .hall_enabled    = mot.hall_enabled,
            .hall_invalid    = mot.hall_invalid,
            .sensor_noise    = mot.noise,
            .remote_selected = (s_ctrl.active_src == THR_SRC_REMOTE),
            .remote_fresh    = remote_fresh,
        };
        uint32_t faults = safety_evaluate(&sin, now);
        if (!settled) {
            faults &= ~FLT_ADC; /* ADC restart hold-off at boot: not a fault */
        }
        if (board_reset_cause() == RST_IWDG) {
            faults |= FLT_WDT_RESET;
        }
        if (!settings_storage_ok()) {
            faults |= FLT_EEPROM;
        }
        uint32_t cut_mask = FLT_CUT_MASK;
#if CFG_HALL_FAULT_CUTS
        cut_mask |= FLT_HALL;
#endif
        const bool cut = (faults & cut_mask) != 0U;
        if (faults != s_ctrl.faults_prev) {
            char txt[64];
            app_fault_string(faults, mot.module_fault, txt, sizeof(txt));
            LOG_W("CTRL", "faults: %s", txt);
            s_ctrl.faults_prev = faults;
        }

        /* ---------------- arming interlock ---------------- */
        if (brake) {
#if CFG_REARM_AFTER_BRAKE
            disarm("brake");
#endif
        }
        if (cut) {
            disarm("fault");
        }
        if (demand == 0U) {
            if (s_ctrl.zero_since_ms == 0U) {
                s_ctrl.zero_since_ms = now | 1U;
            }
            if (!s_ctrl.armed && settled && !brake && !cut &&
                (now - s_ctrl.zero_since_ms) >= CFG_ARM_ZERO_TIME_MS) {
                s_ctrl.armed = true;
                LOG_I("CTRL", "armed (source %s)", app_src_name(s_ctrl.active_src));
            }
        } else {
            s_ctrl.zero_since_ms = 0U;
        }

        /* ---------------- speed limit ---------------- */
        const uint32_t cap = speed_cal_output_cap(max_kmh);
        uint32_t target;
        bool limiting = false;
#if CFG_LIMIT_MODE == CFG_LIMIT_MODE_SCALE
        target = ((uint32_t)demand * cap) / 1000U;
#else
        target = APP_MIN((uint32_t)demand, cap);
        limiting = demand > cap;
#endif
        governor_update(&mot, max_kmh);
        const uint32_t gov = (uint32_t)(s_ctrl.gov_x100 / 100);
        if (target > gov) {
            target = gov;
            limiting = true;
        }

        const bool may_drive = settled && s_ctrl.armed && !brake && !cut;
        if (!may_drive) {
            target = 0U;
        }

        /* ---------------- ramp + output ---------------- */
        if (brake || cut || !settled) {
            s_ctrl.out_x100 = 0; /* bypass the ramp */
        } else {
            s_ctrl.out_x100 = ramp_towards(s_ctrl.out_x100, X100(target));
        }
        const uint16_t out = (uint16_t)(s_ctrl.out_x100 / 100);
        const uint16_t duty = output_to_duty(out);

        /* Last line of defence: re-read the brake pin right before writing. */
        if (!may_drive || duty == 0U || safety_brake_pin_active()) {
            if (brake || cut || safety_brake_pin_active()) {
                throttle_out_force_off();
            } else {
                throttle_out_set_duty(0U);
            }
        } else {
            if (throttle_out_is_forced_off()) {
                throttle_out_release();
            }
            throttle_out_set_duty(duty);
        }

        /* ---------------- state + telemetry ---------------- */
        ctrl_state_t st;
        if (!settled) {
            st = CTRL_ST_INIT;
        } else if (brake) {
            st = CTRL_ST_BRAKE;
        } else if (cut) {
            st = CTRL_ST_FAULT;
        } else if (!s_ctrl.armed) {
            st = CTRL_ST_WAIT_ZERO;
        } else if (throttle_out_get_duty() > 0U) {
            st = CTRL_ST_DRIVE;
        } else {
            st = CTRL_ST_READY;
        }
        if (st != s_ctrl.state) {
            LOG_I("CTRL", "state %s -> %s", app_state_name(s_ctrl.state), app_state_name(st));
            s_ctrl.state = st;
        }

        tel = (telemetry_t){
            .uptime_ms       = now,
            .state           = (uint8_t)st,
            .src             = (uint8_t)s_ctrl.active_src,
            .src_requested   = s_req_src,
            .armed           = s_ctrl.armed,
            .demand_permille = demand,
            .out_permille    = out,
            .duty_permille   = throttle_out_get_duty(),
            .cap_permille    = (uint16_t)cap,
            .gov_permille    = (uint16_t)gov,
            .max_speed_kmh   = max_kmh,
            .limiting        = limiting && demand > 0U,
            .speed_valid     = mot.speed_valid,
            .speed_dkmh      = mot.speed_dkmh,
            .motor_rpm       = mot.motor_rpm,
            .fg_edges        = mot.fg_edges_total,
            .hall_enabled    = mot.hall_enabled,
            .hall_seen       = mot.hall_seen,
            .hall_state      = mot.hall_state,
            .hall_rpm        = mot.hall_rpm,
            .batt_valid      = in.batt_valid,
            .batt_mv         = in.batt_mv,
            .curr_valid      = in.curr_valid,
            .curr_ma         = in.curr_ma,
            .vdda_mv         = in.vdda_mv,
            .brake           = brake,
            .faults          = faults,
            .module_fault    = mot.module_fault,
            .pot_permille    = in.pot_permille,
            .ext_permille    = in.ext_permille,
            .ext_mv          = in.ext_mv,
        };
        telemetry_publish(&tel);
    }
}
