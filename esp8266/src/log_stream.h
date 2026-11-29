/**
 * @file    log_stream.h
 * @brief   Buffers the STM32 debug log ($LOG frames): keeps the last
 *          LOG_HISTORY_LINES lines for GET /api/log and queues every new line
 *          for live streaming over Server-Sent Events.
 */
#pragma once

#include "messages.h"

class LogStream : public CoopTask {
public:
    LogStream() : CoopTask("log", 0) {}

    void run(uint32_t nowMs) override;

    /** Prints the history as a JSON array (oldest first). */
    void printHistoryJson(Print &out) const;

    uint32_t lines() const { return total_; }

    /** Adds a line generated on the ESP itself (tag "ESP"). */
    void addLocal(char level, const char *message);

private:
    void add(const char *json);

    char     hist_[LOG_HISTORY_LINES][LOG_JSON_MAX] = {};
    size_t   next_ = 0;
    size_t   count_ = 0;
    uint32_t total_ = 0;
};

extern LogStream logStream;
