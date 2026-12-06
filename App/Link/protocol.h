/**
 * @file    protocol.h
 * @brief   ASCII frame protocol shared by the ESP8266 link (USART2) and the
 *          RS232 debug port (USART1). Full specification: docs/PROTOCOL.md
 *
 *   $<TYPE>,<seq>[,<field>...]*<CRC16 as 4 upper-case hex digits>\r\n
 *
 * The CRC (CRC-16/CCITT-FALSE) covers every character between '$' and the
 * LAST '*'. Lines are at most PROTO_LINE_MAX characters including CR LF.
 */
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "app_types.h"
#include "log.h"
#include "telemetry.h"

#define PROTO_LINE_MAX  256U
#define PROTO_MAX_ARGS  8U

/** ACK result codes. */
typedef enum {
    ACK_OK          = 0,
    ACK_ERR_FORMAT  = 1,  /**< missing/invalid argument            */
    ACK_ERR_UNKNOWN = 2,  /**< unknown command name                */
    ACK_ERR_RANGE   = 3,  /**< value outside the allowed range     */
    ACK_ERR_DENIED  = 4,  /**< not allowed in the current state    */
    ACK_ERR_BUSY    = 5,
} ack_code_t;

typedef struct {
    const char *type;                 /**< "CMD", "TEL", ...           */
    uint32_t    seq;
    uint32_t    argc;
    const char *argv[PROTO_MAX_ARGS]; /**< fields after <seq>          */
} proto_frame_t;

/** Validates framing + CRC of one line (CR/LF already stripped) and splits it
 *  into fields IN PLACE. Returns false for anything malformed. */
bool proto_parse(char *line, proto_frame_t *f);

/** Frame builders. Return the number of characters written (0 if the frame
 *  does not fit). Output includes the trailing CR LF and a NUL. */
size_t proto_build_tel(char *buf, size_t cap, uint32_t seq, const telemetry_t *t);
size_t proto_build_inf(char *buf, size_t cap, uint32_t seq);
size_t proto_build_log(char *buf, size_t cap, uint32_t seq, const log_entry_t *e);
size_t proto_build_ack(char *buf, size_t cap, uint32_t seq, uint32_t cmd_seq,
                       ack_code_t code, const char *text);

/** Executes a "$CMD" frame. Writes a short human readable result to text. */
ack_code_t proto_exec_cmd(const proto_frame_t *f, cmd_origin_t origin, char *text, size_t cap);

/** Optional hooks implemented by the ESP link (weak no-ops otherwise). */
void proto_on_ping(cmd_origin_t origin, uint32_t clients);
void proto_on_info_request(cmd_origin_t origin);

/** Console line received in a "CON" command (implemented by the console;
 *  the weak default answers "console not available"). */
ack_code_t proto_on_console(cmd_origin_t origin, uint32_t seq, const char *line,
                            char *text, size_t cap);

#endif /* PROTOCOL_H */
