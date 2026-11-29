/**
 * @file    log.c
 * @brief   Lock-protected multi-reader log ring (see log.h).
 */
#include "log.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "main.h"
#include "app_crit.h"

#define MAX_READERS 2U

static log_entry_t   s_ring[CFG_LOG_SLOTS];
static uint32_t      s_head;                 /* next line number to write */
static log_reader_t *s_readers[MAX_READERS];

char log_level_char(uint8_t level)
{
    static const char k[] = { 'D', 'I', 'W', 'E' };
    return (level < sizeof(k)) ? k[level] : '?';
}

static void sanitize(char *s)
{
    for (; *s != '\0'; s++) {
        if ((unsigned char)*s < 0x20U || (unsigned char)*s > 0x7EU) {
            *s = '?';
        }
    }
}

void log_write(log_level_t level, const char *tag, const char *fmt, ...)
{
    if ((int)level < CFG_LOG_LEVEL || app_in_isr()) {
        return;
    }

    char msg[CFG_LOG_MSG_MAX + 1];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    if (n < 0) {
        return;
    }
    sanitize(msg);

    char t[LOG_TAG_MAX];
    strncpy(t, (tag != NULL) ? tag : "-", sizeof(t) - 1U);
    t[sizeof(t) - 1U] = '\0';
    sanitize(t);
    for (char *p = t; *p != '\0'; p++) {
        if (*p == ',' || *p == '*') {
            *p = '_'; /* the tag is a protocol field */
        }
    }

    const uint32_t ms = HAL_GetTick();
    app_crit_t c = app_crit_enter();
    log_entry_t *e = &s_ring[s_head % CFG_LOG_SLOTS];
    e->seq = s_head;
    e->ms = ms;
    e->level = (uint8_t)level;
    memcpy(e->tag, t, sizeof(t));
    memcpy(e->msg, msg, sizeof(msg));
    s_head++;
    app_crit_exit(c);

    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        for (uint32_t i = 0; i < MAX_READERS; i++) {
            if (s_readers[i] != NULL && s_readers[i]->task != NULL) {
                xTaskNotifyGive(s_readers[i]->task);
            }
        }
    }
}

void log_reader_attach(log_reader_t *r, TaskHandle_t notify_task)
{
    app_crit_t c = app_crit_enter();
    r->next = (s_head > CFG_LOG_SLOTS) ? (s_head - CFG_LOG_SLOTS) : 0U;
    r->lost = 0U;
    r->task = notify_task;
    for (uint32_t i = 0; i < MAX_READERS; i++) {
        if (s_readers[i] == NULL || s_readers[i] == r) {
            s_readers[i] = r;
            break;
        }
    }
    app_crit_exit(c);
}

bool log_read(log_reader_t *r, log_entry_t *e)
{
    bool got = false;
    app_crit_t c = app_crit_enter();
    const uint32_t head = s_head;
    if ((head - r->next) > CFG_LOG_SLOTS) {
        /* The writer lapped this reader: skip to the oldest valid line. */
        r->lost += (head - r->next) - CFG_LOG_SLOTS;
        r->next = head - CFG_LOG_SLOTS;
    }
    if (r->next != head) {
        *e = s_ring[r->next % CFG_LOG_SLOTS];
        r->next++;
        got = true;
    }
    app_crit_exit(c);
    return got;
}
