/**
 * @file    link_protocol.cpp
 * @brief   Frame parsing/building and frame -> JSON conversion.
 */
#include "link_protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace link {

uint16_t crc16(const char *data, size_t len)
{
    uint16_t crc = 0xFFFF;
    while (len--) {
        crc ^= static_cast<uint16_t>(static_cast<uint8_t>(*data++)) << 8;
        for (int i = 0; i < 8; i++) {
            crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021)
                                 : static_cast<uint16_t>(crc << 1);
        }
    }
    return crc;
}

static int hexVal(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static bool parseU32(const char *s, const char *end, uint32_t &out)
{
    if (s == end) return false;
    uint32_t v = 0;
    for (; s < end; s++) {
        if (*s < '0' || *s > '9') return false;
        uint32_t nv = v * 10u + static_cast<uint32_t>(*s - '0');
        if (nv < v) return false;  // overflow
        v = nv;
    }
    out = v;
    return true;
}

bool parseFrame(char *line, Frame &out)
{
    const size_t n = strlen(line);
    if (n < 8 || n + 2 > kLineMax || line[0] != '$') return false;

    char *star = strrchr(line, '*');
    if (star == nullptr || static_cast<size_t>((line + n) - star) != 5) return false;
    uint16_t rx = 0;
    for (int i = 1; i <= 4; i++) {
        int h = hexVal(star[i]);
        if (h < 0) return false;
        rx = static_cast<uint16_t>((rx << 4) | h);
    }
    if (crc16(line + 1, static_cast<size_t>(star - line - 1)) != rx) return false;
    *star = '\0';

    char *c1 = strchr(line + 1, ',');
    if (c1 == nullptr) return false;
    *c1 = '\0';
    char *seqStart = c1 + 1;
    char *c2 = strchr(seqStart, ',');
    char *seqEnd = (c2 != nullptr) ? c2 : seqStart + strlen(seqStart);
    if (!parseU32(seqStart, seqEnd, out.seq)) return false;
    if (c2 != nullptr) {
        *c2 = '\0';
        out.fields = c2 + 1;
    } else {
        out.fields = "";
    }

    const char *type = line + 1;
    if (strcmp(type, "TEL") == 0) out.type = FrameType::TEL;
    else if (strcmp(type, "INF") == 0) out.type = FrameType::INF;
    else if (strcmp(type, "LOG") == 0) out.type = FrameType::LOG;
    else if (strcmp(type, "ACK") == 0) out.type = FrameType::ACK;
    else if (strcmp(type, "CMD") == 0) out.type = FrameType::CMD;
    else out.type = FrameType::Unknown;
    return true;
}

size_t buildCmd(char *out, size_t cap, uint32_t seq, const char *name, const char *arg)
{
    int n = (arg != nullptr && arg[0] != '\0')
                ? snprintf(out, cap, "$CMD,%lu,%s,%s", static_cast<unsigned long>(seq), name, arg)
                : snprintf(out, cap, "$CMD,%lu,%s", static_cast<unsigned long>(seq), name);
    if (n < 0 || static_cast<size_t>(n) + 8 > cap || static_cast<size_t>(n) + 7 > kLineMax) return 0;
    const uint16_t crc = crc16(out + 1, static_cast<size_t>(n) - 1);
    int m = snprintf(out + n, cap - static_cast<size_t>(n), "*%04X\r\n", crc);
    return (m == 7) ? static_cast<size_t>(n) + 7 : 0;
}

bool jsonEscape(const char *src, char *out, size_t cap, size_t &len)
{
    for (; *src != '\0'; src++) {
        const unsigned char c = static_cast<unsigned char>(*src);
        char esc[8];
        const char *piece = esc;
        size_t pl = 1;
        if (c == '"' || c == '\\') {
            esc[0] = '\\';
            esc[1] = static_cast<char>(c);
            pl = 2;
        } else if (c < 0x20 || c > 0x7E) {
            pl = static_cast<size_t>(snprintf(esc, sizeof(esc), "\\u%04x", c));
        } else {
            esc[0] = static_cast<char>(c);
        }
        if (len + pl >= cap) return false;
        memcpy(out + len, piece, pl);
        len += pl;
    }
    out[len] = '\0';
    return true;
}

static bool append(char *out, size_t cap, size_t &len, const char *s)
{
    const size_t l = strlen(s);
    if (len + l >= cap) return false;
    memcpy(out + len, s, l + 1);
    len += l;
    return true;
}

static bool isInteger(const char *s, const char *e)
{
    if (s < e && *s == '-') s++;
    if (s == e || (e - s) > 11) return false;
    for (; s < e; s++) {
        if (*s < '0' || *s > '9') return false;
    }
    return true;
}

static bool isToken(const char *s, const char *e)
{
    if (s == e || (e - s) > 32) return false;
    for (; s < e; s++) {
        const char c = *s;
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                        c == '.' || c == '_' || c == '-';
        if (!ok) return false;
    }
    return true;
}

static bool isKey(const char *s, const char *e)
{
    if (s == e || (e - s) > 12) return false;
    for (; s < e; s++) {
        const char c = *s;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) {
            return false;
        }
    }
    return true;
}

bool kvToJson(const char *kv, uint32_t seq, char *out, size_t cap)
{
    size_t len = 0;
    char tmp[48];
    snprintf(tmp, sizeof(tmp), "{\"seq\":%lu", static_cast<unsigned long>(seq));
    if (!append(out, cap, len, tmp)) return false;

    const char *p = kv;
    while (*p != '\0') {
        const char *end = strchr(p, ',');
        if (end == nullptr) end = p + strlen(p);
        const char *eq = static_cast<const char *>(memchr(p, '=', static_cast<size_t>(end - p)));
        if (eq != nullptr && isKey(p, eq)) {
            const char *v = eq + 1;
            const bool num = isInteger(v, end);
            if (num || isToken(v, end)) {
                int n = snprintf(tmp, sizeof(tmp), num ? ",\"%.*s\":%.*s" : ",\"%.*s\":\"%.*s\"",
                                 static_cast<int>(eq - p), p, static_cast<int>(end - v), v);
                if (n < 0 || static_cast<size_t>(n) >= sizeof(tmp) || !append(out, cap, len, tmp)) {
                    return false;
                }
            }
        }
        p = (*end == ',') ? end + 1 : end;
    }
    return append(out, cap, len, "}");
}

bool logToJson(const char *fields, char *out, size_t cap)
{
    // fields: "<ms>,<L>,<TAG>,<message...>"
    const char *c1 = strchr(fields, ',');
    if (c1 == nullptr) return false;
    const char *c2 = strchr(c1 + 1, ',');
    if (c2 == nullptr) return false;
    const char *c3 = strchr(c2 + 1, ',');
    if (c3 == nullptr) return false;

    uint32_t ms = 0;
    if (!parseU32(fields, c1, ms)) return false;
    if (c2 - c1 != 2) return false;  // single level character
    const char lvl = c1[1];

    char tag[16];
    const size_t tl = static_cast<size_t>(c3 - c2 - 1);
    if (tl == 0 || tl >= sizeof(tag)) return false;
    memcpy(tag, c2 + 1, tl);
    tag[tl] = '\0';

    size_t len = 0;
    char head[64];
    snprintf(head, sizeof(head), "{\"t\":%lu,\"l\":\"%c\",\"g\":\"", static_cast<unsigned long>(ms),
             (lvl >= 'A' && lvl <= 'Z') ? lvl : '?');
    if (!append(out, cap, len, head)) return false;
    if (!jsonEscape(tag, out, cap, len)) return false;
    if (!append(out, cap, len, "\",\"m\":\"")) return false;
    // Keep 3 bytes for the closing "\"}" + NUL; an over-long message is
    // truncated after the last complete (escaped) character.
    if (!jsonEscape(c3 + 1, out, cap - 3, len)) {
        out[len] = '\0';
    }
    return append(out, cap, len, "\"}");
}

bool parseAck(const char *fields, uint32_t &cmdSeq, int &code, const char *&text)
{
    const char *c1 = strchr(fields, ',');
    if (c1 == nullptr || !parseU32(fields, c1, cmdSeq)) return false;
    const char *c2 = strchr(c1 + 1, ',');
    const char *codeEnd = (c2 != nullptr) ? c2 : c1 + 1 + strlen(c1 + 1);
    uint32_t c = 0;
    if (!parseU32(c1 + 1, codeEnd, c) || c > 255) return false;
    code = static_cast<int>(c);
    text = (c2 != nullptr) ? c2 + 1 : "";
    return true;
}

}  // namespace link
