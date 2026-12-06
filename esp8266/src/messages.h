/**
 * @file    messages.h
 * @brief   Items exchanged between the cooperative tasks, and the queues that
 *          connect them (defined in main.cpp).
 *
 *   UartRxTask ──telQueue──► TelemetryCache ──(snapshot)──► WebTask ─SSE "tel"
 *        │──────logQueue──► LogStream ──sseLogQueue──────► WebTask ─SSE "log"
 *        └──────ackQueue──► CmdTxTask ◄──cmdQueue── WebTask (POST /api/maxspeed,
 *                               │                            POST /api/console)
 *                               └──resultQueue──► WebTask ─SSE "cmd"
 */
#pragma once

#include <stdint.h>

#include "app_config.h"
#include "coop_task.h"
#include "link_protocol.h"

/** A received $TEL/$INF/$LOG frame body (fields after the sequence number). */
struct LineMsg {
    link::FrameType type;
    uint32_t        seq;
    uint32_t        rxMs;
    char            fields[link::kLineMax];
};

/** $ACK from the STM32. */
struct AckMsg {
    uint32_t cmdSeq;
    int      code;
    char     text[48];
};

/** Command requested by a web client. */
struct CmdRequest {
    uint32_t id;        // request id returned to the browser
    char     name[8];   // "MAXSPD", "CON"
    char     arg[CONSOLE_LINE_MAX + 4];  // decimal argument or console line
};

/** Outcome of a command (for the browser). */
struct CmdResult {
    uint32_t id;
    bool     ok;
    int      code;      // ACK code, -1 = no answer from the STM32
    char     text[48];
};

/** A log line already converted to JSON, waiting to be pushed over SSE. */
struct LogJson {
    char json[LOG_JSON_MAX];
};

extern RingQueue<LineMsg, 3>    telQueue;
extern RingQueue<LineMsg, 8>    logQueue;
extern RingQueue<AckMsg, 4>     ackQueue;
extern RingQueue<CmdRequest, 4> cmdQueue;
extern RingQueue<CmdResult, 4>  resultQueue;
extern RingQueue<LogJson, 6>    sseLogQueue;
