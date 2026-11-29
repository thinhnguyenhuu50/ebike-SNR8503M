/**
 * @file    log_tx.c
 * @brief   LogTx task: drains the log ring (and, every
 *          CFG_TEL_RS232_PERIOD_MS, a telemetry frame) to the RS232 port
 *          (USART1 -> MAX232 -> DB9) with DMA. The output uses exactly the
 *          frame format of the ESP link, so RS232 lines can be forwarded or
 *          parsed by the same tools.
 */
#include <string.h>
#include <stdio.h>

#include "cmsis_os.h"
#include "usart.h"
#include "config.h"
#include "log.h"
#include "protocol.h"
#include "supervisor.h"
#include "telemetry.h"

#define TX_BUF_SIZE 1024U

/* Binary semaphore created by CubeMX (freertos.c), given back by the USART1
 * TX-complete callback. */
extern osSemaphoreId_t uart_tx_semHandle;

static char         s_buf[TX_BUF_SIZE];
static log_reader_t s_reader;
static uint32_t     s_seq;

void logtx_task(void *argument)
{
    (void)argument;
    log_reader_attach(&s_reader, xTaskGetCurrentTaskHandle());
    supervisor_register(HB_LOGTX, CFG_WDG_TASK_TIMEOUT_MS);
    uint32_t last_tel = HAL_GetTick();

    for (;;) {
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
        supervisor_kick(HB_LOGTX);

        /* Wait for the previous DMA transfer to finish (owns s_buf). */
        if (osSemaphoreAcquire(uart_tx_semHandle, 300U) != osOK) {
            (void)HAL_UART_AbortTransmit(&huart1);
            (void)osSemaphoreRelease(uart_tx_semHandle);
            continue;
        }

        const uint32_t now = HAL_GetTick();
        size_t len = 0U;
        size_t n;

#if CFG_TEL_RS232_PERIOD_MS > 0
        if ((now - last_tel) >= CFG_TEL_RS232_PERIOD_MS) {
            telemetry_t t;
            last_tel = now;
            telemetry_get(&t);
            n = proto_build_tel(&s_buf[len], TX_BUF_SIZE - len, s_seq, &t);
            if (n > 0U) {
                len += n;
                s_seq++;
            }
        }
#else
        (void)last_tel;
#endif

        log_entry_t e;
        while ((TX_BUF_SIZE - len) > PROTO_LINE_MAX) {
            if (s_reader.lost != 0U) {
                log_entry_t lost = { .ms = now, .level = LOG_LVL_WARN };
                memcpy(lost.tag, "LOG", 4);
                (void)snprintf(lost.msg, sizeof(lost.msg), "%lu log lines dropped on RS232",
                               (unsigned long)s_reader.lost);
                s_reader.lost = 0U;
                n = proto_build_log(&s_buf[len], TX_BUF_SIZE - len, s_seq, &lost);
            } else if (log_read(&s_reader, &e)) {
                n = proto_build_log(&s_buf[len], TX_BUF_SIZE - len, s_seq, &e);
            } else {
                break;
            }
            if (n == 0U) {
                break;
            }
            len += n;
            s_seq++;
        }

        if (len == 0U ||
            HAL_UART_Transmit_DMA(&huart1, (uint8_t *)s_buf, (uint16_t)len) != HAL_OK) {
            (void)osSemaphoreRelease(uart_tx_semHandle);
        }
        /* else: released by HAL_UART_TxCpltCallback */
    }
}
