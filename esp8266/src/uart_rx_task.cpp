/**
 * @file    uart_rx_task.cpp
 */
#include "uart_rx_task.h"

#include <string.h>

void UartRxTask::run(uint32_t nowMs)
{
    // Bounded amount of work per pass so the web stack keeps running.
    for (int budget = LINK_MAX_BYTES_PER_RUN; budget > 0 && Serial.available() > 0; budget--) {
        const int c = Serial.read();
        if (c < 0) break;
        const char ch = static_cast<char>(c);

        if (ch == '\r' || ch == '\n') {
            if (len_ > 0 && !overflow_) {
                line_[len_] = '\0';
                handleLine(nowMs);
            } else if (overflow_) {
                overflows_++;
            }
            len_ = 0;
            overflow_ = false;
        } else if (ch == '$') {
            // '$' always starts a new frame (resynchronises after garbage,
            // e.g. the ESP ROM boot message at 74880 baud).
            line_[0] = '$';
            len_ = 1;
            overflow_ = false;
        } else if (len_ < link::kLineMax - 2) {
            line_[len_++] = ch;
        } else {
            overflow_ = true;
        }
    }
}

void UartRxTask::handleLine(uint32_t nowMs)
{
    link::Frame f;
    if (!link::parseFrame(line_, f)) {
        crcErrors_++;
        return;
    }
    frames_++;
    lastFrameMs_ = nowMs;

    switch (f.type) {
    case link::FrameType::TEL:
    case link::FrameType::INF:
    case link::FrameType::LOG: {
        LineMsg m;
        m.type = f.type;
        m.seq = f.seq;
        m.rxMs = nowMs;
        strncpy(m.fields, f.fields, sizeof(m.fields) - 1);
        m.fields[sizeof(m.fields) - 1] = '\0';
        if (f.type == link::FrameType::LOG) {
            logQueue.push(m);  // full: line dropped (counted)
        } else {
            telQueue.pushOverwrite(m);  // only the newest telemetry matters
        }
        break;
    }
    case link::FrameType::ACK: {
        AckMsg a;
        const char *text = "";
        if (link::parseAck(f.fields, a.cmdSeq, a.code, text)) {
            strncpy(a.text, text, sizeof(a.text) - 1);
            a.text[sizeof(a.text) - 1] = '\0';
            ackQueue.pushOverwrite(a);
        }
        break;
    }
    default:
        break;  // CMD from the STM32 or unknown type: ignored
    }
}
