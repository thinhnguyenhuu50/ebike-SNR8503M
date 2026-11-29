/**
 * @file    link_protocol.h
 * @brief   STM32 <-> ESP8266 frame protocol (docs/PROTOCOL.md). Plain C++
 *          without Arduino dependencies so it can be unit tested on a PC.
 *
 *   $<TYPE>,<seq>[,<fields>]*<CRC16-CCITT-FALSE, 4 upper-case hex>\r\n
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace link {

constexpr size_t kLineMax = 256;  // including CR LF

enum class FrameType : uint8_t { Unknown, TEL, INF, LOG, ACK, CMD };

struct Frame {
    FrameType   type = FrameType::Unknown;
    uint32_t    seq = 0;
    const char *fields = "";  // everything after "<seq>," (may be "")
};

/** CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF). "123456789" -> 0x29B1. */
uint16_t crc16(const char *data, size_t len);

/** Validates one line (without CR/LF) and splits off type and seq.
 *  Modifies 'line' in place (the '*' and commas after type/seq become NUL). */
bool parseFrame(char *line, Frame &out);

/** Builds "$CMD,<seq>,<name>[,<arg>]*CRC\r\n". Returns length or 0. */
size_t buildCmd(char *out, size_t cap, uint32_t seq, const char *name, const char *arg);

/** Converts "k=v,k=v,..." (TEL/INF fields) into a JSON object.
 *  Integers become numbers, simple tokens ([A-Za-z0-9._-]) become strings,
 *  anything else is dropped. 'seq' is added as "seq". Returns false if the
 *  output does not fit. */
bool kvToJson(const char *kv, uint32_t seq, char *out, size_t cap);

/** Converts LOG fields "ms,L,TAG,message" into
 *  {"t":ms,"l":"W","g":"TAG","m":"message"}. */
bool logToJson(const char *fields, char *out, size_t cap);

/** Parses ACK fields "cmdseq,code,text". 'text' points into 'fields'. */
bool parseAck(const char *fields, uint32_t &cmdSeq, int &code, const char *&text);

/** Appends a JSON-escaped copy of src (without quotes). Returns false on
 *  overflow. */
bool jsonEscape(const char *src, char *out, size_t cap, size_t &len);

}  // namespace link
