/**
 * @file    uart_rx_task.h
 * @brief   Reads UART0, assembles lines, validates frames and routes them:
 *          $TEL/$INF -> telQueue, $LOG -> logQueue, $ACK -> ackQueue.
 */
#pragma once

#include "messages.h"

class UartRxTask : public CoopTask {
public:
    UartRxTask() : CoopTask("uart-rx", 0) {}

    void run(uint32_t nowMs) override;

    uint32_t frames() const { return frames_; }
    uint32_t crcErrors() const { return crcErrors_; }
    uint32_t overflows() const { return overflows_; }
    uint32_t lastFrameMs() const { return lastFrameMs_; }

private:
    void handleLine(uint32_t nowMs);

    char     line_[link::kLineMax + 1] = {};
    size_t   len_ = 0;
    bool     overflow_ = false;
    uint32_t frames_ = 0;
    uint32_t crcErrors_ = 0;
    uint32_t overflows_ = 0;
    uint32_t lastFrameMs_ = 0;
};
