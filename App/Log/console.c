/**
 * @file    console.c
 * @brief   RS232 command console (replaces Drivers/Rs232). The same commands
 *          also arrive from the web page through the ESP link ($CMD CON,...);
 *          those lines are handed over to this task and run here, so every
 *          command always executes in the CommandParser task context.
 */
#include "console.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "cmsis_os.h"
#include "app_crit.h"
#include "usart.h"
#include "config.h"
#include "board.h"
#include "control.h"
#include "esp_link.h"
#include "log.h"
#include "protocol.h"
#include "settings.h"
#include "telemetry.h"
#include "throttle_out.h"

#define RX_DMA_SIZE      128U
#define CON_LINE_MAX         (PROTO_LINE_MAX)
#define RESTART_MARKER   0xFFFFU
#define REMOTE_MARKER    0xFFFEU   /* wake-up: a web console line is pending */
/* A repeated CON frame with the same sequence number inside this window is a
 * retry of the ESP (lost ACK) and is not executed twice.                    */
#define REMOTE_DUP_MS    2000U

/* Queue created by CubeMX (3 x uint16_t); used only as a wake-up signal. */
extern osMessageQueueId_t uartRxQueueHandle;

static uint8_t  s_rx_dma[RX_DMA_SIZE];
static uint32_t s_rx_tail;
static char     s_line[CON_LINE_MAX + 1U];
static uint32_t s_line_len;

/* Single-slot mailbox for a console line from the web (ESP link task ->
 * CommandParser task), protected by app_crit. */
static char           s_remote_line[CON_LINE_MAX + 1U];
static volatile bool  s_remote_pending;
static cmd_origin_t   s_remote_origin;
static uint32_t       s_remote_last_seq;
static uint32_t       s_remote_last_ms;
static bool           s_remote_seen;

static void start_rx(void)
{
    if (HAL_UARTEx_ReceiveToIdle_DMA(&huart1, s_rx_dma, RX_DMA_SIZE) == HAL_OK) {
        __HAL_DMA_DISABLE_IT(huart1.hdmarx, DMA_IT_HT);
    }
    s_rx_tail = 0U;
}

void console_init(void)
{
    start_rx();
}

void console_on_rx_event(uint16_t pos)
{
    (void)osMessageQueuePut(uartRxQueueHandle, &pos, 0U, 0U);
}

void console_on_error(void)
{
    const uint16_t marker = RESTART_MARKER;
    (void)osMessageQueuePut(uartRxQueueHandle, &marker, 0U, 0U);
}

/* -------------------------------------------------------------------------- */
/* Commands                                                                   */
/* -------------------------------------------------------------------------- */
static void cmd_help(void)
{
    LOG_I("CON", "commands: help | status | max <%u..%u> | src pot|ext%s | fg | tasks | crash | reboot",
          (unsigned)CFG_MAX_SPEED_MIN_KMH, (unsigned)CFG_MAX_SPEED_MAX_KMH,
          CFG_ALLOW_REMOTE_THROTTLE ? "|remote" : "");
    LOG_I("CON", "protocol frames: $CMD,<seq>,<NAME>[,<arg>]*<CRC16> (docs/PROTOCOL.md)");
}

static void cmd_status(void)
{
    telemetry_t t;
    esp_status_t es;
    char faults[64];

    telemetry_get(&t);
    esp_link_get_status(&es);
    app_fault_string(t.faults, t.module_fault, faults, sizeof(faults));
    LOG_I("CON", "state %s, src %s, armed %u, brake %u", app_state_name((ctrl_state_t)t.state),
          app_src_name((thr_src_t)t.src), (unsigned)t.armed, (unsigned)t.brake);
    LOG_I("CON", "demand %u.%u%%, out %u.%u%%, duty %u.%u%%, cap %u.%u%%, gov %u.%u%%",
          t.demand_permille / 10U, t.demand_permille % 10U, t.out_permille / 10U, t.out_permille % 10U,
          t.duty_permille / 10U, t.duty_permille % 10U, t.cap_permille / 10U, t.cap_permille % 10U,
          t.gov_permille / 10U, t.gov_permille % 10U);
    LOG_I("CON", "speed %u.%u km/h (valid %u), max %u km/h, motor %u rpm, limiting %u",
          t.speed_dkmh / 10U, t.speed_dkmh % 10U, (unsigned)t.speed_valid,
          (unsigned)t.max_speed_kmh, (unsigned)t.motor_rpm, (unsigned)t.limiting);
    LOG_I("CON", "pot %u.%u%%, ext %u mV (%u.%u%%), batt %lu mV (valid %u), VDDA %u mV",
          t.pot_permille / 10U, t.pot_permille % 10U, (unsigned)t.ext_mv, t.ext_permille / 10U,
          t.ext_permille % 10U, (unsigned long)t.batt_mv, (unsigned)t.batt_valid, (unsigned)t.vdda_mv);
    LOG_I("CON", "faults: %s", faults);
    LOG_I("CON", "ESP: ready %u, link %u, clients %u, rx %lu, rx errors %lu, power cycles %lu",
          (unsigned)es.ready, (unsigned)es.link_ok, (unsigned)es.clients,
          (unsigned long)es.rx_frames, (unsigned long)es.rx_errors, (unsigned long)es.power_cycles);
}

static void cmd_tasks(void)
{
    UBaseType_t n = uxTaskGetNumberOfTasks();
    TaskStatus_t *st = pvPortMalloc(n * sizeof(TaskStatus_t));
    if (st == NULL) {
        LOG_W("CON", "out of memory");
        return;
    }
    uint32_t total;
    n = uxTaskGetSystemState(st, n, &total);
    LOG_I("CON", "heap free %u bytes (min %u)", (unsigned)xPortGetFreeHeapSize(),
          (unsigned)xPortGetMinimumEverFreeHeapSize());
    for (UBaseType_t i = 0; i < n; i++) {
        static const char states[] = { 'X', 'R', 'B', 'S', 'D', '?' };
        uint32_t s = (uint32_t)st[i].eCurrentState;
        LOG_I("CON", "%-16s %c prio %2u stack-free %4u words",
              st[i].pcTaskName, states[(s < 5U) ? s : 5U],
              (unsigned)st[i].uxCurrentPriority, (unsigned)st[i].usStackHighWaterMark);
    }
    vPortFree(st);
}

static void exec_line(char *line, cmd_origin_t origin)
{
    /* trim */
    while (*line == ' ' || *line == '\t') {
        line++;
    }
    size_t len = strlen(line);
    while (len > 0U && (line[len - 1U] == ' ' || line[len - 1U] == '\t')) {
        line[--len] = '\0';
    }
    if (len == 0U) {
        return;
    }
    if (origin != ORIGIN_RS232) {
        LOG_I("CON", "web> %s", line); /* echo, so the web log shows what ran */
    }

    if (line[0] == '$') {
        if (origin != ORIGIN_RS232) {
            LOG_W("CON", "protocol frames are only accepted on RS232");
            return;
        }
        proto_frame_t f;
        char text[48];
        if (!proto_parse(line, &f)) {
            LOG_W("CON", "bad frame (format/CRC)");
            return;
        }
        if (strcmp(f.type, "CMD") != 0) {
            LOG_W("CON", "unexpected frame type %s", f.type);
            return;
        }
        ack_code_t code = proto_exec_cmd(&f, ORIGIN_RS232, text, sizeof(text));
        LOG_I("CON", "ACK seq=%lu code=%u %s", (unsigned long)f.seq, (unsigned)code, text);
        return;
    }

    char *cmd = strtok(line, " ");
    char *arg = strtok(NULL, " ");
    if (cmd == NULL) {
        return;
    }

    if (!strcasecmp(cmd, "help") || !strcasecmp(cmd, "h") || !strcmp(cmd, "?")) {
        cmd_help();
    } else if (!strcasecmp(cmd, "status") || !strcasecmp(cmd, "s")) {
        cmd_status();
    } else if (!strcasecmp(cmd, "max")) {
        char *end = NULL;
        long v = (arg != NULL) ? strtol(arg, &end, 10) : -1;
        if (arg == NULL || end == arg || *end != '\0' || v < 0 || v > 255 ||
            !settings_set_max_speed((uint8_t)v, origin)) {
            LOG_W("CON", "usage: max <%u..%u>", (unsigned)CFG_MAX_SPEED_MIN_KMH,
                  (unsigned)CFG_MAX_SPEED_MAX_KMH);
        }
    } else if (!strcasecmp(cmd, "src")) {
        thr_src_t src = THR_SRC_COUNT;
        if (arg != NULL) {
            if (!strcasecmp(arg, "pot") || !strcmp(arg, "0")) src = THR_SRC_POT;
            else if (!strcasecmp(arg, "ext") || !strcmp(arg, "1")) src = THR_SRC_EXT;
            else if (!strcasecmp(arg, "remote") || !strcmp(arg, "2")) src = THR_SRC_REMOTE;
        }
        const char *why = NULL;
        if (src == THR_SRC_COUNT || !control_request_source(src, origin, &why)) {
            LOG_W("CON", "usage: src pot|ext (%s)", (why != NULL) ? why : "invalid");
        }
    } else if (!strcasecmp(cmd, "fg")) {
        telemetry_t t;
        telemetry_get(&t);
        LOG_I("CON", "FG rising edges since boot: %lu (turn the wheel 10x by hand: edges/10 = pole pairs x gear ratio)",
              (unsigned long)t.fg_edges);
    } else if (!strcasecmp(cmd, "tasks") || !strcmp(cmd, "1")) {
        cmd_tasks();
    } else if (!strcasecmp(cmd, "crash")) {
        char buf[96];
        if (board_previous_crash(buf, sizeof(buf))) {
            LOG_I("CON", "previous crash: %s", buf);
        } else {
            LOG_I("CON", "no crash record (last reset: %s)",
                  board_reset_cause_name(board_reset_cause()));
        }
    } else if (!strcasecmp(cmd, "reboot")) {
        telemetry_t t;
        telemetry_get(&t);
        if (t.duty_permille != 0U) {
            LOG_W("CON", "refusing to reboot while the motor is driven");
        } else {
            LOG_W("CON", "rebooting");
            osDelay(100);
            throttle_out_force_off();
            NVIC_SystemReset();
        }
    } else {
        LOG_W("CON", "unknown command '%s' - type help", cmd);
    }
}

static void feed(char ch)
{
    if (ch == '\r' || ch == '\n') {
        if (s_line_len > 0U) {
            s_line[s_line_len] = '\0';
            exec_line(s_line, ORIGIN_RS232);
        }
        s_line_len = 0U;
    } else if (ch == '\b' || ch == 0x7F) {
        if (s_line_len > 0U) {
            s_line_len--;
        }
    } else if (s_line_len < CON_LINE_MAX && isprint((unsigned char)ch)) {
        s_line[s_line_len++] = ch;
    }
}

/* Called from the ESP link task (protocol.c, "CON" command). Only queues the
 * line: the command itself runs in the CommandParser task. */
ack_code_t proto_on_console(cmd_origin_t origin, uint32_t seq, const char *line,
                            char *text, size_t cap)
{
    const uint32_t now = HAL_GetTick();
    bool busy = false;
    bool duplicate = false;

    app_crit_t c = app_crit_enter();
    if (s_remote_seen && seq == s_remote_last_seq && (now - s_remote_last_ms) < REMOTE_DUP_MS) {
        duplicate = true;
    } else if (s_remote_pending) {
        busy = true;
    } else {
        strncpy(s_remote_line, line, CON_LINE_MAX);
        s_remote_line[CON_LINE_MAX] = '\0';
        s_remote_origin = origin;
        s_remote_pending = true;
        s_remote_seen = true;
        s_remote_last_seq = seq;
        s_remote_last_ms = now;
    }
    app_crit_exit(c);

    if (busy) {
        (void)snprintf(text, cap, "console busy, retry");
        return ACK_ERR_BUSY;
    }
    if (!duplicate) {
        /* Wake-up only. If the queue is full the task is awake anyway and
         * checks the mailbox after every message. */
        const uint16_t marker = REMOTE_MARKER;
        (void)osMessageQueuePut(uartRxQueueHandle, &marker, 0U, 0U);
    }
    (void)snprintf(text, cap, "ok");
    return ACK_OK;
}

static void run_remote_line(void)
{
    char line[CON_LINE_MAX + 1U];
    cmd_origin_t origin;

    app_crit_t c = app_crit_enter();
    if (!s_remote_pending) {
        app_crit_exit(c);
        return;
    }
    memcpy(line, s_remote_line, sizeof(line));
    origin = s_remote_origin;
    s_remote_pending = false;
    app_crit_exit(c);

    exec_line(line, origin);
}

void StartTask_CommandParser(void *argument)
{
    (void)argument;
    uint16_t pos;

    for (;;) {
        if (osMessageQueueGet(uartRxQueueHandle, &pos, NULL, osWaitForever) != osOK) {
            continue;
        }
        run_remote_line();
        if (pos == REMOTE_MARKER) {
            continue;
        }
        if (pos == RESTART_MARKER) {
            (void)HAL_UART_AbortReceive(&huart1);
            start_rx();
            s_line_len = 0U;
            continue;
        }
        /* Use the live DMA position (queued positions may be dropped). */
        const uint32_t head = (RX_DMA_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx)) % RX_DMA_SIZE;
        while (s_rx_tail != head) {
            feed((char)s_rx_dma[s_rx_tail]);
            s_rx_tail = (s_rx_tail + 1U) % RX_DMA_SIZE;
        }
    }
}
