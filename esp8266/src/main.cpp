/**
 * @file    main.cpp
 * @brief   ESP8266 (ESP-12E) Wi-Fi access point + web interface for the
 *          STM32F407 / SNR8503M e-bike throttle controller.
 *
 * Task split (cooperative, see coop_task.h for why not FreeRTOS):
 *   UartRxTask      UART RX parsing of STM32 frames
 *   TelemetryCache  latest telemetry / device info as JSON
 *   LogStream       STM32 debug log buffering + streaming
 *   CmdTxTask       command TX to the STM32 (ACK, timeout, retries, PING)
 *   WebTask         HTTP server, REST API, Server-Sent Events
 * Inter-task data only travels through the bounded queues defined below.
 */
#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "app_config.h"
#include "cmd_tx_task.h"
#include "coop_task.h"
#include "log_stream.h"
#include "messages.h"
#include "telemetry_cache.h"
#include "uart_rx_task.h"
#include "web_task.h"

// ----------------------------- queues -------------------------------------
RingQueue<LineMsg, 3>    telQueue;
RingQueue<LineMsg, 8>    logQueue;   // absorbs console output bursts
RingQueue<AckMsg, 4>     ackQueue;
RingQueue<CmdRequest, 4> cmdQueue;
RingQueue<CmdResult, 4>  resultQueue;
RingQueue<LogJson, 6>    sseLogQueue;

// ----------------------------- tasks --------------------------------------
static UartRxTask     uartRx;
static TelemetryCache telemetry;
LogStream             logStream;
static CmdTxTask      cmdTx;
static WebTask        web(telemetry, uartRx, cmdTx);
static Scheduler      scheduler;

static void startAccessPoint()
{
    WiFi.persistent(false);       // do not write credentials to flash
    WiFi.mode(WIFI_AP);
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
    const IPAddress ip(AP_IP);
    const IPAddress mask(AP_NETMASK);
    WiFi.softAPConfig(ip, ip, mask);
    const bool ok = WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, AP_HIDDEN, AP_MAX_CLIENTS);

    char msg[96];
    snprintf(msg, sizeof(msg), "AP '%s' %s, http://%s/", AP_SSID, ok ? "started" : "FAILED",
             WiFi.softAPIP().toString().c_str());
    logStream.addLocal(ok ? 'I' : 'E', msg);
#if DEBUG_SERIAL1
    Serial1.println(msg);
#endif
}

void setup()
{
    // Not ready yet: the STM32 keeps quiet and releases its TX line.
    pinMode(PIN_READY, OUTPUT);
    digitalWrite(PIN_READY, LOW);

    // UART0 is the STM32 link: no debug output may appear on it.
    Serial.setRxBufferSize(LINK_RX_BUFFER);
    Serial.begin(LINK_BAUD);
    Serial.setDebugOutput(false);
#if DEBUG_SERIAL1
    Serial1.begin(115200);
    Serial1.setDebugOutput(true);
#endif

    startAccessPoint();

    scheduler.add(&uartRx);
    scheduler.add(&telemetry);
    scheduler.add(&logStream);
    scheduler.add(&cmdTx);
    scheduler.add(&web);
    scheduler.begin();

    // Discard anything received while booting, then signal "ready".
    while (Serial.available() > 0) Serial.read();
    digitalWrite(PIN_READY, HIGH);
    logStream.addLocal('I', "web interface ready");
}

void loop()
{
    scheduler.runOnce();
    // Give the SDK (Wi-Fi, TCP, async web callbacks) the CPU every pass.
    yield();
}
