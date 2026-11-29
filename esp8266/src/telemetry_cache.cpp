/**
 * @file    telemetry_cache.cpp
 */
#include "telemetry_cache.h"

#include <stdlib.h>
#include <string.h>

/** Extracts an integer value "key=<int>" from a k=v list. */
static bool findInt(const char *kv, const char *key, int &out)
{
    const size_t kl = strlen(key);
    const char *p = kv;
    while (p != nullptr && *p != '\0') {
        if (strncmp(p, key, kl) == 0 && p[kl] == '=') {
            char *end = nullptr;
            long v = strtol(p + kl + 1, &end, 10);
            if (end != p + kl + 1 && (*end == ',' || *end == '\0')) {
                out = static_cast<int>(v);
                return true;
            }
            return false;
        }
        p = strchr(p, ',');
        if (p != nullptr) p++;
    }
    return false;
}

void TelemetryCache::run(uint32_t nowMs)
{
    LineMsg m;
    while (telQueue.pop(m)) {
        if (m.type == link::FrameType::TEL) {
            if (link::kvToJson(m.fields, m.seq, tel_, sizeof(tel_))) {
                version_++;
                lastTelMs_ = m.rxMs;
            }
        } else if (m.type == link::FrameType::INF) {
            if (link::kvToJson(m.fields, m.seq, info_, sizeof(info_))) {
                int lo = 0, hi = 0;
                if (findInt(m.fields, "smin", lo) && findInt(m.fields, "smax", hi) && lo > 0 && lo < hi) {
                    speedMin_ = lo;
                    speedMax_ = hi;
                }
            }
        }
    }
    (void)nowMs;
}
