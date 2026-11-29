/**
 * @file    telemetry_cache.h
 * @brief   Keeps the latest STM32 telemetry ($TEL) and device info ($INF)
 *          as ready-to-send JSON documents.
 */
#pragma once

#include "messages.h"

class TelemetryCache : public CoopTask {
public:
    TelemetryCache() : CoopTask("telemetry", 0) {}

    void run(uint32_t nowMs) override;

    /** {"seq":..,"up":..,...} or "{}" before the first frame. */
    const char *telJson() const { return tel_; }
    /** {"seq":..,"fw":"1.0.0","smin":10,...} or "{}". */
    const char *infoJson() const { return info_; }

    /** Incremented on every new telemetry frame. */
    uint32_t version() const { return version_; }
    bool     fresh(uint32_t nowMs) const { return version_ != 0 && (nowMs - lastTelMs_) < TEL_STALE_MS; }
    uint32_t ageMs(uint32_t nowMs) const { return version_ ? nowMs - lastTelMs_ : 0xFFFFFFFFu; }

    /** Allowed max-speed range announced by the STM32 ($INF smin/smax). */
    int speedMin() const { return speedMin_; }
    int speedMax() const { return speedMax_; }

private:
    char     tel_[768] = "{}";
    char     info_[512] = "{}";
    uint32_t version_ = 0;
    uint32_t lastTelMs_ = 0;
    int      speedMin_ = DEFAULT_SPEED_MIN;
    int      speedMax_ = DEFAULT_SPEED_MAX;
};
