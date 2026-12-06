/**
 * @file    config.h
 * @brief   Central, user-adjustable configuration of the e-bike throttle
 *          controller firmware (STM32F407ZGT6 + SNR8503M BLDC module).
 *
 * Every value that you may need to tune lives here. Values marked
 * "TODO(verify)" could not be confirmed from the SNR8503M user manual or the
 * dev-board schematic and MUST be checked on your hardware before riding
 * (see docs/ASSUMPTIONS.md and docs/BRINGUP.md).
 *
 * Units are encoded in the macro names:
 *   _MS  milliseconds        _US  microseconds      _HZ  hertz
 *   _MV  millivolts          _MA  milliamps         _OHM ohms
 *   _KMH km/h                _DKMH 0.1 km/h         _PERMILLE 0.1 % (0..1000)
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#if defined(__cplusplus) && !defined(_Static_assert)
#define _Static_assert static_assert   /* allow inclusion from C++ */
#endif

/* ========================================================================== */
/* Firmware identity                                                          */
/* ========================================================================== */
#define CFG_FW_VERSION                  "1.0.0"
#define CFG_PROTOCOL_VERSION            1       /* see docs/PROTOCOL.md */

/* ========================================================================== */
/* Maximum speed setting (LCD + web UI)                                        */
/* ========================================================================== */
#define CFG_MAX_SPEED_MIN_KMH           10      /* lowest selectable limit   */
#define CFG_MAX_SPEED_MAX_KMH           26      /* highest selectable limit  */
#define CFG_MAX_SPEED_DEFAULT_KMH       15      /* used when EEPROM is blank */
#define CFG_MAX_SPEED_STEP_KMH          1       /* +/- button step           */

/* ========================================================================== */
/* Throttle PWM output -> SNR8503M control port pin 8 (VSP/PWM)               */
/* Manual: "PWM speed regulation: frequency 1-20 kHz, duty cycle 10-100 %".   */
/* ========================================================================== */
#define CFG_PWM_FREQ_HZ                 5000U   /* 1000..20000 (manual range)  */
/* Duty that corresponds to "minimum speed" (manual: 10 %).                   */
#define CFG_PWM_DUTY_MIN_PERMILLE       100U    /* TODO(verify) start duty     */
/* Duty that corresponds to "full speed" (manual: 100 %).                     */
#define CFG_PWM_DUTY_MAX_PERMILLE       1000U
/* Ramped throttle output below this is sent as 0 % duty (PWM held low =
 * motor stopped). Must be > 0 so that tiny residues never reach the module. */
#define CFG_OUTPUT_ZERO_PERMILLE        5U

/* ========================================================================== */
/* Throttle inputs                                                            */
/* ========================================================================== */
/* Demand at or below this counts as "throttle closed" (used for arming).     */
#define CFG_THROTTLE_DEADBAND_PERMILLE  30U
/* Throttle must stay closed this long before output is (re-)armed after
 * boot, brake, fault or a source change.                                     */
#define CFG_ARM_ZERO_TIME_MS            200U

/* Onboard potentiometer VR1 (PC1, ratiometric 0..3.3 V): raw 12-bit counts.  */
#define CFG_POT_RAW_MIN                 150U    /* counts treated as 0 %       */
#define CFG_POT_RAW_MAX                 3950U   /* counts treated as 100 %     */

/* External e-bike Hall throttle (PC3) through a resistor divider.
 * Throttle signal (0.8..4.2 V typ.) -> R_TOP -> PC3 -> R_BOT -> GND.        */
#define CFG_EXT_THR_DIV_R_TOP_OHM       10000U
#define CFG_EXT_THR_DIV_R_BOT_OHM       15000U
/* Voltages below are AT THE THROTTLE WIRE (divider already compensated).    */
#define CFG_EXT_THR_MIN_MV              1100U   /* TODO(verify) = 0 %          */
#define CFG_EXT_THR_MAX_MV              3900U   /* TODO(verify) = 100 %        */
/* Outside this window the throttle is considered disconnected/shorted.      */
#define CFG_EXT_THR_FAULT_LOW_MV        400U
#define CFG_EXT_THR_FAULT_HIGH_MV       4700U
#define CFG_EXT_THR_FAULT_TIME_MS       100U

/* ========================================================================== */
/* Throttle ramp-rate limiting                                                */
/* ========================================================================== */
#define CFG_RAMP_UP_PERMILLE_PER_S      500U    /* 0 -> 100 % in 2.0 s         */
#define CFG_RAMP_DOWN_PERMILLE_PER_S    2500U   /* 100 -> 0 % in 0.4 s         */
/* Brake and cutting faults bypass the ramp (output drops to 0 immediately). */

/* ========================================================================== */
/* Speed limiting                                                             */
/* ========================================================================== */
/* The SNR8503M runs open loop by default (manual, "Speed control mode"):
 * duty ~ motor voltage ~ no-load speed, but the wheel only starts turning
 * well above the 10 % minimum duty. The km/h limit is therefore converted
 * into a duty cap through this table of MEASURED points (wheel off the
 * ground, steady speed read on the LCD): { PWM duty permille, speed 0.1 km/h }.
 * Strictly increasing in both columns, >= 2 points. Between points the curve
 * is linear; outside the table the end segments are extrapolated.
 * Re-measure after changing battery voltage, motor or wheel
 * (docs/BRINGUP.md stage 5 step 5).                                          */
#define CFG_SPEED_CAL_TABLE  {     \
        { 445U,  55U },  /* 44.5 % ->  5.5 km/h */ \
        { 620U, 114U },  /* 62.0 % -> 11.4 km/h */ \
        { 790U, 176U },  /* 79.0 % -> 17.6 km/h */ \
        {1000U, 256U },  /* 100 %  -> 25.6 km/h */ \
    }

#define CFG_LIMIT_MODE_SCALE            0       /* full twist = limit speed    */
#define CFG_LIMIT_MODE_CLAMP            1       /* output = min(twist, cap)    */
#define CFG_LIMIT_MODE                  CFG_LIMIT_MODE_SCALE

/* Closed-loop over-speed governor (needs FG speed feedback). It only ever
 * REDUCES the output when the measured speed exceeds the limit.              */
#define CFG_GOV_ENABLE                  1
#define CFG_GOV_DOWN_PERMILLE_PER_KMH_S 400U    /* cut rate per km/h over      */
#define CFG_GOV_UP_PERMILLE_PER_S       150U    /* recovery rate below limit   */
#define CFG_GOV_HYST_DKMH               5U      /* 0.5 km/h recovery hysteresis*/

/* ========================================================================== */
/* Motor / wheel geometry (speed and RPM computation)                         */
/* Manual: "Speed RPM = FG frequency Hz * 60 / pole pairs".                   */
/* ========================================================================== */
#define CFG_MOTOR_POLE_PAIRS            26U     /* calibrated: 26 pole pairs   */
/* Wheel turns = rotor turns / gear ratio. 100 = direct drive (gearless hub). */
#define CFG_MOTOR_GEAR_RATIO_X100       100U    /* TODO(verify)                */
/* Tyre 14 x 2.50 (ETRTO 64-254): pi * (254 + 2 * 64) mm = 1200 mm nominal.
 * A loaded tyre rolls slightly shorter; refine with a roll-out if needed.   */
#define CFG_WHEEL_CIRCUMFERENCE_MM      1200U
/* No FG rising edge for this long -> speed is reported as 0.                 */
#define CFG_FG_TIMEOUT_MS               1500U
/* EXTI storm guard: more edges than this in one control cycle masks the line
 * for CFG_SENSOR_NOISE_MASK_MS and raises a SENSOR_NOISE warning.            */
#define CFG_FG_MAX_EDGES_PER_CYCLE      100U
#define CFG_HALL_MAX_EDGES_PER_CYCLE    200U
#define CFG_SENSOR_NOISE_MASK_MS        100U

/* Optional taps of the motor Hall lines H1/H2/H3 (PG12/PG13/PG14). Leave 0
 * unless the three 47k/100k dividers of docs/PINOUT.md are fitted.           */
#define CFG_HALL_TAP_ENABLE             0
/* Treat an invalid Hall state (000/111) as a throttle-cutting fault. The
 * SNR8503M does its own commutation, so the default is "warning only".      */
#define CFG_HALL_FAULT_CUTS             0
#define CFG_HALL_FAULT_TIME_MS          200U

/* ========================================================================== */
/* SNR8503M fault decoding from the FG line (manual section 6.1):             */
/* N low pulses of 200 ms, then 2 s high. N = fault code.                     */
/* ========================================================================== */
#define CFG_FG_FAULT_PULSE_MIN_MS       120U
#define CFG_FG_FAULT_PULSE_MAX_MS       300U
#define CFG_FG_FAULT_GAP_MAX_MS         800U    /* high gap inside a group     */
#define CFG_FG_FAULT_GROUP_GAP_MS       1500U   /* high gap that ends a group  */
#define CFG_FG_FAULT_CONFIRM_GROUPS     2U      /* identical groups to accept  */
#define CFG_FG_FAULT_CLEAR_MS           9000U   /* no group seen -> fault gone */

/* ========================================================================== */
/* Brake input (PD2, ACTIVE LOW, internal pull-up)                            */
/* ========================================================================== */
#define CFG_BRAKE_RELEASE_DEBOUNCE_MS   50U
/* 1: after the brake is released the throttle must return to zero before
 *    the motor can be driven again (recommended).                            */
#define CFG_REARM_AFTER_BRAKE           1

/* ========================================================================== */
/* Battery voltage sense (PA5): B+ -> R_TOP -> PA5 -> R_BOT -> GND            */
/* ========================================================================== */
#define CFG_BATT_SENSE_ENABLE           0
#define CFG_BATT_DIV_R_TOP_OHM          100000U
#define CFG_BATT_DIV_R_BOT_OHM          5600U   /* max ~62 V measurable        */
/* Below this the divider is assumed unconnected (no UV/OV evaluation).      */
#define CFG_BATT_PRESENT_MIN_MV         5000U
/* Defaults for a 36 V (10S Li-ion) pack. TODO(verify) for your battery.      */
#define CFG_BATT_UV_MV                  31000U  /* 3.10 V/cell                 */
#define CFG_BATT_UV_RECOVER_MV          33000U
#define CFG_BATT_OV_MV                  44000U  /* 4.40 V/cell                 */
#define CFG_BATT_OV_RECOVER_MV          43000U
#define CFG_BATT_FAULT_TIME_MS          500U

/* ========================================================================== */
/* Optional motor/battery current sensor (PA4), e.g. ACS758-050B + divider.   */
/* The SNR8503M does not expose current on its control port.                  */
/* ========================================================================== */
#define CFG_CURRENT_SENSE_ENABLE        0
#define CFG_CURR_ZERO_MV                1667U   /* ADC-pin voltage at 0 A      */
#define CFG_CURR_UV_PER_A               26667U  /* ADC-pin microvolts per amp  */
#define CFG_OC_LIMIT_MA                 25000U  /* module: 20 A cont., 50 A max*/
#define CFG_OC_TIME_MS                  100U

/* ========================================================================== */
/* Throttle source selection                                                  */
/* ========================================================================== */
/* 0 = onboard potentiometer (default per requirements), 1 = external.        */
#define CFG_DEFAULT_SOURCE              0
/* 0: always boot with CFG_DEFAULT_SOURCE. 1: restore last source from EEPROM.*/
#define CFG_PERSIST_SOURCE              0
/* Remote throttle via the ESP link ("$CMD,..,THR,.."). Disabled by default:
 * anybody on the Wi-Fi could otherwise spin the motor.                       */
#define CFG_ALLOW_REMOTE_THROTTLE       0
#define CFG_REMOTE_TIMEOUT_MS           500U    /* dead-man: refresh period    */

/* ========================================================================== */
/* Task timing                                                                */
/* ========================================================================== */
#define CFG_CONTROL_PERIOD_MS           10U     /* control loop: 100 Hz        */
#define CFG_INPUT_SETTLE_MS             100U    /* ADC settle time after boot  */
#define CFG_GUI_REFRESH_MS              100U
#define CFG_TEL_ESP_PERIOD_MS           100U    /* telemetry to ESP8266        */
#define CFG_TEL_RS232_PERIOD_MS         1000U   /* telemetry on RS232, 0 = off */
#define CFG_INFO_PERIOD_MS              5000U   /* $INF frame period           */

/* ========================================================================== */
/* ESP8266 link (USART2 <-> ESP-12E UART0)                                    */
/* ========================================================================== */
/* The ESP firmware drives ESP12_BUSY (PF9) high once it is ready. While it is
 * low the STM32 does not transmit and releases its TX pin (lets the CH340
 * flash the ESP through SW2 without contention).                             */
#define CFG_ESP_TX_ONLY_WHEN_READY      1
#define CFG_ESP_LINK_TIMEOUT_MS         3000U   /* no valid frame -> link down */
/* Power-cycle the ESP (PF10) when no frame was received for this long.
 * 0 disables. Has no effect while the ESP is powered from its USB port.     */
#define CFG_ESP_POWERCYCLE_AFTER_MS     60000U
#define CFG_ESP_POWER_OFF_MS            500U
/* 1: accept console command lines from the web page ($CMD CON,<line>), so
 * help/status/fg/tasks/... can be used from a phone instead of RS232. The
 * same rules apply as on RS232 (e.g. "reboot" is refused while driving).    */
#define CFG_ALLOW_WEB_CONSOLE           1

/* ========================================================================== */
/* Watchdog / supervisor                                                      */
/* ========================================================================== */
/* Control task heartbeat timeout: PWM is cut immediately, then the IWDG
 * (configured in CubeMX, ~1 s) resets the MCU.                               */
#define CFG_WDG_CONTROL_TIMEOUT_MS      100U
#define CFG_WDG_TASK_TIMEOUT_MS         3000U   /* other monitored tasks       */
#define CFG_SUPERVISOR_PERIOD_MS        20U
/* 1: stop the IWDG while the core is halted by a debugger. Keep 0 for
 * safety: a halted CPU then still gets reset and the throttle drops to 0.   */
#define CFG_DEBUG_FREEZE_IWDG           0

/* ========================================================================== */
/* Settings persistence (AT24C512 on I2C1)                                    */
/* ========================================================================== */
#define CFG_EEPROM_I2C_ADDR             0xA0U
/* Two redundant 128-byte pages (A/B). Addresses 0..14 hold the touch-panel
 * calibration and 0xFFFF the at24c driver check byte: do not overlap them. */
#define CFG_EEPROM_SETTINGS_ADDR_A      0x0100U
#define CFG_EEPROM_SETTINGS_ADDR_B      0x0180U
/* Write only after the value has been stable this long (EEPROM wear).       */
#define CFG_SETTINGS_SAVE_DELAY_MS      1500U

/* ========================================================================== */
/* Logging (RS232 = USART1 via MAX232, and forwarded to the ESP8266)          */
/* ========================================================================== */
#define CFG_LOG_LEVEL                   1       /* 0=DBG 1=INF 2=WRN 3=ERR     */
#define CFG_LOG_SLOTS                   48U     /* ring buffer lines           */
#define CFG_LOG_MSG_MAX                 100U    /* chars per message           */

/* ========================================================================== */
/* Compile-time sanity checks                                                 */
/* ========================================================================== */
_Static_assert(CFG_MAX_SPEED_MIN_KMH >= 1 && CFG_MAX_SPEED_MIN_KMH < CFG_MAX_SPEED_MAX_KMH,
               "max speed range invalid");
_Static_assert(CFG_MAX_SPEED_DEFAULT_KMH >= CFG_MAX_SPEED_MIN_KMH &&
               CFG_MAX_SPEED_DEFAULT_KMH <= CFG_MAX_SPEED_MAX_KMH,
               "default max speed outside range");
_Static_assert(CFG_MAX_SPEED_MAX_KMH <= 99, "GUI/protocol assume 2-digit km/h");
_Static_assert(CFG_PWM_FREQ_HZ >= 1000U && CFG_PWM_FREQ_HZ <= 20000U,
               "SNR8503M accepts 1..20 kHz PWM");
_Static_assert(CFG_PWM_DUTY_MIN_PERMILLE < CFG_PWM_DUTY_MAX_PERMILLE &&
               CFG_PWM_DUTY_MAX_PERMILLE <= 1000U, "duty range invalid");
_Static_assert(CFG_POT_RAW_MIN < CFG_POT_RAW_MAX && CFG_POT_RAW_MAX <= 4095U, "pot range");
_Static_assert(CFG_EXT_THR_FAULT_LOW_MV < CFG_EXT_THR_MIN_MV &&
               CFG_EXT_THR_MIN_MV < CFG_EXT_THR_MAX_MV &&
               CFG_EXT_THR_MAX_MV < CFG_EXT_THR_FAULT_HIGH_MV, "ext throttle window");
_Static_assert(CFG_THROTTLE_DEADBAND_PERMILLE < 200U, "deadband too large");
_Static_assert(CFG_MOTOR_POLE_PAIRS > 0U && CFG_MOTOR_GEAR_RATIO_X100 > 0U &&
               CFG_WHEEL_CIRCUMFERENCE_MM > 0U, "motor geometry");
_Static_assert(CFG_BATT_UV_MV < CFG_BATT_UV_RECOVER_MV &&
               CFG_BATT_OV_RECOVER_MV < CFG_BATT_OV_MV &&
               CFG_BATT_UV_RECOVER_MV < CFG_BATT_OV_RECOVER_MV, "battery thresholds");
_Static_assert(CFG_DEFAULT_SOURCE == 0 || CFG_DEFAULT_SOURCE == 1, "default source");
_Static_assert(CFG_CONTROL_PERIOD_MS >= 2U && CFG_CONTROL_PERIOD_MS <= 50U, "control period");
_Static_assert(CFG_EEPROM_SETTINGS_ADDR_A % 128U == 0U && CFG_EEPROM_SETTINGS_ADDR_B % 128U == 0U,
               "settings slots must be page aligned");
_Static_assert(CFG_LOG_MSG_MAX >= 40U && CFG_LOG_MSG_MAX <= 160U, "log line size");

#endif /* APP_CONFIG_H */
