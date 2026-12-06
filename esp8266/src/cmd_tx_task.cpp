/**
 * @file    cmd_tx_task.cpp
 */
#include "cmd_tx_task.h"

#include <ESP8266WiFi.h>
#include <stdio.h>
#include <string.h>

#include "log_stream.h"

void CmdTxTask::send(const char *name, const char *arg)
{
    char frame[128];
    const size_t n = link::buildCmd(frame, sizeof(frame), curSeq_, name, arg);
    if (n > 0) {
        Serial.write(reinterpret_cast<const uint8_t *>(frame), n);
        sent_++;
    }
}

void CmdTxTask::finish(bool ok, int code, const char *text)
{
    CmdResult r;
    r.id = cur_.id;
    r.ok = ok;
    r.code = code;
    strncpy(r.text, text, sizeof(r.text) - 1);
    r.text[sizeof(r.text) - 1] = '\0';
    resultQueue.pushOverwrite(r);
    state_ = State::Idle;
}

void CmdTxTask::run(uint32_t nowMs)
{
    // ---- consume acknowledgements ----
    AckMsg a;
    while (ackQueue.pop(a)) {
        lastAckMs_ = nowMs;
        if (state_ == State::WaitAck && a.cmdSeq == curSeq_) {
            finish(a.code == 0, a.code, a.text);
        }
        // otherwise: PING acknowledgement or a late duplicate - ignored
    }

    // ---- pending command: timeout / retry ----
    if (state_ == State::WaitAck) {
        if ((nowMs - sentMs_) < CMD_ACK_TIMEOUT_MS) return;
        if (tries_ < CMD_RETRIES) {
            tries_++;
            sentMs_ = nowMs;
            send(cur_.name, cur_.arg);  // same sequence number (idempotent)
            return;
        }
        timeouts_++;
        logStream.addLocal('W', "STM32 did not acknowledge the command");
        finish(false, -1, "no answer from controller");
    }

    // ---- next command ----
    if (cmdQueue.pop(cur_)) {
        curSeq_ = seq_++;
        tries_ = 1;
        sentMs_ = nowMs;
        state_ = State::WaitAck;
        send(cur_.name, cur_.arg);
        return;
    }

    // ---- keep-alive ----
    if ((nowMs - lastPingMs_) >= PING_PERIOD_MS) {
        lastPingMs_ = nowMs;
        char arg[8];
        snprintf(arg, sizeof(arg), "%u", static_cast<unsigned>(WiFi.softAPgetStationNum()));
        curSeq_ = seq_++;
        send("PING", arg);
    }
}
