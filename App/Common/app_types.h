/**
 * @file    app_types.h
 * @brief   Types and enums shared by several application modules.
 */
#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdbool.h>
#include <stdint.h>

#define APP_MIN(a, b)        (((a) < (b)) ? (a) : (b))
#define APP_MAX(a, b)        (((a) > (b)) ? (a) : (b))
#define APP_CLAMP(v, lo, hi) (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))
#define APP_ARRAY_LEN(a)     (sizeof(a) / sizeof((a)[0]))

/** Throttle source. Numeric values are part of the UART protocol. */
typedef enum {
    THR_SRC_POT    = 0,   /**< onboard potentiometer VR1 (default)          */
    THR_SRC_EXT    = 1,   /**< external e-bike Hall throttle               */
    THR_SRC_REMOTE = 2,   /**< value sent over the ESP link (opt-in)       */
    THR_SRC_COUNT
} thr_src_t;

/** Controller state. Numeric values are part of the UART protocol. */
typedef enum {
    CTRL_ST_INIT      = 0, /**< inputs settling after boot                  */
    CTRL_ST_WAIT_ZERO = 1, /**< disarmed: throttle must return to zero      */
    CTRL_ST_READY     = 2, /**< armed, output 0                             */
    CTRL_ST_DRIVE     = 3, /**< armed, output > 0                           */
    CTRL_ST_BRAKE     = 4, /**< brake lever pulled: output forced to 0      */
    CTRL_ST_FAULT     = 5, /**< a throttle-cutting fault is active          */
    CTRL_ST_COUNT
} ctrl_state_t;

/** Fault / warning bits ("flt" field of the telemetry). */
#define FLT_BATT_UV       (1UL << 0)   /**< battery undervoltage      (cut) */
#define FLT_BATT_OV       (1UL << 1)   /**< battery overvoltage       (cut) */
#define FLT_OVERCURRENT   (1UL << 2)   /**< current above limit       (cut) */
#define FLT_THROTTLE      (1UL << 3)   /**< ext throttle out of range (cut) */
#define FLT_MODULE        (1UL << 4)   /**< SNR8503M reports a fault  (cut) */
#define FLT_HALL          (1UL << 5)   /**< Hall tap invalid state   (warn) */
#define FLT_ADC           (1UL << 6)   /**< ADC stalled / misconfig.  (cut) */
#define FLT_REMOTE_LINK   (1UL << 7)   /**< remote throttle timeout   (cut) */
#define FLT_SENSOR_NOISE  (1UL << 8)   /**< FG/Hall interrupt storm  (warn) */
#define FLT_WDT_RESET     (1UL << 9)   /**< last reset by watchdog   (info) */
#define FLT_EEPROM        (1UL << 10)  /**< settings load/save error (info) */

/** Faults that force the throttle output to zero. */
#define FLT_CUT_MASK  (FLT_BATT_UV | FLT_BATT_OV | FLT_OVERCURRENT | FLT_THROTTLE | \
                       FLT_MODULE | FLT_ADC | FLT_REMOTE_LINK)

/** Who issued a command (for logging). */
typedef enum {
    ORIGIN_LCD   = 0,
    ORIGIN_ESP   = 1,
    ORIGIN_RS232 = 2,
    ORIGIN_BOOT  = 3,
} cmd_origin_t;

const char *app_src_name(thr_src_t src);
const char *app_state_name(ctrl_state_t st);
const char *app_origin_name(cmd_origin_t origin);
/** SNR8503M fault name for an FG blink code (manual section 6.1). */
const char *app_module_fault_name(uint8_t code);
/** Writes a short space separated list of active fault names. */
void app_fault_string(uint32_t faults, uint8_t module_code, char *buf, uint32_t cap);

#endif /* APP_TYPES_H */
