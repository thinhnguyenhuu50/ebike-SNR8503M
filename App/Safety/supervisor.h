/**
 * @file    supervisor.h
 * @brief   Task heartbeat monitor and independent-watchdog (IWDG) feeder.
 *
 * The supervisor runs at the highest application priority. The IWDG is only
 * refreshed while every registered task has checked in within its timeout.
 * A stalled control task additionally gets its PWM cut immediately.
 */
#ifndef SUPERVISOR_H
#define SUPERVISOR_H

#include <stdint.h>

typedef enum {
    HB_CONTROL = 0,
    HB_ESPLINK,
    HB_LOGTX,
    HB_GUI,
    HB_SERVICE,
    HB_COUNT
} hb_id_t;

/** Starts monitoring a task (call from that task once it enters its loop). */
void supervisor_register(hb_id_t id, uint32_t timeout_ms);

/** Heartbeat from the task's main loop. */
void supervisor_kick(hb_id_t id);

/** FreeRTOS task entry. */
void supervisor_task(void *argument);

#endif /* SUPERVISOR_H */
