/**
 * @file    esp_link.c
 * @brief   ESP8266 link task. The task is the only user of USART2: it parses
 *          received frames, answers commands and streams telemetry/log
 *          frames with DMA (one transfer in flight at a time).
 */
#include "esp_link.h"

#include <stdio.h>
#include <string.h>

#include "cmsis_os.h"
#include "usart.h"
#include "config.h"
#include "app_crit.h"
#include "board.h"
#include "log.h"
#include "protocol.h"
#include "supervisor.h"
#include "telemetry.h"

#define RX_DMA_SIZE      512U
#define TX_BUF_SIZE      1024U
#define ACK_QUEUE_LEN    4U
#define LOOP_PERIOD_MS   10U
#define READY_DEBOUNCE_MS 300U
#define TX_TIMEOUT_MS    250U

static uint8_t  s_rx_dma[RX_DMA_SIZE];
static uint32_t s_rx_tail;                 /* next byte to parse */
static char     s_line[PROTO_LINE_MAX + 1U];
static uint32_t s_line_len;
static bool     s_line_overflow;

static char     s_tx[TX_BUF_SIZE];
static volatile bool s_tx_busy;
static uint32_t s_tx_start_ms;
static uint32_t s_tx_seq;

typedef struct {
    uint32_t   cmd_seq;
    ack_code_t code;
    char       text[48];
} pending_ack_t;
static pending_ack_t s_acks[ACK_QUEUE_LEN];
static uint32_t      s_ack_count;
static bool          s_info_requested = true;

static osThreadId_t  s_task;
static log_reader_t  s_log_reader;
static esp_status_t  s_status;
static uint32_t      s_last_rx_ms;
static uint32_t      s_ready_since;  /* 0 = not ready */
static uint32_t      s_unready_since;
static bool          s_tx_pin_released;
static volatile bool s_rx_restart;

/* -------------------------------------------------------------------------- */
/* UART plumbing                                                              */
/* -------------------------------------------------------------------------- */
static void start_rx(void)
{
    if (HAL_UARTEx_ReceiveToIdle_DMA(&huart2, s_rx_dma, RX_DMA_SIZE) == HAL_OK) {
        __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);
    }
    s_rx_tail = 0U;
}

void esp_link_init(void)
{
    start_rx();
}

void esp_link_on_rx_event(void)
{
    if (s_task != NULL) {
        (void)osThreadFlagsSet(s_task, 0x1U);
    }
}

void esp_link_on_tx_done(void)
{
    s_tx_busy = false;
    if (s_task != NULL) {
        (void)osThreadFlagsSet(s_task, 0x1U);
    }
}

void esp_link_on_error(void)
{
    /* ORE/DMA errors stop the reception; restart it from the task. */
    s_rx_restart = true;
    if (s_task != NULL) {
        (void)osThreadFlagsSet(s_task, 0x1U);
    }
}

/** Releases (input/Hi-Z) or reclaims (AF push-pull) the PA2 TX pin. */
static void tx_pin_release(bool release)
{
    if (release == s_tx_pin_released) {
        return;
    }
    GPIO_InitTypeDef g = { 0 };
    g.Pin = ESP_RX_Pin; /* PA2: STM32 TX -> ESP RXD0 (CubeMX label "ESP_RX") */
    g.Pull = GPIO_NOPULL;
    if (release) {
        if (s_tx_busy) {
            (void)HAL_UART_AbortTransmit(&huart2);
            s_tx_busy = false;
        }
        g.Mode = GPIO_MODE_INPUT;
    } else {
        g.Mode = GPIO_MODE_AF_PP;
        g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        g.Alternate = GPIO_AF7_USART2;
    }
    HAL_GPIO_Init(ESP_RX_GPIO_Port, &g);
    s_tx_pin_released = release;
}

/* -------------------------------------------------------------------------- */
/* Protocol hooks (override the weak defaults in protocol.c)                  */
/* -------------------------------------------------------------------------- */
void proto_on_ping(cmd_origin_t origin, uint32_t clients)
{
    if (origin == ORIGIN_ESP) {
        s_status.clients = (uint8_t)clients;
    }
}

void proto_on_info_request(cmd_origin_t origin)
{
    if (origin == ORIGIN_ESP) {
        s_info_requested = true;
    }
}

/* -------------------------------------------------------------------------- */
/* Receive path                                                               */
/* -------------------------------------------------------------------------- */
static void queue_ack(uint32_t cmd_seq, ack_code_t code, const char *text)
{
    if (s_ack_count >= ACK_QUEUE_LEN) {
        return; /* ESP will time out and retry */
    }
    pending_ack_t *a = &s_acks[s_ack_count++];
    a->cmd_seq = cmd_seq;
    a->code = code;
    strncpy(a->text, text, sizeof(a->text) - 1U);
    a->text[sizeof(a->text) - 1U] = '\0';
}

static void handle_line(char *line)
{
    proto_frame_t f;
    if (!proto_parse(line, &f)) {
        s_status.rx_errors++;
        return;
    }
    s_status.rx_frames++;
    s_last_rx_ms = HAL_GetTick();

    if (strcmp(f.type, "CMD") == 0) {
        char text[48];
        ack_code_t code = proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof(text));
        queue_ack(f.seq, code, text);
        if (code != ACK_OK) {
            LOG_W("ESP", "command %s rejected: %s", (f.argc > 0U) ? f.argv[0] : "?", text);
        }
    }
    /* Other frame types from the ESP are ignored (forward compatible). */
}

static void process_rx(void)
{
    if (s_rx_restart) {
        s_rx_restart = false;
        (void)HAL_UART_AbortReceive(&huart2);
        start_rx();
        s_line_len = 0U;
        return;
    }
    /* DMA write position, derived from the remaining transfer count. */
    const uint32_t head = RX_DMA_SIZE - __HAL_DMA_GET_COUNTER(huart2.hdmarx);
    while (s_rx_tail != (head % RX_DMA_SIZE)) {
        const char ch = (char)s_rx_dma[s_rx_tail];
        s_rx_tail = (s_rx_tail + 1U) % RX_DMA_SIZE;

        if (ch == '\n' || ch == '\r') {
            if (s_line_len > 0U && !s_line_overflow) {
                s_line[s_line_len] = '\0';
                handle_line(s_line);
            }
            s_line_len = 0U;
            s_line_overflow = false;
        } else if (ch == '$') {
            s_line[0] = '$'; /* a '$' always starts a new frame */
            s_line_len = 1U;
            s_line_overflow = false;
        } else if (s_line_len < PROTO_LINE_MAX) {
            s_line[s_line_len++] = ch;
        } else {
            s_line_overflow = true;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Transmit path                                                              */
/* -------------------------------------------------------------------------- */
static void send_pending(uint32_t now, bool tel_due)
{
    if (s_tx_busy) {
        if ((now - s_tx_start_ms) > TX_TIMEOUT_MS) {
            (void)HAL_UART_AbortTransmit(&huart2); /* should never happen */
            s_tx_busy = false;
        }
        return;
    }

    size_t len = 0U;
    size_t n;

    /* 1. command acknowledgements */
    for (uint32_t i = 0; i < s_ack_count; i++) {
        n = proto_build_ack(&s_tx[len], TX_BUF_SIZE - len, s_tx_seq,
                            s_acks[i].cmd_seq, s_acks[i].code, s_acks[i].text);
        if (n == 0U) {
            break;
        }
        len += n;
        s_tx_seq++;
    }
    s_ack_count = 0U;

    /* 2. device information */
    if (s_info_requested) {
        n = proto_build_inf(&s_tx[len], TX_BUF_SIZE - len, s_tx_seq);
        if (n > 0U) {
            len += n;
            s_tx_seq++;
            s_info_requested = false;
        }
    }

    /* 3. telemetry */
    if (tel_due) {
        telemetry_t t;
        telemetry_get(&t);
        n = proto_build_tel(&s_tx[len], TX_BUF_SIZE - len, s_tx_seq, &t);
        if (n > 0U) {
            len += n;
            s_tx_seq++;
        }
    }

    /* 4. log lines, as many as fit */
    log_entry_t e;
    while ((TX_BUF_SIZE - len) > PROTO_LINE_MAX) {
        if (s_log_reader.lost != 0U) {
            log_entry_t lost = { .ms = now, .level = LOG_LVL_WARN };
            memcpy(lost.tag, "LOG", 4);
            (void)snprintf(lost.msg, sizeof(lost.msg), "%lu log lines dropped on ESP link",
                           (unsigned long)s_log_reader.lost);
            s_log_reader.lost = 0U;
            n = proto_build_log(&s_tx[len], TX_BUF_SIZE - len, s_tx_seq, &lost);
        } else if (log_read(&s_log_reader, &e)) {
            n = proto_build_log(&s_tx[len], TX_BUF_SIZE - len, s_tx_seq, &e);
        } else {
            break;
        }
        if (n == 0U) {
            break;
        }
        len += n;
        s_tx_seq++;
    }

    if (len == 0U) {
        return;
    }
    s_tx_busy = true;
    s_tx_start_ms = now;
    if (HAL_UART_Transmit_DMA(&huart2, (uint8_t *)s_tx, (uint16_t)len) != HAL_OK) {
        s_tx_busy = false;
    } else {
        s_status.tx_frames++;
    }
}

/* -------------------------------------------------------------------------- */
/* Task                                                                       */
/* -------------------------------------------------------------------------- */
void esp_link_get_status(esp_status_t *st)
{
    app_crit_t c = app_crit_enter();
    *st = s_status;
    app_crit_exit(c);
}

static void manage_esp(uint32_t now)
{
    /* ---- ready handshake (ESP12_BUSY, debounced) ---- */
    const bool ready_pin = board_esp_ready();
    if (ready_pin) {
        s_unready_since = 0U;
        if (s_ready_since == 0U) {
            s_ready_since = now | 1U;
        }
    } else {
        s_ready_since = 0U;
        if (s_unready_since == 0U) {
            s_unready_since = now | 1U;
        }
    }
    const bool ready = (s_ready_since != 0U) && (now - s_ready_since) >= READY_DEBOUNCE_MS;
    if (ready != s_status.ready) {
        LOG_I("ESP", "ESP8266 %s", ready ? "ready" : "not ready");
        if (ready) {
            s_info_requested = true;
        }
    }
    s_status.ready = ready;
#if CFG_ESP_TX_ONLY_WHEN_READY
    if (!ready && s_unready_since != 0U && (now - s_unready_since) >= READY_DEBOUNCE_MS) {
        tx_pin_release(true);
    } else if (ready) {
        tx_pin_release(false);
    }
#endif

    /* ---- link supervision ---- */
    const bool link_ok = (s_last_rx_ms != 0U) && (now - s_last_rx_ms) < CFG_ESP_LINK_TIMEOUT_MS;
    if (link_ok != s_status.link_ok) {
        LOG_I("ESP", "link %s", link_ok ? "up" : "down");
        if (!link_ok) {
            s_status.clients = 0U;
        }
    }
    s_status.link_ok = link_ok;

#if CFG_ESP_POWERCYCLE_AFTER_MS > 0
    static uint32_t s_silent_since;
    if (link_ok) {
        s_silent_since = now;
    } else if ((now - s_silent_since) >= CFG_ESP_POWERCYCLE_AFTER_MS) {
        LOG_W("ESP", "no frames from ESP8266 for %lu s - power cycling it",
              (unsigned long)(CFG_ESP_POWERCYCLE_AFTER_MS / 1000U));
        board_esp_power(false);
        osDelay(CFG_ESP_POWER_OFF_MS);
        board_esp_power(true);
        s_status.power_cycles++;
        s_silent_since = HAL_GetTick();
    }
#endif
}

void esp_link_task(void *argument)
{
    (void)argument;
    s_task = osThreadGetId();
    log_reader_attach(&s_log_reader, (TaskHandle_t)s_task);
    supervisor_register(HB_ESPLINK, CFG_WDG_TASK_TIMEOUT_MS);

    uint32_t last_tel = 0U;
    uint32_t last_inf = HAL_GetTick();

    for (;;) {
        (void)osThreadFlagsWait(0x1U, osFlagsWaitAny, LOOP_PERIOD_MS);
        supervisor_kick(HB_ESPLINK);
        const uint32_t now = HAL_GetTick();

        process_rx();
        manage_esp(now);

        if ((now - last_inf) >= CFG_INFO_PERIOD_MS) {
            last_inf = now;
            s_info_requested = true;
        }
        bool tel_due = (now - last_tel) >= CFG_TEL_ESP_PERIOD_MS;

#if CFG_ESP_TX_ONLY_WHEN_READY
        if (!s_status.ready) {
            /* Nothing is sent while the ESP is not ready. Log lines stay in
             * the ring (the newest CFG_LOG_SLOTS are delivered once it comes
             * up, so the web page also shows the boot messages). Pending
             * ACKs are dropped: the ESP retries its commands. */
            s_ack_count = 0U;
            continue;
        }
#endif
        if (!s_tx_busy && tel_due) {
            last_tel = now;
        } else {
            tel_due = false;
        }
        send_pending(now, tel_due);
    }
}
