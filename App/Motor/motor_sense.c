/**
 * @file    motor_sense.c
 * @brief   FG / Hall edge capture with 1 us timestamps (TIM5) in the EXTI
 *          interrupts, evaluation in the control task.
 */
#include "motor_sense.h"

#include "main.h"
#include "config.h"
#include "app_crit.h"
#include "app_time.h"
#include "app_types.h"
#include "log.h"

#define FG_EXTI_LINE    ((uint32_t)MOTOR_FG_Pin)
#define HALL_EXTI_LINES ((uint32_t)(HALL_A_Pin | HALL_B_Pin | HALL_C_Pin))

#define US(ms) ((uint32_t)(ms) * 1000UL)

/* ----------------------------- FG state (ISR) ----------------------------- */
typedef struct {
    uint32_t last_edge_us;
    uint32_t last_rise_us;
    uint32_t period_us;
    uint32_t rise_total;
    uint32_t edges_cycle;     /* edges since last update (noise guard) */
    bool     rise_valid;
    /* fault blink decoder */
    uint8_t  pulses;          /* 200 ms low pulses in the current group */
    uint8_t  cand_code;
    uint8_t  cand_count;
    uint8_t  code;            /* confirmed */
    uint32_t code_seen_us;    /* time of the last group confirming code */
} fg_state_t;

static volatile fg_state_t s_fg;

/* ---------------------------- Hall state (ISR) ---------------------------- */
#define HALL_HIST 7U  /* 6 transitions = 1 electrical revolution */
typedef struct {
    uint8_t  state;
    bool     seen;
    uint32_t edges_cycle;
    uint32_t transitions;
    uint32_t t_us[HALL_HIST];
} hall_state_t;

static volatile hall_state_t s_hall;

/* ---------------------------- task-side state ----------------------------- */
static uint32_t s_fg_masked_until_ms;
static bool     s_fg_masked;
static bool     s_hall_masked;   /* stays false when the Hall taps are off */
#if CFG_HALL_TAP_ENABLE
static uint32_t s_hall_masked_until_ms;
#endif
static uint8_t  s_reported_code;

static inline uint8_t read_hall_pins(void)
{
    uint32_t idr = HALL_A_GPIO_Port->IDR; /* all three Hall pins are on GPIOG */
    return (uint8_t)(((idr & HALL_A_Pin) ? 1U : 0U) |
                     ((idr & HALL_B_Pin) ? 2U : 0U) |
                     ((idr & HALL_C_Pin) ? 4U : 0U));
}

void motor_sense_init(void)
{
#if !CFG_HALL_TAP_ENABLE
    /* Not wired: mask the EXTI lines and pull the pins down so floating
     * inputs can neither interrupt nor read random states. (The internal
     * pull resistors must stay off when 5 V signals are connected.) */
    EXTI->IMR &= ~HALL_EXTI_LINES;
    EXTI->PR = HALL_EXTI_LINES;
    GPIO_InitTypeDef g = { 0 };
    g.Pin = HALL_A_Pin | HALL_B_Pin | HALL_C_Pin;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(HALL_A_GPIO_Port, &g);
    HAL_NVIC_DisableIRQ(HALL_A_EXTI_IRQn);
#else
    s_hall.state = read_hall_pins();
#endif
}

/* -------------------------------------------------------------------------- */
/* Interrupt handlers                                                         */
/* -------------------------------------------------------------------------- */
void motor_sense_fg_isr(void)
{
    const uint32_t now = app_time_us();
    const bool high = (MOTOR_FG_GPIO_Port->IDR & MOTOR_FG_Pin) != 0U;
    const uint32_t width = now - s_fg.last_edge_us; /* duration of the level that just ended */

    s_fg.last_edge_us = now;
    s_fg.edges_cycle++;

    if (high) {
        /* Rising edge: a LOW phase of 'width' ended. */
        if (s_fg.rise_valid) {
            s_fg.period_us = now - s_fg.last_rise_us;
        }
        s_fg.last_rise_us = now;
        s_fg.rise_valid = true;
        s_fg.rise_total++;

        if (width >= US(CFG_FG_FAULT_PULSE_MIN_MS) && width <= US(CFG_FG_FAULT_PULSE_MAX_MS)) {
            if (s_fg.pulses < 255U) {
                s_fg.pulses++;
            }
        } else {
            /* Ordinary speed pulse: not a fault pattern. */
            s_fg.pulses = 0U;
            s_fg.cand_count = 0U;
        }
    } else {
        /* Falling edge: a HIGH phase of 'width' ended. */
        if (width >= US(CFG_FG_FAULT_GROUP_GAP_MS)) {
            if (s_fg.pulses > 0U) {
                /* A complete group of 'pulses' blinks ended with a long gap. */
                if (s_fg.pulses == s_fg.cand_code) {
                    if (s_fg.cand_count < 255U) {
                        s_fg.cand_count++;
                    }
                } else {
                    s_fg.cand_code = s_fg.pulses;
                    s_fg.cand_count = 1U;
                }
                if (s_fg.cand_count >= CFG_FG_FAULT_CONFIRM_GROUPS) {
                    s_fg.code = s_fg.cand_code;
                    s_fg.code_seen_us = now;
                }
            }
            s_fg.pulses = 0U;
        } else if (width > US(CFG_FG_FAULT_GAP_MAX_MS)) {
            s_fg.pulses = 0U;
            s_fg.cand_count = 0U;
        }
    }
}

void motor_sense_hall_isr(void)
{
    const uint32_t now = app_time_us();
    const uint8_t st = read_hall_pins();

    s_hall.edges_cycle++;
    if (st != s_hall.state) {
        s_hall.state = st;
        s_hall.seen = true;
        s_hall.t_us[s_hall.transitions % HALL_HIST] = now;
        s_hall.transitions++;
    }
}

/* -------------------------------------------------------------------------- */
/* Task side                                                                  */
/* -------------------------------------------------------------------------- */
static void noise_guard(uint32_t now_ms, uint32_t fg_edges, uint32_t hall_edges)
{
    if (s_fg_masked && (int32_t)(now_ms - s_fg_masked_until_ms) >= 0) {
        EXTI->PR = FG_EXTI_LINE;
        EXTI->IMR |= FG_EXTI_LINE;
        s_fg_masked = false;
    } else if (!s_fg_masked && fg_edges > CFG_FG_MAX_EDGES_PER_CYCLE) {
        EXTI->IMR &= ~FG_EXTI_LINE;
        s_fg_masked = true;
        s_fg_masked_until_ms = now_ms + CFG_SENSOR_NOISE_MASK_MS;
        LOG_W("MOT", "FG interrupt storm (%lu edges/cycle) - check FG wiring/ground",
              (unsigned long)fg_edges);
    }

#if CFG_HALL_TAP_ENABLE
    if (s_hall_masked && (int32_t)(now_ms - s_hall_masked_until_ms) >= 0) {
        EXTI->PR = HALL_EXTI_LINES;
        EXTI->IMR |= HALL_EXTI_LINES;
        s_hall_masked = false;
    } else if (!s_hall_masked && hall_edges > CFG_HALL_MAX_EDGES_PER_CYCLE) {
        EXTI->IMR &= ~HALL_EXTI_LINES;
        s_hall_masked = true;
        s_hall_masked_until_ms = now_ms + CFG_SENSOR_NOISE_MASK_MS;
        LOG_W("MOT", "Hall tap interrupt storm (%lu edges/cycle)", (unsigned long)hall_edges);
    }
#else
    (void)hall_edges;
#endif
}

void motor_sense_update(motor_t *out, uint32_t now_ms)
{
    fg_state_t fg;
    hall_state_t hall;
    const uint32_t now_us = app_time_us();

    /* Consistent snapshot of the ISR state; reset per-cycle counters. */
    app_crit_t c = app_crit_enter();
    fg = *(const fg_state_t *)&s_fg;
    hall = *(const hall_state_t *)&s_hall;
    s_fg.edges_cycle = 0U;
    s_hall.edges_cycle = 0U;
    if (s_fg.code != 0U && (now_us - s_fg.code_seen_us) > US(CFG_FG_FAULT_CLEAR_MS)) {
        s_fg.code = 0U; /* module stopped blinking: fault cleared */
        s_fg.cand_count = 0U;
        fg.code = 0U;
    }
    app_crit_exit(c);

    noise_guard(now_ms, fg.edges_cycle, hall.edges_cycle);

    *out = (motor_t){ 0 };
    out->noise = s_fg_masked || s_hall_masked;
    out->module_fault = fg.code;
    out->fg_edges_total = fg.rise_total;
    out->fg_period_us = fg.period_us;

    if (fg.code != s_reported_code) {
        if (fg.code != 0U) {
            LOG_E("MOT", "SNR8503M fault code %u: %s", fg.code, app_module_fault_name(fg.code));
        } else {
            LOG_I("MOT", "SNR8503M fault code %u cleared", s_reported_code);
        }
        s_reported_code = fg.code;
    }

    /* ---- speed from FG ---- */
    out->speed_valid = !s_fg_masked && fg.code == 0U;
    const uint32_t since = now_us - fg.last_rise_us;
    if (out->speed_valid && fg.rise_valid && fg.period_us > 0U && since < US(CFG_FG_TIMEOUT_MS)) {
        /* While decelerating no new edge arrives: use the elapsed time as a
         * lower bound for the period so the speed decays smoothly to 0. */
        const uint32_t eff = APP_MAX(fg.period_us, since);
        const uint64_t rpm = 60000000ULL / ((uint64_t)eff * CFG_MOTOR_POLE_PAIRS);
        const uint64_t dkmh = (3600000ULL * CFG_WHEEL_CIRCUMFERENCE_MM) /
                              ((uint64_t)eff * CFG_MOTOR_POLE_PAIRS * CFG_MOTOR_GEAR_RATIO_X100);
        out->motor_rpm = (uint16_t)APP_MIN(rpm, 65535ULL);
        out->speed_dkmh = (uint16_t)APP_MIN(dkmh, 65535ULL);
    }

    /* ---- Hall taps ---- */
    out->hall_enabled = (CFG_HALL_TAP_ENABLE != 0);
#if CFG_HALL_TAP_ENABLE
    out->hall_seen = hall.seen;
    out->hall_state = hall.state;
    out->hall_invalid = hall.seen && (hall.state == 0U || hall.state == 7U);
    if (hall.transitions >= HALL_HIST) {
        const uint32_t last = hall.t_us[(hall.transitions - 1U) % HALL_HIST];
        const uint32_t first = hall.t_us[(hall.transitions - HALL_HIST) % HALL_HIST];
        const uint32_t elec_period = last - first; /* 6 transitions */
        if (elec_period > 0U && (now_us - last) < US(CFG_FG_TIMEOUT_MS)) {
            const uint32_t eff = APP_MAX(elec_period, now_us - last);
            out->hall_rpm = (uint16_t)APP_MIN(60000000ULL / ((uint64_t)eff * CFG_MOTOR_POLE_PAIRS),
                                              65535ULL);
        }
    }
#else
    (void)hall;
#endif
}
