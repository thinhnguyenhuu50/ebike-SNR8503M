/**
 * @file    log_stream.cpp
 */
#include "log_stream.h"

#include <stdio.h>
#include <string.h>

void LogStream::add(const char *json)
{
    strncpy(hist_[next_], json, LOG_JSON_MAX - 1);
    hist_[next_][LOG_JSON_MAX - 1] = '\0';
    next_ = (next_ + 1) % LOG_HISTORY_LINES;
    if (count_ < LOG_HISTORY_LINES) count_++;
    total_++;

    LogJson item;
    strncpy(item.json, json, sizeof(item.json) - 1);
    item.json[sizeof(item.json) - 1] = '\0';
    sseLogQueue.pushOverwrite(item);  // browsers that fall behind lose old lines
}

void LogStream::run(uint32_t nowMs)
{
    (void)nowMs;
    LineMsg m;
    char json[LOG_JSON_MAX];
    // Limit the work per pass; the queue absorbs bursts.
    for (int i = 0; i < 4 && logQueue.pop(m); i++) {
        if (link::logToJson(m.fields, json, sizeof(json))) {
            add(json);
        }
    }
}

void LogStream::addLocal(char level, const char *message)
{
    char json[LOG_JSON_MAX];
    size_t len = 0;
    int n = snprintf(json, sizeof(json), "{\"t\":%lu,\"l\":\"%c\",\"g\":\"ESP\",\"m\":\"",
                     static_cast<unsigned long>(millis()), level);
    if (n < 0 || static_cast<size_t>(n) >= sizeof(json)) return;
    len = static_cast<size_t>(n);
    if (!link::jsonEscape(message, json, sizeof(json) - 3, len)) json[len] = '\0';
    strcat(json, "\"}");
    add(json);
}

void LogStream::printHistoryJson(Print &out) const
{
    out.print('[');
    const size_t first = (next_ + LOG_HISTORY_LINES - count_) % LOG_HISTORY_LINES;
    for (size_t i = 0; i < count_; i++) {
        if (i > 0) out.print(',');
        out.print(hist_[(first + i) % LOG_HISTORY_LINES]);
    }
    out.print(']');
}
