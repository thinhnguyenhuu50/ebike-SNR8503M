# E-bike throttle controller — STM32F407 + SNR8503M + ESP8266

An STM32F407ZGT6 development board generates the throttle PWM for a
**SNR8503M 6–80 V / 20 A Hall BLDC module** driving an e-bike hub motor, with
an LVGL touch dashboard, brake/fault handling, a persistent maximum-speed
limit (10–35 km/h), an RS232 debug log, and a Wi-Fi web interface served by
the board's ESP-12E.

```
 potentiometer VR1 ─┐                    ┌──────────── LCD 240×320 + touch (LVGL)
 e-bike throttle ───┤   STM32F407ZGT6    ├── USART1 ── MAX232 ── DB9  (RS232 log/console)
 brake (active low)─┤  100 Hz control    ├── USART2 ── ESP-12E ── Wi-Fi AP + web UI
 battery divider ───┤  loop, safety,     ├── I2C1 ──── AT24C512 (max speed)
 FG / Hall taps ────┘  FreeRTOS          └── PC6 PWM ─ 5 V buffer ─ SNR8503M VSP/PWM ─ motor
```

## Deliverables

| # | Deliverable | Where |
|---|---|---|
| 1 | Pinout and wiring (P10/P11 headers, levels, pull-ups, fusing, grounding) | [docs/PINOUT.md](docs/PINOUT.md) |
| 2 | STM32CubeMX change checklist (the `.ioc` is untouched) | [docs/CUBEMX_CHECKLIST.md](docs/CUBEMX_CHECKLIST.md) |
| 3 | STM32 firmware (modules in `App/`, settings in `App/config.h`) and throttle mapping | [App/](App/), [docs/FIRMWARE.md](docs/FIRMWARE.md) |
| 4 | ESP8266 PlatformIO project (firmware, `data/` web files, gzip step) | [esp8266/](esp8266/), [esp8266/README.md](esp8266/README.md) |
| 5 | Serial/UART protocol specification | [docs/PROTOCOL.md](docs/PROTOCOL.md) |
| 6 | Bring-up and test procedure + safety warnings | [docs/BRINGUP.md](docs/BRINGUP.md) |
| 7 | Assumptions / values to verify (TODO list) | [docs/ASSUMPTIONS.md](docs/ASSUMPTIONS.md) |

## Quick start

```bash
# STM32 (after applying docs/CUBEMX_CHECKLIST.md in CubeMX)
cmake --preset Debug && cmake --build build/Debug
cmake --build build/Debug --target Flash

# ESP8266 (DIP switch SW2 = ON while flashing)
cd esp8266 && pio run -t upload && pio run -t uploadfs

# Host tests (protocol, FG decoding, STM32<->ESP interoperability) and LCD preview
make -C tests/host && make -C tests/host preview
```

Then follow [docs/BRINGUP.md](docs/BRINGUP.md) stage by stage — wheel off the
ground until stage 6.

## Repository layout

| Path | Content |
|---|---|
| `App/` | application modules (control, safety, throttle, motor sensing, settings, link, log, GUI) |
| `Core/`, `cmake/stm32cubemx/`, `Drivers/STM32F4xx_HAL_Driver/` | CubeMX-generated code (kept in sync with the checklist) |
| `Drivers/LCD`, `Drivers/Touch`, `Drivers/EEPROM` | board drivers |
| `Middlewares/Third_Party/` | FreeRTOS, LVGL (submodule), `lv_conf.h` |
| `esp8266/` | PlatformIO project for the ESP-12E |
| `tests/host/` | host-side unit tests and LCD preview renderer |
| `docs/` | documentation listed above |

## Safety

This is a prototype controller for a vehicle. Read the safety section of
[docs/BRINGUP.md](docs/BRINGUP.md) before powering a motor. The throttle PWM
is designed to fail low (external pull-down + buffer, forced-low timer output,
brake interrupt, watchdog), but you must verify every protection on your
hardware before riding, and respect local e-bike regulations.
