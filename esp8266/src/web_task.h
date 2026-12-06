/**
 * @file    web_task.h
 * @brief   HTTP server (ESPAsyncWebServer) on port 80:
 *
 *   GET  /                 index.html            Cache-Control: no-cache
 *   GET  /style.css?v=N    gzip if accepted      max-age=1 year, immutable
 *   GET  /app.js?v=N       gzip if accepted      max-age=1 year, immutable
 *   GET  /api/state        telemetry + info + ESP status (JSON, no-store)
 *   GET  /api/log          last LOG_HISTORY_LINES log lines (JSON array)
 *   POST /api/maxspeed     form field kmh=<int>  -> 202 {"id":n}
 *   POST /api/console      form field line=<text> -> 202 {"id":n}; the output
 *                          arrives as "log" events, the result as "cmd"
 *   GET  /events           Server-Sent Events: "tel", "log", "cmd"
 */
#pragma once

#include "messages.h"

class TelemetryCache;
class UartRxTask;
class CmdTxTask;

class WebTask : public CoopTask {
public:
    WebTask(TelemetryCache &tel, UartRxTask &rx, CmdTxTask &tx)
        : CoopTask("web", 0), tel_(tel), rx_(rx), tx_(tx) {}

    void begin() override;
    void run(uint32_t nowMs) override;

    /** Writes the /api/state document. */
    size_t stateJson(char *out, size_t cap, uint32_t nowMs) const;

    /** Max-speed range accepted by POST /api/maxspeed (from $INF). */
    int speedMin() const;
    int speedMax() const;

private:
    TelemetryCache &tel_;
    UartRxTask     &rx_;
    CmdTxTask      &tx_;
    uint32_t        lastTelPushMs_ = 0;
    uint32_t        lastTelVersion_ = 0;
    uint32_t        lastStatusPushMs_ = 0;
    bool            fsOk_ = false;
};
