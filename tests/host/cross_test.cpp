/**
 * @file    cross_test.cpp
 * @brief   Interoperability test: frames built by the STM32 C code are parsed
 *          by the ESP8266 C++ code (and vice versa for $CMD).
 */
#include <cstdio>
#include <cstring>
#include "link_protocol.h"
extern "C" {
#include "main.h"
#include "protocol.h"
#include "config.h"
}
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); fails++; } } while (0)
static void strip(char *s) { size_t n = strlen(s); while (n && (s[n-1] == '\n' || s[n-1] == '\r')) s[--n] = 0; }

int main() {
    char buf[300], json[800];
    // STM32 TEL -> ESP JSON
    telemetry_t t = {}; t.uptime_ms = 61000; t.state = 3; t.src = 1; t.armed = 1; t.demand_permille = 456;
    t.duty_permille = 460; t.max_speed_kmh = 25; t.speed_valid = 1; t.speed_dkmh = 183; t.motor_rpm = 192;
    t.batt_valid = 1; t.batt_mv = 38400; t.curr_valid = 1; t.curr_ma = -1500; t.hall_enabled = 1; t.hall_seen = 1; t.hall_state = 5;
    size_t n = proto_build_tel(buf, sizeof buf, 77, &t); strip(buf);
    link::Frame f;
    CHECK(n > 0 && link::parseFrame(buf, f) && f.type == link::FrameType::TEL && f.seq == 77);
    CHECK(link::kvToJson(f.fields, f.seq, json, sizeof json));
    printf("TEL json: %s\n", json);
    CHECK(strstr(json, "\"ib\":-1500") && strstr(json, "\"hall\":5") && strstr(json, "\"maxs\":25"));
    // STM32 INF -> JSON with string token
    n = proto_build_inf(buf, sizeof buf, 78); strip(buf);
    CHECK(link::parseFrame(buf, f) && f.type == link::FrameType::INF);
    CHECK(link::kvToJson(f.fields, f.seq, json, sizeof json)); printf("INF json: %s\n", json);
    char smax[16];
    snprintf(smax, sizeof smax, "\"smax\":%d", (int)CFG_MAX_SPEED_MAX_KMH);
    CHECK(strstr(json, "\"fw\":\"1.0.0\"") && strstr(json, smax));
    // STM32 LOG with tricky characters -> JSON
    log_entry_t e = {}; e.ms = 1234; e.level = 3; strcpy(e.tag, "SAFE"); strcpy(e.msg, "quote \" back\\slash, comma * star");
    n = proto_build_log(buf, sizeof buf, 79, &e); strip(buf);
    CHECK(link::parseFrame(buf, f) && f.type == link::FrameType::LOG);
    CHECK(link::logToJson(f.fields, json, 176)); printf("LOG json: %s\n", json);
    CHECK(strcmp(json, "{\"t\":1234,\"l\":\"E\",\"g\":\"SAFE\",\"m\":\"quote \\\" back\\\\slash, comma * star\"}") == 0);
    // long message gets truncated but stays valid JSON
    memset(e.msg, '"', 100); e.msg[100] = 0;
    n = proto_build_log(buf, sizeof buf, 80, &e); strip(buf);
    CHECK(link::parseFrame(buf, f) && link::logToJson(f.fields, json, 176));
    CHECK(strlen(json) < 176 && json[strlen(json)-1] == '}' && json[strlen(json)-2] == '"');
    // STM32 ACK -> ESP
    n = proto_build_ack(buf, sizeof buf, 81, 42, ACK_ERR_RANGE, "range 10..35"); strip(buf);
    uint32_t cs; int code; const char *text;
    CHECK(link::parseFrame(buf, f) && f.type == link::FrameType::ACK && link::parseAck(f.fields, cs, code, text));
    CHECK(cs == 42 && code == 3 && strcmp(text, "range 10..35") == 0);
    // ESP CMD -> STM32
    n = link::buildCmd(buf, sizeof buf, 5, "MAXSPD", "22"); printf("CMD: %s", buf); strip(buf);
    proto_frame_t pf; char out[48];
    CHECK(n > 0 && proto_parse(buf, &pf) && strcmp(pf.type, "CMD") == 0 && pf.seq == 5);
    CHECK(proto_exec_cmd(&pf, ORIGIN_ESP, out, sizeof out) == ACK_OK);
    n = link::buildCmd(buf, sizeof buf, 6, "PING", "2"); strip(buf);
    CHECK(proto_parse(buf, &pf) && proto_exec_cmd(&pf, ORIGIN_ESP, out, sizeof out) == ACK_OK);
    // Web console line (spaces kept, one argument)
    n = link::buildCmd(buf, sizeof buf, 7, "CON", "max 20"); printf("CMD: %s", buf); strip(buf);
    CHECK(n > 0 && proto_parse(buf, &pf) && pf.argc == 2 && strcmp(pf.argv[0], "CON") == 0 &&
          strcmp(pf.argv[1], "max 20") == 0);
    // ESP rejects garbage / wrong CRC
    char bad[] = "$TEL,1,up=1*0000"; CHECK(!link::parseFrame(bad, f));
    char junk[] = "\x80\x13garbage"; CHECK(!link::parseFrame(junk, f));
    // kvToJson drops values that are not integers/tokens (injection attempt)
    CHECK(link::kvToJson("a=1,b=x\"y,c=-5,d==3,e=", 1, json, sizeof json)); printf("filtered: %s\n", json);
    CHECK(strcmp(json, "{\"seq\":1,\"a\":1,\"c\":-5}") == 0);
    CHECK(link::crc16("123456789", 9) == 0x29B1);
    printf(fails ? "%d FAILURES\n" : "CROSS TESTS PASSED\n", fails);
    return fails != 0;
}
