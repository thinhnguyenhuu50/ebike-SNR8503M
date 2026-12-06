# ESP8266 web interface (ESP-12E on the dev board)

Wi-Fi **access point** + web server showing the controller's live telemetry
(same data as the LCD), a **max-speed** control, and the STM32's RS232 debug
log streamed live.

* Board: ESP-12E (ESP8266EX, 4 MB flash) on the STM32F407ZGT6 dev board.
* UART0 (GPIO1 TXD0 / GPIO3 RXD0) ↔ STM32 USART2 (PA3/PA2) through 330 Ω,
  115200 8N1, protocol in [`docs/PROTOCOL.md`](../docs/PROTOCOL.md).
* GPIO5 → board net `ESP12_BUSY` (LED4 and STM32 PF9) = **"ESP ready"**: driven
  high once the web server runs; the STM32 only transmits while it is high.
* STM32 PF10 (`ESP12_PWR`) switches the ESP supply; the STM32 power-cycles the
  ESP if it stays silent for 60 s (`CFG_ESP_POWERCYCLE_AFTER_MS`).

## Build and flash

```bash
cd esp8266
pio run                  # firmware
pio run -t upload        # flash firmware
pio run -t uploadfs      # gzip web files, build LittleFS image, flash it
pio device monitor       # 115200: shows the STM32 <-> ESP frames
```

Flashing goes through the board's CH340 (USB-C "USB1"): set **DIP switch SW2
to ON** (connects the CH340 to ESP UART0; auto-reset/boot via DTR/RTS). The
STM32 releases its TX line while the ESP is not "ready", so flashing works
with the STM32 running. Set **SW2 OFF** for normal operation so the CH340
does not load the link.

Configuration: [`include/app_config.h`](include/app_config.h) — **change
`AP_PASSWORD`** (default SSID `EBIKE-SNR8503M`, password `ebike-2026`, IP
`192.168.4.1`).

## Why the tasks are cooperative and not FreeRTOS

The requirement asked for FreeRTOS tasks. The **Arduino ESP8266 core is built
on Espressif's NON-OS SDK and has no FreeRTOS scheduler**; FreeRTOS exists
only in the separate ESP8266_RTOS_SDK, which PlatformIO ships as an old v1.5
without LittleFS, `uploadfs` support or an async web server. Requirements 4–6
(LittleFS, gzip/caching, ESPAsyncWebServer) are only achievable on the
Arduino core, so the requested task split is kept as **cooperative tasks**
(`src/coop_task.h`) connected by bounded queues:

| Task | File | Role |
|---|---|---|
| UART RX | `uart_rx_task.*` | assembles lines, checks CRC, routes `$TEL`/`$INF` → `telQueue`, `$LOG` → `logQueue`, `$ACK` → `ackQueue` |
| Telemetry cache | `telemetry_cache.*` | converts the latest `$TEL`/`$INF` to JSON documents |
| Log buffer/stream | `log_stream.*` | keeps the last 24 log lines for `/api/log`, queues new ones for SSE |
| Command TX | `cmd_tx_task.*` | sends `$CMD` frames one at a time, waits for `$ACK` (300 ms, 3 tries), 1 s `PING` keep-alive |
| Web | `web_task.*` | HTTP routes, SSE push (telemetry 5 Hz, ESP status 1 Hz, log lines, command results) |

On the NON-OS core the async web callbacks run in the SDK context and never
preempt `loop()` (and vice versa), so the queues need no mutexes. On an ESP32
each `run()` would become a FreeRTOS task body and `RingQueue` would map onto
`xQueueSend/xQueueReceive` one-to-one. If FreeRTOS on the Wi-Fi side is a hard
requirement, the board's ESP-12E would have to be replaced by an ESP32 module.

## Web files, gzip and caching

`data/index.html`, `data/style.css`, `data/app.js` are the sources.
`tools/gzip_web.py` writes `data/*.gz` (gzip -9, fixed timestamp). It runs
automatically before `buildfs`/`uploadfs` (`extra_scripts = pre:…`) and can be
run by hand: `python3 tools/gzip_web.py`.

| Request | Served file | Headers |
|---|---|---|
| `/`, `/index.html` | `index.html.gz` (or plain) | `Cache-Control: no-cache`, `Content-Encoding: gzip`, `Vary: Accept-Encoding` |
| `/style.css?v=1.0.0`, `/app.js?v=1.0.0` | `*.gz` (or plain) | `Cache-Control: public, max-age=31536000, immutable` |
| `/api/*` | generated | `Cache-Control: no-store` |

The `.gz` variant is sent only when the browser's `Accept-Encoding` contains
`gzip`; otherwise the plain file is served. **When you edit `style.css` or
`app.js`, bump `?v=` in `index.html`** (browsers keep the old version for a
year otherwise); `index.html` itself is always revalidated.

## HTTP API

| Method / path | Response |
|---|---|
| `GET /api/state` | `{"tel":{…TEL fields…},"info":{…INF fields…},"esp":{"up","clients","heap","link","age","rx","crc","tx","to","smin","smax"}}` |
| `GET /api/log` | `[{"t":ms,"l":"I","g":"CTRL","m":"…"}, …]` (oldest first) |
| `POST /api/maxspeed` (form `kmh=25`) | `202 {"id":n}`; result arrives as SSE `cmd` `{"id":n,"ok":true,"code":0,"text":"maxs=25"}`; `400` out of range, `503` queue full |
| `POST /api/console` (form `line=status`) | `202 {"id":n}`; the command output arrives as SSE `log` lines (`web> status` first), the result as SSE `cmd` (`"text":"ok"`); `400` empty/too long/invalid character (`,` `*` `$`), `403` disabled (`WEB_CONSOLE_ENABLE 0`), `503` queue full |
| `GET /events` (SSE) | events `state` (on connect), `tel`, `esp`, `log`, `cmd` |

The web UI exposes the max-speed setting and a **console box** under the log
(with quick buttons `status`, `fg`, `tasks`, `crash`, `help`; ↑/↓ recall
previous lines). The console accepts the same commands as the RS232 port, so
it can also switch the throttle source (`src pot|ext`, still release-to-arm)
or `reboot` the STM32 (refused while the motor is driven). The `THR` remote
throttle command is not reachable from the browser and is disabled in the
STM32 firmware by default. To remove the console, set `WEB_CONSOLE_ENABLE 0`
here and/or `CFG_ALLOW_WEB_CONSOLE 0` in `App/config.h`.

## Resource use

`pio run` reports ~44 KB static RAM (53 %) and ~340 KB flash. The remaining
heap (~35 KB at runtime) serves up to `AP_MAX_CLIENTS` = 4 stations; SSE
pushes are skipped while a client's queue is backed up.
