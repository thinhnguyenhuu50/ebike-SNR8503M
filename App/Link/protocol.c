/**
 * @file    protocol.c
 * @brief   Frame building/parsing and command execution (docs/PROTOCOL.md).
 */
#include "protocol.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "crc16.h"
#include "board.h"
#include "control.h"
#include "settings.h"
#include "speed_cal.h"
#include "throttle_out.h"

/* -------------------------------------------------------------------------- */
/* Helpers                                                                    */
/* -------------------------------------------------------------------------- */
typedef struct {
    char  *buf;
    size_t cap;
    size_t len;
    bool   overflow;
} appender_t;

static void app_printf(appender_t *a, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void app_printf(appender_t *a, const char *fmt, ...)
{
    if (a->overflow) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(a->buf + a->len, a->cap - a->len, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= a->cap - a->len) {
        a->overflow = true;
        return;
    }
    a->len += (size_t)n;
}

/** Appends "*CRC\r\n". Needs 8 free bytes ('*', 4 hex, CR, LF, NUL). */
static size_t finish(appender_t *a)
{
    if (a->overflow || a->len < 2U || a->len + 8U > a->cap ||
        a->len + 7U > PROTO_LINE_MAX) {
        return 0U;
    }
    const uint16_t crc = crc16_ccitt(a->buf + 1, a->len - 1U);
    int n = snprintf(a->buf + a->len, a->cap - a->len, "*%04X\r\n", (unsigned)crc);
    if (n != 7) {
        return 0U;
    }
    a->len += 7U;
    return a->len;
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

/** Strict decimal integer parser (optional '-', digits only, no spaces). */
static bool parse_int(const char *s, long lo, long hi, long *out)
{
    if (s == NULL || *s == '\0') {
        return false;
    }
    char *end = NULL;
    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0' || v < lo || v > hi) {
        return false;
    }
    *out = v;
    return true;
}

/* -------------------------------------------------------------------------- */
/* Parsing                                                                    */
/* -------------------------------------------------------------------------- */
bool proto_parse(char *line, proto_frame_t *f)
{
    const size_t n = strlen(line);
    if (n < 8U || n > PROTO_LINE_MAX || line[0] != '$') {
        return false;
    }
    char *star = strrchr(line, '*');
    if (star == NULL || (size_t)((line + n) - star) != 5U) {
        return false; /* exactly 4 hex digits must follow the last '*' */
    }
    uint16_t rx_crc = 0U;
    for (int i = 1; i <= 4; i++) {
        int h = hexval(star[i]);
        if (h < 0) {
            return false;
        }
        rx_crc = (uint16_t)((rx_crc << 4) | (uint16_t)h);
    }
    if (crc16_ccitt(line + 1, (size_t)(star - (line + 1))) != rx_crc) {
        return false;
    }
    *star = '\0';

    /* Split "$TYPE,seq,arg0,arg1..." in place. */
    memset(f, 0, sizeof(*f));
    char *p = line + 1;
    char *fields[PROTO_MAX_ARGS + 2U];
    uint32_t nf = 0U;
    fields[nf++] = p;
    while (*p != '\0') {
        if (*p == ',') {
            *p = '\0';
            if (nf >= APP_ARRAY_LEN(fields)) {
                return false;
            }
            fields[nf++] = p + 1;
        }
        p++;
    }
    if (nf < 2U || fields[0][0] == '\0') {
        return false;
    }
    long seq;
    if (!parse_int(fields[1], 0, 0x7FFFFFFFL, &seq)) {
        return false;
    }
    f->type = fields[0];
    f->seq = (uint32_t)seq;
    f->argc = nf - 2U;
    for (uint32_t i = 0; i < f->argc; i++) {
        f->argv[i] = fields[i + 2U];
    }
    return true;
}

/* -------------------------------------------------------------------------- */
/* Builders                                                                   */
/* -------------------------------------------------------------------------- */
size_t proto_build_tel(char *buf, size_t cap, uint32_t seq, const telemetry_t *t)
{
    appender_t a = { buf, cap, 0U, false };

    app_printf(&a, "$TEL,%lu,up=%lu,st=%u,src=%u,arm=%u,dem=%u,out=%u,duty=%u,cap=%u,gov=%u,maxs=%u,lim=%u",
               (unsigned long)seq, (unsigned long)(t->uptime_ms / 1000U), (unsigned)t->state,
               (unsigned)t->src, (unsigned)t->armed, (unsigned)t->demand_permille,
               (unsigned)t->out_permille, (unsigned)t->duty_permille, (unsigned)t->cap_permille,
               (unsigned)t->gov_permille, (unsigned)t->max_speed_kmh, (unsigned)t->limiting);
    app_printf(&a, ",spd=%u,spdok=%u,rpm=%u,brk=%u,flt=%lu,mfc=%u",
               (unsigned)t->speed_dkmh, (unsigned)t->speed_valid, (unsigned)t->motor_rpm,
               (unsigned)t->brake, (unsigned long)t->faults, (unsigned)t->module_fault);
    if (t->hall_enabled && t->hall_seen) {
        app_printf(&a, ",hall=%u,hrpm=%u", (unsigned)t->hall_state, (unsigned)t->hall_rpm);
    }
    if (t->batt_valid) {
        app_printf(&a, ",vb=%lu", (unsigned long)t->batt_mv);
    }
    if (t->curr_valid) {
        app_printf(&a, ",ib=%ld", (long)t->curr_ma);
    }
    app_printf(&a, ",pot=%u,ext=%u,extmv=%u", (unsigned)t->pot_permille,
               (unsigned)t->ext_permille, (unsigned)t->ext_mv);
    return finish(&a);
}

size_t proto_build_inf(char *buf, size_t cap, uint32_t seq)
{
    appender_t a = { buf, cap, 0U, false };
    app_printf(&a, "$INF,%lu,fw=%s,proto=%u,smin=%u,smax=%u,sstep=%u,pwmhz=%lu,dmin=%u,dmax=%u",
               (unsigned long)seq, CFG_FW_VERSION, (unsigned)CFG_PROTOCOL_VERSION,
               (unsigned)CFG_MAX_SPEED_MIN_KMH, (unsigned)CFG_MAX_SPEED_MAX_KMH,
               (unsigned)CFG_MAX_SPEED_STEP_KMH, (unsigned long)throttle_out_freq_hz(),
               (unsigned)CFG_PWM_DUTY_MIN_PERMILLE, (unsigned)CFG_PWM_DUTY_MAX_PERMILLE);
    app_printf(&a, ",pp=%u,gear=%u,circ=%u,vfull=%u,hall=%u,batt=%u,curr=%u,remote=%u,rst=%u",
               (unsigned)CFG_MOTOR_POLE_PAIRS, (unsigned)CFG_MOTOR_GEAR_RATIO_X100,
               (unsigned)CFG_WHEEL_CIRCUMFERENCE_MM, (unsigned)((speed_cal_full_duty_dkmh() + 5U) / 10U),
               (unsigned)CFG_HALL_TAP_ENABLE, (unsigned)CFG_BATT_SENSE_ENABLE,
               (unsigned)CFG_CURRENT_SENSE_ENABLE, (unsigned)CFG_ALLOW_REMOTE_THROTTLE,
               (unsigned)board_reset_cause());
    return finish(&a);
}

size_t proto_build_log(char *buf, size_t cap, uint32_t seq, const log_entry_t *e)
{
    appender_t a = { buf, cap, 0U, false };
    app_printf(&a, "$LOG,%lu,%lu,%c,%s,%s", (unsigned long)seq, (unsigned long)e->ms,
               log_level_char(e->level), e->tag, e->msg);
    return finish(&a);
}

size_t proto_build_ack(char *buf, size_t cap, uint32_t seq, uint32_t cmd_seq,
                       ack_code_t code, const char *text)
{
    appender_t a = { buf, cap, 0U, false };
    app_printf(&a, "$ACK,%lu,%lu,%u,%s", (unsigned long)seq, (unsigned long)cmd_seq,
               (unsigned)code, (text != NULL) ? text : "");
    return finish(&a);
}

/* -------------------------------------------------------------------------- */
/* Commands                                                                   */
/* -------------------------------------------------------------------------- */
__attribute__((weak)) void proto_on_ping(cmd_origin_t origin, uint32_t clients)
{
    (void)origin;
    (void)clients;
}

__attribute__((weak)) void proto_on_info_request(cmd_origin_t origin)
{
    (void)origin;
}

__attribute__((weak)) ack_code_t proto_on_console(cmd_origin_t origin, uint32_t seq,
                                                  const char *line, char *text, size_t cap)
{
    (void)origin;
    (void)seq;
    (void)line;
    (void)snprintf(text, cap, "console not available");
    return ACK_ERR_DENIED;
}

ack_code_t proto_exec_cmd(const proto_frame_t *f, cmd_origin_t origin, char *text, size_t cap)
{
    long v = 0;
    const char *name = (f->argc > 0U) ? f->argv[0] : "";

    text[0] = '\0';

    if (strcmp(name, "MAXSPD") == 0) {
        if (f->argc != 2U || !parse_int(f->argv[1], 0, 255, &v)) {
            (void)snprintf(text, cap, "usage MAXSPD <kmh>");
            return ACK_ERR_FORMAT;
        }
        if (!settings_set_max_speed((uint8_t)v, origin)) {
            (void)snprintf(text, cap, "range %u..%u", (unsigned)CFG_MAX_SPEED_MIN_KMH,
                           (unsigned)CFG_MAX_SPEED_MAX_KMH);
            return ACK_ERR_RANGE;
        }
        (void)snprintf(text, cap, "maxs=%u", (unsigned)settings_get_max_speed());
        return ACK_OK;
    }

    if (strcmp(name, "SRC") == 0) {
        if (f->argc != 2U || !parse_int(f->argv[1], 0, THR_SRC_COUNT - 1, &v)) {
            (void)snprintf(text, cap, "usage SRC <0=POT|1=EXT|2=REMOTE>");
            return ACK_ERR_FORMAT;
        }
        const char *why = NULL;
        if (!control_request_source((thr_src_t)v, origin, &why)) {
            (void)snprintf(text, cap, "%s", (why != NULL) ? why : "denied");
            return ACK_ERR_DENIED;
        }
        (void)snprintf(text, cap, "src=%ld", v);
        return ACK_OK;
    }

    if (strcmp(name, "THR") == 0) {
        if (f->argc != 2U || !parse_int(f->argv[1], 0, 1000, &v)) {
            (void)snprintf(text, cap, "usage THR <0..1000>");
            return ACK_ERR_FORMAT;
        }
        if (!control_set_remote_throttle((uint16_t)v)) {
            (void)snprintf(text, cap, "remote throttle disabled");
            return ACK_ERR_DENIED;
        }
        (void)snprintf(text, cap, "thr=%ld", v);
        return ACK_OK;
    }

    if (strcmp(name, "PING") == 0) {
        long clients = 0;
        if (f->argc >= 2U && !parse_int(f->argv[1], 0, 255, &clients)) {
            return ACK_ERR_FORMAT;
        }
        proto_on_ping(origin, (uint32_t)clients);
        (void)snprintf(text, cap, "pong");
        return ACK_OK;
    }

    if (strcmp(name, "INFO") == 0) {
        proto_on_info_request(origin);
        (void)snprintf(text, cap, "fw=%s", CFG_FW_VERSION);
        return ACK_OK;
    }

    if (strcmp(name, "CON") == 0) {
#if CFG_ALLOW_WEB_CONSOLE
        if (f->argc != 2U || f->argv[1][0] == '\0') {
            (void)snprintf(text, cap, "usage CON <console line>");
            return ACK_ERR_FORMAT;
        }
        return proto_on_console(origin, f->seq, f->argv[1], text, cap);
#else
        (void)snprintf(text, cap, "web console disabled");
        return ACK_ERR_DENIED;
#endif
    }

    (void)snprintf(text, cap, "unknown command");
    return ACK_ERR_UNKNOWN;
}
