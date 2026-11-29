# Bring-up and test procedure

## ⚠️ Safety warnings — read first

* An e-bike hub motor can produce enough torque to injure you or throw the
  bike. **Until stage 6 is complete the wheel must be off the ground** (bike on
  a stand, or the motor clamped on the bench), with nothing that can be caught
  in the spokes, and you must be able to cut power instantly.
* Keep a **reachable power cut-off** (key switch / contactor / pulled
  connector) between the battery and the SNR8503M during every test.
* Li-ion packs can deliver hundreds of amps into a short. Always use the
  **fuse** from docs/PINOUT.md §7, insulated connectors, and never work on the
  wiring with the battery connected.
* Use a **current-limited bench supply** (≤ 1–2 A) for the first powered tests,
  not the battery. The manual itself recommends low voltage and low current
  while searching the Hall/phase relationship (§6.2).
* The STM32 firmware is a **controller of a controller**: the SNR8503M has its
  own protections, but neither board is certified for road use. You are
  responsible for local e-bike regulations (speed limits, pedal assist rules,
  power limits). Treat this as a prototype.
* Never debug (halt) the STM32 with the motor able to turn: the PWM keeps its
  last duty until the watchdog resets the MCU (≈ 1 s).
* The SNR8503M needs a heatsink above 5 A (manual §6.3). It shuts down at
  95 °C MOS temperature (fault code 6) — fit the heatsink before riding.
* Change the Wi-Fi password (`esp8266/include/app_config.h`). Remote throttle
  stays disabled (`CFG_ALLOW_REMOTE_THROTTLE 0`) — do not enable it on a
  rideable bike.

Tools: multimeter, oscilloscope (or logic analyser), current-limited bench
supply (≥ the battery voltage, e.g. 0–60 V / 2 A), USB-RS232 adapter for the
DB9 (115200 8N1), ST-Link, phone/laptop with Wi-Fi.

---

## Stage 0 — software

1. Apply docs/CUBEMX_CHECKLIST.md, regenerate, `git diff` should only show
   cosmetic changes in `Core/`.
2. `cmake --preset Debug && cmake --build build/Debug` → 0 warnings.
3. `make -C tests/host` → `ALL TESTS PASSED`, `CROSS TESTS PASSED`.
4. Review `App/config.h`: battery thresholds for **your** pack (36 V default),
   motor/wheel values (`TODO(verify)` items, docs/ASSUMPTIONS.md).

## Stage 1 — dev board alone (nothing on P10/P11)

1. Power the dev board from 12 V. Flash (`--target Flash`).
2. RS232 terminal (115200): expect
   `$LOG,…,I,SYS,e-bike throttle controller fw 1.0.0 …, reset cause: power-on`,
   `…SET,settings loaded…` (or "no valid settings… defaults" on first boot),
   `…CTRL,control loop started…`, then one `$TEL` per second.
3. Type `status`, `tasks`, `help`. `tasks` must show every task with
   ≥ 50 words of free stack.
4. LCD: dashboard, state **ARMING** or **READY**, source POT, Wi-Fi "off" (ESP
   not flashed yet). Turn VR1 fully counter-clockwise → state READY.
5. **PWM on PC6 (P11-6)** with the scope, VR1 at minimum: flat 0 V.
   Turn VR1 up: 5 kHz PWM, duty from 10 % to ~(10 % + 90 % × cap) — with the
   default 15 km/h limit and 35 km/h calibration, full VR1 gives
   10 % + 90 % × 42.9 % ≈ 48.6 %. The THR/OUT bars and "PWM" value follow,
   ramping over ~2 s.
6. **Arming**: set VR1 to mid-travel, press the board RESET: output stays
   0 V, LCD "Release throttle to arm"; turn VR1 to minimum → READY.
7. **Brake**: with PWM active, short PD2 (P10-2) to GND: PWM drops to 0 V
   immediately (scope single-shot: < 0.2 ms), LCD state BRAKE, LED blinks fast.
   Remove the short: output stays 0 until VR1 returns to minimum.
8. **Max speed**: LCD → "Max >" → slider, "−", "+" (hold to repeat). Wait 2 s
   ("Saved"), reset the board: the value persists. Range is limited to 10–35.
9. **Source switch**: toggle "External throttle" with nothing connected on PC3:
   after 0.1 s fault `THR` (wire open), output 0. Toggle back → ARMING → READY.
10. **Watchdog / crash path** (optional): `reboot` command; the next boot shows
    reset cause `software`.

## Stage 2 — ESP8266

1. SW2 ON, `cd esp8266 && pio run -t upload && pio run -t uploadfs`, SW2 OFF.
2. Reset the dev board. LED4 lights (ESP ready). LCD shows the Wi-Fi symbol
   with a client count once your phone connects.
3. Join `EBIKE-SNR8503M`, open `http://192.168.4.1/`: badges "Web: live",
   "Controller: online"; values match the LCD; the log panel shows the boot log.
4. Set the max speed on the web page → "Max speed set to … (saved in EEPROM)",
   the LCD max-speed value changes. Set it on the LCD → the web page follows.
5. Browser dev tools → Network: `style.css`/`app.js` are served with
   `Content-Encoding: gzip` and `Cache-Control: … max-age=31536000`.

## Stage 3 — interface circuits, still no SNR8503M

1. Build the PWM buffer (PINOUT §4.1). With 5 V present, scope the buffer
   output: 0/5 V PWM following VR1. Hold the STM32 in reset (keep RESET
   pressed) → output must be a steady **0 V** (pull-down works). Power the dev
   board off → 0 V.
2. Fit the FG divider (§4.2). Feed a 0–5 V square wave (function generator or a
   spare GPIO) of 100 Hz into the divider: `status` shows a speed; with
   23 pole pairs / 1590 mm, 100 Hz ≈ 24.9 km/h, 261 rpm.
3. Simulate an SNR8503M fault: 4 × (200 ms low, 200 ms high) then 2 s high,
   repeated: after two groups the LCD shows `MOD4(locked rotor)` and state FAULT.
4. External throttle (§4.4): released ≈ 0.8 V → 0 %, full ≈ 4.2 V → 100 %
   (`status` prints `ext … mV`). Adjust `CFG_EXT_THR_MIN_MV/MAX_MV` to your
   throttle (add ~0.2 V margin at both ends).
5. Battery divider (§4.5) from the bench supply: `status` battery value within
   1 % of the meter; lower the supply below `CFG_BATT_UV_MV` → UV fault after
   0.5 s.

## Stage 4 — SNR8503M powered, motor NOT connected

1. Bench supply 24–36 V, 1 A limit → SNR8503M VCC/GND. Connect the control
   port (GND, VSP/PWM via buffer, FG via divider). Leave the motor and Hall
   connector unplugged.
2. Module LED flashes at 1 Hz (standby, manual §6.1), FG low, LCD READY.
3. Apply throttle: the module may flag a Hall/locked-rotor fault (no motor):
   observe the FG fault code on the LCD/web (`MOD…`) — this proves the fault
   decoding path end-to-end. Throttle output is cut while it is shown.

## Stage 5 — motor connected, wheel off the ground, current-limited

1. Connect the motor phases (≥ 2.5 mm²) and the 5-wire Hall harness. Bench
   supply ≤ 36 V, 2 A limit.
2. Throttle source POT, max speed 10 km/h. Raise VR1 slowly. If the motor
   shakes, is noisy, draws high current or the module reports a locked-rotor
   fault, try the next phase combination from the manual's table (§6.2, six
   combinations, only one is correct). Power off between attempts.
3. Direction wrong? Swap with the CW/CCW link (pin 11 open/GND), power off.
4. **Wheel calibration**: power off the motor supply, `fg`, turn the wheel by
   hand exactly 10 turns forward, `fg` again: `(difference) / 10` = pole pairs
   × gear ratio. Set `CFG_MOTOR_POLE_PAIRS` and `CFG_MOTOR_GEAR_RATIO_X100`
   (e.g. 230 pulses per 10 turns → 23 pole pairs, gear 100). Measure the wheel
   circumference with a roll-out → `CFG_WHEEL_CIRCUMFERENCE_MM`.
5. **Speed calibration**: max speed 35, VR1 to maximum, read the steady wheel
   speed on the LCD → set `CFG_SPEED_AT_FULL_DUTY_KMH` to that value (no-load
   top speed). Rebuild, flash.
6. Limit test: max speed 15 km/h, full throttle → speed settles at or below
   15 km/h (no-load speed is ~linear in duty); limiter shows ACTIVE only if
   the governor intervenes.
7. Brake test while turning: pull the lever → PWM 0 immediately, motor coasts.
8. Fault tests: unplug the external throttle while selected → THR fault, output
   0. Disconnect the Hall harness → module fault code (expect locked rotor) →
   output 0.

## Stage 6 — battery, then supervised riding

1. Battery with fuse, key switch and anti-spark connector. Repeat stage 5
   steps 6–8 on the stand with the real battery; check the heatsink temperature
   after 5 minutes at medium throttle.
2. First ride: max speed 10 km/h, external throttle, empty area, helmet. Check
   brake cut-off on both levers, release-to-arm behaviour, display readability.
3. Increase the limit in small steps; verify the speed shown against a GPS
   phone app and re-tune `CFG_SPEED_AT_FULL_DUTY_KMH` /
   `CFG_WHEEL_CIRCUMFERENCE_MM` if needed.

## Acceptance checklist

- [ ] PWM is 0 V during reset, unpowered STM32, brake, every cutting fault
- [ ] Throttle must return to zero after boot, brake and source change
- [ ] Max speed adjustable on LCD (slider + ±1) and web; persists over reset
- [ ] Speed never exceeds the limit by more than ~1 km/h on the stand
- [ ] FG fault codes appear on LCD and web
- [ ] RS232 shows `$LOG`/`$TEL`; web log shows the same lines live
- [ ] Watchdog: `tasks` healthy after 1 h; no unexpected resets (`crash`)
