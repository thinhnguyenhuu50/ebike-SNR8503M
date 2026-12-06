# STM32 firmware — architecture and throttle mapping

Target: STM32F407ZGT6 dev board, STM32 HAL + FreeRTOS (CMSIS-RTOS2) + LVGL,
built with CMake/Ninja (`arm-none-eabi-gcc`). All adjustable values are in
[`App/config.h`](../App/config.h).

## 1. Build, flash, test

```bash
cmake --preset Debug            # or Release
cmake --build build/Debug       # 0 warnings expected
cmake --build build/Debug --target Flash   # OpenOCD + ST-Link
make -C tests/host              # host unit + STM32<->ESP interoperability tests
make -C tests/host preview      # renders the LCD screens to tests/host/build/*.ppm
```

## 2. Modules (`App/`)

| Folder | Files | Responsibility |
|---|---|---|
| `config.h` | | every tunable value, compile-time sanity checks |
| `AppMain/` | `app_main.c` | `app_preinit()` (before RTOS), task creation, Service task |
| `Board/` | `board.c`, `board_callbacks.c` | reset cause, crash record (CCM RAM), CPU-fault handler, RTOS-aware `HAL_Delay`, I2C lock, ESP pins, the single definition of each HAL callback |
| `Common/` | `app_types.*`, `app_time.*`, `app_crit.h`, `crc16.*` | shared enums/fault bits, 1 µs TIM5 time base, critical sections usable before/after scheduler start, CRC-16 |
| `Throttle/` | `throttle_out.*` | TIM3 CH1 PWM, forced-off state, ISR-safe kill |
| | `analog_in.*` | ADC1 5-channel DMA scan, VREFINT-corrected mV, sequence self-check, stall recovery |
| `Motor/` | `motor_sense.*` | FG speed/RPM, SNR8503M fault-code decoder, optional Hall taps, interrupt-storm guard |
| `Safety/` | `safety.*` | brake EXTI + debounce, fault evaluation (persistence, hysteresis) |
| | `supervisor.*` | task heartbeats, IWDG feeding, PWM cut on stall |
| `Settings/` | `settings.*` | max speed (and optionally source) in the AT24C512, A/B slots + CRC, deferred writes |
| `Control/` | `control.*`, `telemetry.*` | 100 Hz control loop, telemetry snapshot |
| `Link/` | `protocol.*` | frame format, CRC, command execution (docs/PROTOCOL.md) |
| | `esp_link.*` | USART2 DMA link to the ESP-12E, ready handshake, ESP power cycling |
| `Log/` | `log.*`, `log_tx.c` | non-blocking log ring with two readers, RS232 output task |
| | `console.*` | RS232 command console (CubeMX task `CommandParser`) |
| `GUI/` | `gui.c`, `gui_screens.c` | LVGL glue (DMA flush, touch), dashboard + max-speed screens |

Hardware drivers stay in `Drivers/` (LCD, Touch, EEPROM). The former
`Drivers/Rs232` and `Drivers/Sensor` app code moved into `App/Log` and
`App/Throttle`.

## 3. Tasks

| Task | Prio | Period | Stack | Notes |
|---|---|---|---|---|
| Supervisor | Realtime | 20 ms | 1.5 kB static | refreshes the IWDG only if all heartbeats are fresh; cuts PWM and resets on a stall |
| Control | High | 10 ms | 2 kB static | the throttle loop (below) |
| EspLink | AboveNormal | ≤10 ms / event | 2 kB static | USART2 RX parse, TX telemetry 10 Hz, logs, ACKs |
| GUI_Task (CubeMX) | Normal | ≤10 ms | 8 kB static | LVGL, refresh 100 ms |
| CommandParser (CubeMX) | Normal | event | 2 kB | RS232 + web console |
| ledBlinkingTask (CubeMX) | Normal | 1 s / 250 ms | 512 B | 4 Hz blink on brake/fault |
| LogTx | BelowNormal | event / 100 ms | 1.5 kB static | log ring + 1 Hz telemetry → RS232 |
| Service | Low | 100 ms | 1.5 kB static | deferred EEPROM writes |

Interrupts (all priority 5, FreeRTOS-safe): EXTI2 brake, EXTI9_5 FG,
EXTI15_10 Hall taps, USART1/2 + their DMA streams, DMA2 Stream1 (LCD).

## 4. Throttle mapping (derived from the SNR8503M manual)

What the manual specifies for control-port pin 8 **VSP/PWM**:

* "VSP speed regulation 0.5–5 V" (analog) **or** "PWM speed regulation
  1–20 kHz, duty cycle 10–100 %"; input type "I, 5 V, default Low".
* "The default is open loop control" — duty sets the motor voltage, i.e.
  roughly the no-load speed.
* FG: "Speed RPM = FG frequency Hz × 60 / pole pairs"; fault codes as 200 ms
  low pulses.

The firmware therefore drives pin 8 with a **5 kHz PWM** (middle of the
1–20 kHz window, `CFG_PWM_FREQ_HZ`), level-shifted to 5 V, and maps:

```
 duty = 0 %                                   if out < CFG_OUTPUT_ZERO_PERMILLE (motor stopped)
 duty = DMIN + out × (DMAX − DMIN) / 100 %    otherwise
        DMIN = CFG_PWM_DUTY_MIN_PERMILLE = 10 %   (manual: minimum regulating duty)
        DMAX = CFG_PWM_DUTY_MAX_PERMILLE = 100 %
```

`out` (0…100 %) is the ramped, speed-limited throttle:

```
 input ── deadband (3 %) ── arming ── speed-limit cap ── governor ── ramp ── out
```

1. **Input** (0…100 %): potentiometer VR1 (raw 150…3950 counts) or external
   Hall throttle (1.1…3.9 V at the wire), selectable on the LCD; remote value
   only if `CFG_ALLOW_REMOTE_THROTTLE` = 1.
2. **Deadband** 3 %, rescaled so the output starts smoothly at 0.
3. **Arming interlock**: after boot, brake, a cutting fault or a source change
   the input must be ≤ deadband for 200 ms before the output is enabled
   ("Release throttle to arm" on the LCD).
4. **Speed limit (open loop)**: the limit is looked up in the measured
   calibration table `CFG_SPEED_CAL_TABLE` ({duty ‰, speed 0.1 km/h} pairs,
   linear between points, `App/Control/speed_cal.c`) to get the duty that
   gives that speed, then converted back to the 0…100 % output scale:
   `cap = (duty_for(max_speed) − DMIN) / (DMAX − DMIN)`. A table is needed
   because the wheel only starts turning at ≈ 30 % duty, not at DMIN = 10 %:
   assuming speed ∝ (duty − 10 %) made the bike reach only ~55–90 % of the
   set limit. Current table: 15 km/h limit → duty 71.9 % → cap 68.8 %.
   `CFG_LIMIT_MODE_SCALE` (default): full twist = cap, so the whole throttle
   travel is usable. `CFG_LIMIT_MODE_CLAMP`: `min(input, cap)`.
5. **Over-speed governor (closed loop, FG speed)**: if the measured speed
   exceeds the limit, the allowed output is reduced at 40 %/s per km/h of
   over-speed (`CFG_GOV_DOWN_PERMILLE_PER_KMH_S` = 400 ‰); it recovers at
   15 %/s once 0.5 km/h below the limit. It only ever reduces the output
   (downhill, mis-calibration).
6. **Ramp**: up 50 %/s (0→100 % in 2 s), down 250 %/s; brake and cutting
   faults bypass the ramp (output 0 immediately).

Example with defaults (limit 15 km/h, external throttle at 60 % after deadband):
`target = 60 % × 68.8 % = 41.3 %` → `duty = 10 % + 41.3 % × 90 % = 47.2 %`.

## 5. Safety behaviour

| Event | Reaction |
|---|---|
| Boot / reset | PWM pin high-Z (external pull-down) → 0 V; timer starts forced low; output only after arming |
| Brake lever (PD2 low) | EXTI ISR forces the PWM low within µs; output 0 until released 50 ms **and** throttle back to 0 |
| Battery < `CFG_BATT_UV_MV` for 0.5 s | `FLT_BATT_UV` → output 0 until > `CFG_BATT_UV_RECOVER_MV` and re-armed |
| Battery > `CFG_BATT_OV_MV` | `FLT_BATT_OV` → output 0 |
| Current > `CFG_OC_LIMIT_MA` for 0.1 s (if sensor fitted) | `FLT_OVERCURRENT`, latched until < ½ limit for 1 s |
| External throttle < 0.4 V or > 4.7 V for 0.1 s | `FLT_THROTTLE` (broken/shorted wire) → output 0 |
| SNR8503M fault code on FG (confirmed twice) | `FLT_MODULE` + code name on LCD/web → output 0 |
| ADC overrun / DMA stopped / wrong CubeMX sequence | `FLT_ADC` → output 0, ADC restarted |
| Remote throttle not refreshed for 0.5 s | `FLT_REMOTE_LINK` → output 0 |
| FG/Hall interrupt storm | line masked 100 ms, `FLT_SENSOR_NOISE` warning (speed invalid, open-loop cap still active) |
| Control task stalls > 100 ms | Supervisor forces PWM low, logs, records a crash, resets |
| Any other monitored task stalls > 3 s | same as above |
| HardFault/BusFault/…/stack overflow/malloc fail/Error_Handler | PWM hard-killed (pin → GPIO low), crash record (survives reset), reset |
| Supervisor itself dead | IWDG (~1 s) resets the MCU → pin high-Z → 0 V |

The previous crash is reported at boot on RS232/web and with `crash`.

## 6. Logging and RS232 console

RS232 (DB9, 115200 8N1) carries the same frames as the ESP link
(`$LOG`, `$TEL` once per second) — see docs/PROTOCOL.md. Commands (type and
press Enter; answers come back as `$LOG,…,CON,…` lines):

| Command | Action |
|---|---|
| `help` | list commands |
| `status` | state, throttle chain, speed, battery, faults, ESP link |
| `max 25` | set max speed (10…35 km/h), saved to EEPROM after 1.5 s |
| `src pot` / `src ext` | select the throttle source |
| `fg` | FG pulse count since boot (wheel calibration, docs/BRINGUP.md) |
| `tasks` | heap + per-task stack high-water marks |
| `crash` | previous crash record / reset cause |
| `reboot` | software reset (refused while the motor is driven) |
| `$CMD,…*CRC` | any protocol command (RS232 only) |

The same commands can be typed in the console box under the log on the web
page (`$CMD CON,<line>`, docs/PROTOCOL.md §4). The ESP link task only hands
the line over; it runs in the `CommandParser` task like an RS232 line, and the
output appears in the web log (and on RS232) after an echo `web> <line>`.
Disable with `CFG_ALLOW_WEB_CONSOLE 0`.

## 7. Persistence

`max_speed_kmh` is stored in the on-board AT24C512 (I2C1, 0xA0) in two
128-byte pages (0x0100 / 0x0180) with magic, version, 16-bit sequence and
CRC-16; each save goes to the older slot and is read back for verification.
Writes happen 1.5 s after the last change (slider drags don't wear the
EEPROM). Blank/corrupt EEPROM → `CFG_MAX_SPEED_DEFAULT_KMH` (15 km/h). The
throttle source is not persisted by default (`CFG_PERSIST_SOURCE` = 0): the
controller always boots on the potentiometer, as required.
