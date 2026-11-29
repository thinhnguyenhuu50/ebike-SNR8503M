/**
 * @file    esp_link.h
 * @brief   UART link to the on-board ESP-12E (USART2: PA2 TX -> ESP RXD0,
 *          PA3 RX <- ESP TXD0, 115200 8N1, DMA in both directions).
 *
 * STM32 -> ESP: $TEL (every CFG_TEL_ESP_PERIOD_MS), $INF, $LOG, $ACK
 * ESP -> STM32: $CMD (MAXSPD, SRC, THR, PING, INFO)
 */
#ifndef ESP_LINK_H
#define ESP_LINK_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool     ready;        /**< ESP12_BUSY line high (ESP firmware running) */
    bool     link_ok;      /**< valid frame received recently              */
    uint8_t  clients;      /**< Wi-Fi stations connected (from PING)       */
    uint32_t rx_frames;
    uint32_t rx_errors;    /**< CRC/format errors                          */
    uint32_t tx_frames;
    uint32_t power_cycles;
} esp_status_t;

/** Starts USART2 reception (call before the scheduler starts). */
void esp_link_init(void);

/** FreeRTOS task entry. */
void esp_link_task(void *argument);

void esp_link_get_status(esp_status_t *st);

/** UART callbacks (dispatched from the HAL callbacks). */
void esp_link_on_rx_event(void);
void esp_link_on_tx_done(void);
void esp_link_on_error(void);

#endif /* ESP_LINK_H */
