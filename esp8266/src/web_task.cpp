/**
 * @file    web_task.cpp
 */
#include "web_task.h"

#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <stdio.h>
#include <stdlib.h>

#include "cmd_tx_task.h"
#include "log_stream.h"
#include "telemetry_cache.h"
#include "uart_rx_task.h"

static AsyncWebServer   s_server(HTTP_PORT);
static AsyncEventSource s_events("/events");
static WebTask         *s_self = nullptr;
static uint32_t         s_nextCmdId = 1;
// One buffer for the state document. Web callbacks run one at a time in the
// SDK context, so sharing it between /api/state and SSE onConnect is safe.
static char             s_stateBuf[1280];

static const char kCacheHtml[]   = "no-cache";
static const char kCacheAsset[]  = "public, max-age=31536000, immutable";
static const char kCacheApi[]    = "no-store";

// ---------------------------------------------------------------------------
// Static files: serve <path>.gz with Content-Encoding: gzip when the browser
// accepts it, otherwise the plain file. Versioned assets (?v=) are cached for
// a year; index.html must always be revalidated so a new version is picked up.
// ---------------------------------------------------------------------------
static void serveStatic(AsyncWebServerRequest *req, const char *path, const char *mime,
                        const char *cacheControl)
{
    const bool gzipOk = req->header("Accept-Encoding").indexOf("gzip") >= 0;
    String gzPath = String(path) + ".gz";
    File f;
    if (gzipOk && LittleFS.exists(gzPath)) {
        f = LittleFS.open(gzPath, "r");  // the library adds Content-Encoding: gzip
    } else if (LittleFS.exists(path)) {
        f = LittleFS.open(path, "r");
    }
    if (!f) {
        req->send(404, "text/plain", "file not found - did you run 'pio run -t uploadfs'?");
        return;
    }
    // Explicit String: with a const char* path the File overload is ambiguous
    // against beginResponse(int code, ...) (File converts to bool -> int).
    const String logicalPath(path);
    AsyncWebServerResponse *resp = req->beginResponse(f, logicalPath, mime);
    resp->addHeader("Cache-Control", cacheControl);
    resp->addHeader("Vary", "Accept-Encoding");
    req->send(resp);
}

static void sendJson(AsyncWebServerRequest *req, int code, const char *json)
{
    AsyncWebServerResponse *resp = req->beginResponse(code, "application/json", json);
    resp->addHeader("Cache-Control", kCacheApi);
    req->send(resp);
}

size_t WebTask::stateJson(char *out, size_t cap, uint32_t nowMs) const
{
    const int n = snprintf(out, cap,
                           "{\"tel\":%s,\"info\":%s,\"esp\":{\"up\":%lu,\"clients\":%u,\"heap\":%u,"
                           "\"link\":%s,\"age\":%lu,\"rx\":%lu,\"crc\":%lu,\"tx\":%lu,\"to\":%lu,"
                           "\"smin\":%d,\"smax\":%d}}",
                           tel_.telJson(), tel_.infoJson(), static_cast<unsigned long>(nowMs / 1000),
                           static_cast<unsigned>(WiFi.softAPgetStationNum()),
                           static_cast<unsigned>(ESP.getFreeHeap()), tel_.fresh(nowMs) ? "true" : "false",
                           static_cast<unsigned long>(tel_.fresh(nowMs) ? tel_.ageMs(nowMs) : 0),
                           static_cast<unsigned long>(rx_.frames()), static_cast<unsigned long>(rx_.crcErrors()),
                           static_cast<unsigned long>(tx_.sent()), static_cast<unsigned long>(tx_.timeouts()),
                           tel_.speedMin(), tel_.speedMax());
    return (n > 0 && static_cast<size_t>(n) < cap) ? static_cast<size_t>(n) : 0;
}

int WebTask::speedMin() const { return tel_.speedMin(); }
int WebTask::speedMax() const { return tel_.speedMax(); }

void WebTask::begin()
{
    s_self = this;
    fsOk_ = LittleFS.begin();
    if (!fsOk_) {
        logStream.addLocal('E', "LittleFS mount failed - run 'pio run -t uploadfs'");
    }

    s_server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) {
        serveStatic(r, "/index.html", "text/html", kCacheHtml);
    });
    s_server.on("/index.html", HTTP_GET, [](AsyncWebServerRequest *r) {
        serveStatic(r, "/index.html", "text/html", kCacheHtml);
    });
    s_server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *r) {
        serveStatic(r, "/style.css", "text/css", kCacheAsset);
    });
    s_server.on("/app.js", HTTP_GET, [](AsyncWebServerRequest *r) {
        serveStatic(r, "/app.js", "application/javascript", kCacheAsset);
    });

    s_server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest *r) {
        if (s_self->stateJson(s_stateBuf, sizeof(s_stateBuf), millis()) == 0) {
            sendJson(r, 500, "{\"error\":\"state too large\"}");
            return;
        }
        sendJson(r, 200, s_stateBuf);
    });

    s_server.on("/api/log", HTTP_GET, [](AsyncWebServerRequest *r) {
        // Streamed into a transient heap buffer instead of a static array.
        AsyncResponseStream *resp = r->beginResponseStream("application/json");
        resp->addHeader("Cache-Control", kCacheApi);
        logStream.printHistoryJson(*resp);
        r->send(resp);
    });

    s_server.on("/api/maxspeed", HTTP_POST, [](AsyncWebServerRequest *r) {
        if (!r->hasParam("kmh", true)) {
            sendJson(r, 400, "{\"error\":\"missing kmh\"}");
            return;
        }
        const String &v = r->getParam("kmh", true)->value();
        char *end = nullptr;
        const long kmh = strtol(v.c_str(), &end, 10);
        if (v.length() == 0 || end == nullptr || *end != '\0' || kmh < s_self->speedMin() ||
            kmh > s_self->speedMax()) {
            char msg[80];
            snprintf(msg, sizeof(msg), "{\"error\":\"kmh must be %d..%d\"}", s_self->speedMin(),
                     s_self->speedMax());
            sendJson(r, 400, msg);
            return;
        }
        CmdRequest c = {};
        c.id = s_nextCmdId++;
        strncpy(c.name, "MAXSPD", sizeof(c.name) - 1);
        snprintf(c.arg, sizeof(c.arg), "%ld", kmh);
        if (!cmdQueue.push(c)) {
            sendJson(r, 503, "{\"error\":\"busy, retry\"}");
            return;
        }
        char msg[32];
        snprintf(msg, sizeof(msg), "{\"id\":%lu}", static_cast<unsigned long>(c.id));
        sendJson(r, 202, msg);
    });

    s_server.on("/api/console", HTTP_POST, [](AsyncWebServerRequest *r) {
#if WEB_CONSOLE_ENABLE
        if (!r->hasParam("line", true)) {
            sendJson(r, 400, "{\"error\":\"missing line\"}");
            return;
        }
        String line = r->getParam("line", true)->value();
        line.trim();
        if (line.length() == 0 || line.length() > CONSOLE_LINE_MAX) {
            char msg[64];
            snprintf(msg, sizeof(msg), "{\"error\":\"line must be 1..%d characters\"}",
                     CONSOLE_LINE_MAX);
            sendJson(r, 400, msg);
            return;
        }
        // Printable ASCII only; ',', '*' and '$' would break the frame format.
        for (size_t i = 0; i < line.length(); i++) {
            const char ch = line[i];
            if (ch < 0x20 || ch > 0x7E || ch == ',' || ch == '*' || ch == '$') {
                sendJson(r, 400, "{\"error\":\"invalid character (no , * $)\"}");
                return;
            }
        }
        CmdRequest c = {};
        c.id = s_nextCmdId++;
        strncpy(c.name, "CON", sizeof(c.name) - 1);
        strncpy(c.arg, line.c_str(), sizeof(c.arg) - 1);
        if (!cmdQueue.push(c)) {
            sendJson(r, 503, "{\"error\":\"busy, retry\"}");
            return;
        }
        char msg[32];
        snprintf(msg, sizeof(msg), "{\"id\":%lu}", static_cast<unsigned long>(c.id));
        sendJson(r, 202, msg);
#else
        sendJson(r, 403, "{\"error\":\"web console disabled\"}");
#endif
    });

    s_events.onConnect([](AsyncEventSourceClient *client) {
        // Initial snapshot so the page is populated immediately.
        if (s_self->stateJson(s_stateBuf, sizeof(s_stateBuf), millis()) > 0) {
            client->send(s_stateBuf, "state", 0, 2000);
        }
    });
    s_server.addHandler(&s_events);

    s_server.onNotFound([](AsyncWebServerRequest *r) {
        if (r->method() == HTTP_OPTIONS) {
            r->send(204);
            return;
        }
        r->send(404, "text/plain", "not found");
    });

    s_server.begin();
}

void WebTask::run(uint32_t nowMs)
{
    const bool clients = s_events.count() > 0;
    const bool congested = s_events.avgPacketsWaiting() > SSE_BACKLOG_LIMIT;

    // ---- telemetry at a fixed rate, only when new data exists ----
    if (clients && !congested && (nowMs - lastTelPushMs_) >= SSE_TEL_PERIOD_MS &&
        tel_.version() != lastTelVersion_) {
        lastTelPushMs_ = nowMs;
        lastTelVersion_ = tel_.version();
        s_events.send(tel_.telJson(), "tel");
    }

    // ---- ESP/link status once per second (detects a silent STM32) ----
    if (clients && !congested && (nowMs - lastStatusPushMs_) >= 1000) {
        lastStatusPushMs_ = nowMs;
        char buf[200];
        snprintf(buf, sizeof(buf),
                 "{\"up\":%lu,\"clients\":%u,\"heap\":%u,\"link\":%s,\"rx\":%lu,\"crc\":%lu,\"to\":%lu,"
                 "\"smin\":%d,\"smax\":%d}",
                 static_cast<unsigned long>(nowMs / 1000), static_cast<unsigned>(WiFi.softAPgetStationNum()),
                 static_cast<unsigned>(ESP.getFreeHeap()), tel_.fresh(nowMs) ? "true" : "false",
                 static_cast<unsigned long>(rx_.frames()), static_cast<unsigned long>(rx_.crcErrors()),
                 static_cast<unsigned long>(tx_.timeouts()), tel_.speedMin(), tel_.speedMax());
        s_events.send(buf, "esp");
    }

    // ---- live log ----
    LogJson l;
    for (int i = 0; i < SSE_MAX_LOG_PER_RUN && !sseLogQueue.empty(); i++) {
        if (clients && congested) break;  // keep the lines queued for a while
        sseLogQueue.pop(l);
        if (clients) s_events.send(l.json, "log");
    }

    // ---- command results ----
    CmdResult r;
    while (resultQueue.pop(r)) {
        char buf[128];
        size_t len = 0;
        int n = snprintf(buf, sizeof(buf), "{\"id\":%lu,\"ok\":%s,\"code\":%d,\"text\":\"",
                         static_cast<unsigned long>(r.id), r.ok ? "true" : "false", r.code);
        if (n < 0) continue;
        len = static_cast<size_t>(n);
        if (!link::jsonEscape(r.text, buf, sizeof(buf) - 3, len)) buf[len] = '\0';
        strcat(buf, "\"}");
        if (clients) s_events.send(buf, "cmd");
    }
}
