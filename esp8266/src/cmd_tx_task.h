/**
 * @file    cmd_tx_task.h
 * @brief   Sends commands to the STM32 ($CMD), one at a time, waiting for the
 *          matching $ACK (timeout + retries), and keeps the link alive with
 *          a periodic PING carrying the number of Wi-Fi clients.
 */
#pragma once

#include "messages.h"

class CmdTxTask : public CoopTask {
public:
    CmdTxTask() : CoopTask("cmd-tx", 0) {}

    void run(uint32_t nowMs) override;

    uint32_t sent() const { return sent_; }
    uint32_t timeouts() const { return timeouts_; }
    uint32_t lastAckMs() const { return lastAckMs_; }

private:
    void send(const char *name, const char *arg);
    void finish(bool ok, int code, const char *text);

    enum class State { Idle, WaitAck } state_ = State::Idle;
    CmdRequest cur_ = {};
    uint32_t   seq_ = 1;
    uint32_t   curSeq_ = 0;
    uint32_t   sentMs_ = 0;
    uint8_t    tries_ = 0;
    uint32_t   lastPingMs_ = 0;
    uint32_t   sent_ = 0;
    uint32_t   timeouts_ = 0;
    uint32_t   lastAckMs_ = 0;
};
