/**
 * @file    app_config.h
 * @brief   User configuration of the ESP8266 web interface firmware.
 */
#pragma once

// ---------------------------------------------------------------------------
// Wi-Fi access point (the ESP always runs as an AP; it never joins a network)
// ---------------------------------------------------------------------------
#define AP_SSID            "EBIKE-SNR8503M"
#define AP_PASSWORD        "ebike-2026"   // WPA2, 8..63 characters - CHANGE IT
#define AP_CHANNEL         6
#define AP_HIDDEN          0
#define AP_MAX_CLIENTS     4              // ESP8266 soft-AP supports up to 8
#define AP_IP              192, 168, 4, 1
#define AP_NETMASK         255, 255, 255, 0

// ---------------------------------------------------------------------------
// Link to the STM32 (UART0: GPIO1 TXD0 -> STM32 PA3, GPIO3 RXD0 <- STM32 PA2)
// ---------------------------------------------------------------------------
#define LINK_BAUD          115200
#define LINK_RX_BUFFER     2048           // Serial RX buffer (bytes)
#define LINK_MAX_BYTES_PER_RUN 512        // bound the time spent per loop
// GPIO5 drives the board net ESP12_BUSY (LED4 + STM32 PF9). HIGH = "ESP
// firmware ready": the STM32 only transmits while this line is high.
#define PIN_READY          5

// ---------------------------------------------------------------------------
// Protocol timing (docs/PROTOCOL.md)
// ---------------------------------------------------------------------------
#define PING_PERIOD_MS     1000           // $CMD PING keep-alive
#define CMD_ACK_TIMEOUT_MS 300
#define CMD_RETRIES        3
#define TEL_STALE_MS       2000           // no $TEL for this long = link down

// Defaults until the STM32 sends its $INF frame (must match App/config.h).
#define DEFAULT_SPEED_MIN  10
#define DEFAULT_SPEED_MAX  35

// ---------------------------------------------------------------------------
// Web
// ---------------------------------------------------------------------------
#define HTTP_PORT          80
#define SSE_TEL_PERIOD_MS  200            // telemetry push rate to browsers
#define SSE_MAX_LOG_PER_RUN 4             // log events pushed per loop
#define SSE_BACKLOG_LIMIT  6              // skip pushes above this queue depth
#define LOG_HISTORY_LINES  24             // lines kept for /api/log
#define LOG_JSON_MAX       176            // bytes per JSON log line

// Web console: command lines typed on the web page are sent to the STM32
// console ($CMD CON,<line>); the output appears in the web log. The STM32
// must also allow it (CFG_ALLOW_WEB_CONSOLE in App/config.h).
#define WEB_CONSOLE_ENABLE 1
#define CONSOLE_LINE_MAX   60             // characters per command line

// Optional debug output on UART1 TX (GPIO2, not routed to a header).
#define DEBUG_SERIAL1      0
