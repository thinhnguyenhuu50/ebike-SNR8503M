/**
 * @file    log.h
 * @brief   Non-blocking structured logger.
 *
 * log_write() formats the message on the caller's stack and copies it into a
 * ring of CFG_LOG_SLOTS lines; it never waits for a UART. Two independent
 * readers consume the ring:
 *   - LogTx task  -> RS232 (USART1 / MAX232 / DB9)
 *   - EspLink task -> ESP8266 (forwarded to the web page)
 * A slow reader loses the oldest lines (counted), producers never block.
 *
 * Every line leaves the board as a protocol frame (docs/PROTOCOL.md):
 *   $LOG,<frame-seq>,<uptime-ms>,<level>,<tag>,<message>*<crc16>\r\n
 * Task context only (not from ISRs). Needs ~600 bytes of caller stack.
 */
#ifndef LOG_H
#define LOG_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"
#include "FreeRTOS.h"
#include "task.h"

typedef enum {
    LOG_LVL_DEBUG = 0,
    LOG_LVL_INFO  = 1,
    LOG_LVL_WARN  = 2,
    LOG_LVL_ERROR = 3,
} log_level_t;

#define LOG_TAG_MAX 6U

typedef struct {
    uint32_t seq;                      /**< global line number            */
    uint32_t ms;                       /**< uptime when logged            */
    uint8_t  level;                    /**< log_level_t                   */
    char     tag[LOG_TAG_MAX];         /**< module tag, NUL terminated    */
    char     msg[CFG_LOG_MSG_MAX + 1]; /**< printable ASCII only          */
} log_entry_t;

typedef struct {
    uint32_t     next;   /**< next line number to read          */
    uint32_t     lost;   /**< lines overwritten before reading  */
    TaskHandle_t task;   /**< notified when a line is added     */
} log_reader_t;

void log_write(log_level_t level, const char *tag, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));

#define LOG_D(tag, ...) log_write(LOG_LVL_DEBUG, (tag), __VA_ARGS__)
#define LOG_I(tag, ...) log_write(LOG_LVL_INFO,  (tag), __VA_ARGS__)
#define LOG_W(tag, ...) log_write(LOG_LVL_WARN,  (tag), __VA_ARGS__)
#define LOG_E(tag, ...) log_write(LOG_LVL_ERROR, (tag), __VA_ARGS__)

/** Registers a reader starting at the oldest line still in the ring. At most
 *  two readers are supported. */
void log_reader_attach(log_reader_t *r, TaskHandle_t notify_task);

/** Copies the next unread line into *e. Returns false when none is left. */
bool log_read(log_reader_t *r, log_entry_t *e);

char log_level_char(uint8_t level);

/** FreeRTOS task: drains the log (and periodic telemetry) to RS232. */
void logtx_task(void *argument);

#endif /* LOG_H */
