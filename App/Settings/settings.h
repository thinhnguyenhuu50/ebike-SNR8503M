/**
 * @file    settings.h
 * @brief   Persistent user settings (max speed, optionally throttle source)
 *          in the on-board AT24C512 EEPROM.
 *
 * Two redundant slots (A/B) each hold a CRC-protected record with a sequence
 * number; a save always overwrites the older slot, so a power loss during a
 * write can never destroy the last good value. Writes are deferred until the
 * value has been stable for CFG_SETTINGS_SAVE_DELAY_MS (slider drags do not
 * wear the EEPROM).
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

#include "app_types.h"

/** Loads the settings (call once before the RTOS starts). */
void settings_init(void);

uint8_t settings_get_max_speed(void);

/** Validates (range) and applies a new max speed. Returns false if out of
 *  range (nothing changed). The EEPROM write happens later. */
bool settings_set_max_speed(uint8_t kmh, cmd_origin_t origin);

/** Source restored from EEPROM (or the configured default). */
thr_src_t settings_get_boot_source(void);
/** Records the source for persistence (only used if CFG_PERSIST_SOURCE). */
void settings_note_source(thr_src_t src);

/** Performs a pending EEPROM write if due (Service task, every ~100 ms). */
void settings_service(uint32_t now_ms);

bool settings_save_pending(void);
/** False after a failed EEPROM read/write. */
bool settings_storage_ok(void);

#endif /* SETTINGS_H */
