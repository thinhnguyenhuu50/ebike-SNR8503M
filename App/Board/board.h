/**
 * @file    board.h
 * @brief   Board-level services: reset cause, crash records, CPU fault
 *          handling, watchdog, I2C bus lock and the ESP-12E control lines.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "main.h"

typedef enum {
    RST_UNKNOWN = 0,
    RST_POWER_ON,
    RST_BROWN_OUT,
    RST_PIN,
    RST_SOFTWARE,
    RST_IWDG,
    RST_WWDG,
    RST_LOW_POWER,
} reset_cause_t;

typedef enum {
    BOARD_FAULT_NMI = 1,
    BOARD_FAULT_HARD,
    BOARD_FAULT_MEM,
    BOARD_FAULT_BUS,
    BOARD_FAULT_USAGE,
    BOARD_FAULT_STACK_OVERFLOW,
    BOARD_FAULT_MALLOC,
    BOARD_FAULT_ERROR_HANDLER,
    BOARD_FAULT_SUPERVISOR,
} board_fault_t;

/** Early init (before the RTOS): reads/clears reset flags, picks up a crash
 *  record left by the previous run, configures the debug freeze bits. */
void board_preinit(void);

/** Creates the RTOS objects of this module (I2C mutex). */
void board_rtos_init(void);

reset_cause_t board_reset_cause(void);
const char   *board_reset_cause_name(reset_cause_t cause);

/** Formats the crash record of the previous run (if any) into buf.
 *  Returns false when the previous reset was not caused by a crash. */
bool board_previous_crash(char *buf, size_t cap);

/** Called from fault handlers/hooks: cuts the throttle PWM at register level,
 *  stores a crash record that survives the reset, then resets the MCU
 *  (or returns when a debugger is attached so the fault can be inspected). */
void board_cpu_fault(board_fault_t type, const char *task_name);

void board_wdg_refresh(void);

/** Serialises access to I2C1 (EEPROM) between tasks. No-op before the
 *  scheduler starts. */
void board_i2c_lock(void);
void board_i2c_unlock(void);

/** Unsticks I2C1 after a failed transfer (call with the I2C lock held):
 *  de-initialises the peripheral, clocks up to 9 SCL pulses until the slave
 *  releases SDA, generates a STOP, resets I2C1 through RCC and re-initialises
 *  it (STM32F4 errata 2.14.7 procedure). */
void board_i2c_recover(void);

/** ESP12_BUSY (PF9) is driven high by the ESP firmware when it is ready. */
bool board_esp_ready(void);
/** ESP12_PWR (PF10): true = ESP powered (default after reset). */
void board_esp_power(bool on);

#endif /* BOARD_H */
