# Pinout and wiring — STM32F407ZGT6 dev board ↔ SNR8503M ↔ e-bike

All external wiring goes through the dev board's two 2×5 headers **P11** and
**P10** (schematic sheet "Debug": `Header 5X2`). Everything else (LCD, touch,
potentiometer, RS232, ESP-12E, EEPROM) is already on the board.

> ⚠️ **Read the whole page before wiring.** Several SNR8503M signals are 5 V
> while the STM32 runs at 3.3 V, the battery can reach 60–80 V, and the PWM
> line must fail *low* (= motor off) whenever the STM32 is in reset.

---

## 1. Overview

```
                 fuse 25 A        key switch / anti-spark
 BATTERY (+) ───[====]──────────────o/o─────┬──────────────────► SNR8503M terminal 5  VCC
                                            │
                                            ├─[DC-DC 36/48 V → 12 V, ≥1 A]─► dev board CON1/P1 (VIN 12 V)
                                            │
                                            └─[100k]─┬─[5k6]─ GND      ─► P11-1  PA5  BATT_SENSE
                                                     └─ 100 nF ─ GND
 BATTERY (−) ───────────────────────────────┬──────────────────► SNR8503M terminal 1  GND  (star point)
                                            └─ DC-DC input (−)

 MOTOR U/V/W (thick)  ───────────────────────────────────────► SNR8503M terminals 2/3/4
 MOTOR Hall 5-wire harness (5V, GND, H1, H2, H3) ─────────────► SNR8503M Hall port (pins 12–16)

 SNR8503M control port                       STM32 dev board
   pin 6  GND  ──────────────────────────────── P11-10 GND   (signal ground, short, twisted with signals)
   pin 8  VSP/PWM ◄── 100R ◄── 74AHCT1G125 ◄─── P11-6  PC6  THROTTLE_PWM  (3.3 V → 5 V buffer)
   pin 9  FG ──────── 47k ──┬─────────────────► P11-8  PC7  MOTOR_FG
                           100k
                            │
                           GND
   pin 7  5V  : leave unconnected
   pin 11 CW/CCW : open = CW, link to GND = CCW (set once, never while riding)

 E-bike harness                               STM32 dev board
   brake lever switch (closes to GND) ─ 1k ─┬─► P10-2  PD2  BRAKE_IN  (ACTIVE LOW, internal pull-up)
                                          100 nF
                                            │
                                           GND
   throttle red (+5 V)  ◄────────────────────── P11-9  +5V
   throttle black (GND) ─────────────────────── P11-10 GND
   throttle green (sig) ── 10k ──┬────────────► P11-5  PC3  EXT_THROTTLE
                                15k ∥ 100 nF
                                 │
                                GND
```

---

## 2. Dev-board headers (from the schematic)

| P11 pin | MCU pin | Use in this project | | P10 pin | MCU pin | Use in this project |
|---|---|---|---|---|---|---|
| 1 | PA5 | BATT_SENSE (ADC1_IN5) | | 1 | PB2 | **BOOT1 – leave open** |
| 2 | PG12 | HALL_A tap (optional) | | 2 | PD2 | BRAKE_IN (EXTI2) |
| 3 | PA4 | CURR_SENSE (ADC1_IN4, optional) | | 3 | PF11 | free |
| 4 | PG13 | HALL_B tap (optional) | | 4 | PD6 | free |
| 5 | PC3 | EXT_THROTTLE (ADC1_IN13) | | 5 | PB10 | free |
| 6 | PC6 | THROTTLE_PWM (TIM3_CH1) | | 6 | PG11 | free |
| 7 | PG14 | HALL_C tap (optional) | | 7 | PB11 | free |
| 8 | PC7 | MOTOR_FG (EXTI7) | | 8 | PG9 | free |
| 9 | +5V | throttle / brake-sensor / buffer supply | | 9 | +5V | |
| 10 | GND | common ground | | 10 | GND | |

---

## 3. STM32 pin → function table

| Function | STM32 pin (type) | Header | CubeMX label | Connects to | Signal level | Conditioning (required) |
|---|---|---|---|---|---|---|
| Throttle PWM out | PC6, TIM3_CH1 (FT) | P11-6 | `THROTTLE_PWM` | SNR8503M pin 8 VSP/PWM | 3.3 V out → **5 V** at module | 74AHCT1G125 at 5 V, **10 kΩ pull-down on its input**, 100 Ω series out (§4.1) |
| FG speed / fault in | PC7, EXTI7 (FT) | P11-8 | `MOTOR_FG` | SNR8503M pin 9 FG | 5 V → 3.4 V | 47 kΩ series + 100 kΩ to GND (§4.2) |
| Brake in, **active LOW** | PD2, EXTI2 (FT), internal pull-up | P10-2 | `BRAKE_IN` | brake lever switch / sensor | 3.3 V idle, 0 V braking | 1 kΩ series + 100 nF to GND (§4.3) |
| External throttle | PC3, ADC1_IN13 | P11-5 | `EXT_THROTTLE` | e-bike Hall throttle signal | 0.8–4.2 V → 0.48–2.52 V | 10 kΩ / 15 kΩ divider, 100 nF, clamp (§4.4) |
| Battery voltage | PA5, ADC1_IN5 (**TTa, max 3.6 V**) | P11-1 | `BATT_SENSE` | battery + after fuse/key | ≤ 62 V → ≤ 3.3 V | 100 kΩ / 5.6 kΩ (1 %), 100 nF, clamp (§4.5) |
| Current (optional) | PA4, ADC1_IN4 (**TTa**) | P11-3 | `CURR_SENSE` | e.g. ACS758-050B output | 0.5–4.5 V → 0.33–3.0 V | 10 kΩ / 20 kΩ divider (§4.6) |
| Hall H1 tap (optional) | PG12, EXTI12 (FT) | P11-2 | `HALL_A` | SNR8503M pin 15 H1 | 5 V → 3.4 V | 47 kΩ / 100 kΩ (§4.2) |
| Hall H2 tap (optional) | PG13, EXTI13 (FT) | P11-4 | `HALL_B` | SNR8503M pin 14 H2 | 5 V → 3.4 V | 47 kΩ / 100 kΩ |
| Hall H3 tap (optional) | PG14, EXTI14 (FT) | P11-7 | `HALL_C` | SNR8503M pin 13 H3 | 5 V → 3.4 V | 47 kΩ / 100 kΩ |
| +5 V supply | — | P11-9 / P10-9 | — | throttle red, brake sensor, buffer VCC | 5 V | — |
| Ground | — | P11-10 / P10-10 | — | SNR8503M pin 6 (or 10) | 0 V | **common ground required** |

On-board signals used by the firmware (no wiring needed):

| Function | Pin | Notes |
|---|---|---|
| Onboard potentiometer VR1 (default throttle) | PC1, ADC1_IN11 | VR1 → LM358 buffer → `RES_ADC` |
| RS232 debug log + console | PA9 TX / PA10 RX (USART1) | MAX232 → DB9 `CON3`, 115200 8N1 |
| ESP8266 link | PA2 TX / PA3 RX (USART2) | 330 Ω to ESP-12E RXD0/TXD0, 115200 8N1 |
| ESP "ready" input | PF9 `ESP_BUSY` | driven by ESP GPIO5 (also lights LED4) |
| ESP power switch | PF10 `ESP_POWER` | high = ESP powered |
| Settings EEPROM | PB6/PB7 (I2C1) | AT24C512 at 0xA0; settings at 0x0100/0x0180 |
| LCD / touch | FSMC + PG7/PG8/PC8/PC9/PC12 | ILI9341 240×320, XPT2046 |
| Debug LED | PE4 | 1 Hz blink normal, 4 Hz on fault/brake |

---

## 4. Interface circuits

### 4.1 Throttle PWM: 3.3 V → 5 V, fail-safe low

```
              +5V (P11-9)
                 │
             ┌───┴───┐ 74AHCT1G125 (or 1 gate of 74AHCT125 / 74HCT125)
 PC6 ──100R──┤A     Y├──100R──────────────► SNR8503M pin 8 VSP/PWM
 (P11-6)  │  │       │
         10k │  OE#  │ GND
          │  └───┬───┘  │
         GND    GND    GND      + 100 nF from VCC to GND at the chip
```

* **Why a buffer:** pin 8 is a 5 V input ("IO-REG 5 V"). A 3.3 V high level may
  not be recognised, and if the module averages the PWM it would only reach
  ~3.3/5 of full speed. An **HCT/AHCT** buffer accepts 3.3 V logic
  (V<sub>IH</sub> = 2.0 V) and drives a clean 0/5 V signal.
* **Why the 10 kΩ pull-down:** during reset, flashing, a crash or with the
  STM32 unpowered, PC6 is high-impedance. The pull-down keeps the buffer input
  low → module input low → **motor stopped**.
* ❌ **Do NOT use** an open-drain output with a pull-up to 5 V, or a ready-made
  "3.3 V ↔ 5 V logic level converter" module — e.g. the common 4-channel
  boards sold "for UART / I2C / SPI" (four BSS138 MOSFETs with 10 kΩ pull-ups
  on both sides) or TXS0108E boards. Their 5 V side is pulled **high** by a
  resistor: whenever PC6 is not actively driving low (reset, watchdog reset,
  ST-Link flashing/halt, the first milliseconds after power-on) the module
  sees a constant 5 V = 100 % duty = **full throttle**. Adding the 10 kΩ
  pull-down does not fix it (it fights the converter's own pull-up and leaves
  the output undefined). Such a board is fine for the FG/Hall *inputs*
  (5 V → 3.3 V), never for this output.
* **Acceptable substitutes** (push-pull output, TTL-level input, 5 V supply):
  74HCT125 / 74AHCT125 in DIP-14 or SO-14 — use gate 1: pin 14 VCC = +5 V,
  pin 7 GND, pin 1 (1OE#) → GND, pin 2 (1A) ← PC6 (with the 10 kΩ to GND),
  pin 3 (1Y) → 100 Ω → module pin 8; tie the unused pins 4, 5, 9, 10, 12, 13
  to GND. 74HCT244, 74HCT541 or one gate of a 74HCT08 (both inputs joined)
  work too. **Not** plain 74HC… (at 5 V it needs ≥ 3.5 V for a guaranteed
  high, 3.3 V is not enough) and not 74LS… (weak 2.7 V high).
* **Without a logic IC** — two small NPN transistors (2N3904 / BC547 /
  S8050), emitters to GND; non-inverting and fail-safe low:
  * PC6 → 10 kΩ to GND (the pull-down above) → 4.7 kΩ → Q1 base
  * Q1 collector → 10 kΩ to +5 V, and → 10 kΩ → Q2 base
  * Q2 collector → 4.7 kΩ to +5 V, and → 100 Ω → SNR8503M pin 8

  PC6 low or floating → Q1 off → Q2 on → pin 8 ≈ 0.1 V (motor off). PC6
  high → Q1 on → Q2 off → pin 8 = 5 V through 4.7 kΩ. Switching delay is
  about 1 µs (≈ 0.5 % duty at 5 kHz); no firmware change is needed.
* For a no-motor bench test PC6 may drive pin 8 directly (3.3 V); never ride
  like that.

### 4.2 FG and Hall taps: 5 V → 3.3 V

```
 SNR8503M FG (pin 9) ──47k──┬──► PC7 (P11-8)          same circuit for each
                           100k                       Hall tap: H1→PG12,
                            │                         H2→PG13, H3→PG14
                           GND
```

* 5 V × 100k / 147k = **3.40 V** at the pin: a valid high, and never above
  VDD + 4 V even when the STM32 is unpowered.
* The internal pull-up/-down of these pins must stay **off** (CubeMX "No
  pull"): ST requires internal pulls to be disabled when a FT pin sees more
  than VDD.
* The 147 kΩ total load is negligible for the module's Hall pull-ups.
  Alternative: a 74LVC125A/74LVC1G125 buffer powered from 3.3 V (5 V-tolerant
  inputs, high impedance, I<sub>off</sub>-protected).
* The Hall taps are optional (`CFG_HALL_TAP_ENABLE 0` by default). Without the
  dividers fitted, leave the option at 0 — the firmware then masks those
  interrupts and enables pull-downs so floating pins cannot cause interrupt
  storms.

### 4.3 Brake input — ACTIVE LOW

```
 brake lever switch ──1k──┬──► PD2 (P10-2)     PD2 internal pull-up (≈40 kΩ to 3.3 V)
 (closes to GND)         100nF
                          │
 lever other wire ───────GND (P10-10)
```

* The e-bike brake signal is **active low**: lever pulled → PD2 = 0 V →
  throttle cut in the EXTI interrupt (within microseconds), output stays 0
  until the lever is released for 50 ms **and** the throttle has returned to 0.
* 3-wire Hall brake sensors (red/black/signal): red → +5 V (P10-9), black →
  GND, signal → 1 kΩ → PD2. These have open-collector outputs, which work with
  the internal pull-up. If a sensor has a **push-pull 5 V** output, use a
  10 kΩ / 20 kΩ divider instead and set PD2 to "No pull" in CubeMX.
* Two levers: wire both switches in parallel (either one brakes).
* ⚠️ A normally-open lever switch cannot detect a broken wire (broken = "not
  braking"). Check that the LCD shows *Brake ON* when you pull each lever
  before every ride.

### 4.4 External e-bike throttle

```
 +5V (P11-9) ───────────────────► throttle red
 GND (P11-10) ──────────────────► throttle black
 throttle green ──10k──┬────────► PC3 (P11-5)
                      15k  100nF   BAT54S: anode→GND, cathode→3V3 (optional clamp)
                       │    │
                      GND  GND
```

* Divider ratio 0.6: 4.2 V full throttle → 2.52 V; a signal shorted to 5 V →
  3.0 V (still safe for the ADC).
* Typical Hall throttle: ~0.8 V released, ~4.2 V full. The firmware maps
  `CFG_EXT_THR_MIN_MV`…`CFG_EXT_THR_MAX_MV` (1.1…3.9 V at the wire) to
  0…100 % and treats < 0.4 V or > 4.7 V as a **wiring fault** (throttle cut).
  A broken green wire reads ~0 V → fault, never full throttle.

### 4.5 Battery voltage

```
 battery + (after fuse and key switch) ──100k (≥0.25 W, 200 V rated)──┬──► PA5 (P11-1)
                                                                    5.6k  100nF  BAT54S clamp
                                                                      │    │
                                                                     GND  GND
```

* Ratio 0.0530 → 3.3 V at 62 V. Good for 36 V (42 V full) and 48 V (54.6 V
  full) packs. For a 72 V pack use 150 kΩ / 4.7 kΩ and update
  `CFG_BATT_DIV_R_*` in `App/config.h`.
* **PA5 is not 5 V tolerant** (TTa pin): keep the clamp diode and 1 % resistors.
* The firmware treats < 5 V as "divider not connected" and then skips the
  under/over-voltage checks.

### 4.6 Motor/battery current (optional)

The SNR8503M does not report current on its control port, and the on-board
ACS712 only measures the dev board's own 12 V supply. For current read-out,
put a bidirectional Hall current sensor (e.g. ACS758LCB-050B, 40 mV/A, powered
from 5 V) in the battery + line and feed its output through a 10 kΩ / 20 kΩ
divider into PA4 (P11-3). Then set `CFG_CURRENT_SENSE_ENABLE 1` and
`CFG_CURR_ZERO_MV` / `CFG_CURR_UV_PER_A` (defaults match this sensor + divider:
1667 mV at 0 A, 26.667 mV/A).

---

## 5. Voltage levels at a glance

| Signal | Source level | Max at STM32 pin | STM32 pin class |
|---|---|---|---|
| VSP/PWM (to module) | STM32 3.3 V | — (output) | FT |
| FG, H1–H3 (from module) | 5 V | 3.4 V via divider | FT, no internal pull |
| Brake | switch to GND | 3.3 V (internal pull-up) | FT |
| External throttle | 0.8–4.2 V | 2.52 V (3.0 V at 5 V fault) | ADC (analog mode: max VDDA) |
| Battery | ≤ 62 V | 3.3 V | **TTa (PA5), max 3.6 V** |
| Current sensor | 0.5–4.5 V | 3.0 V | **TTa (PA4), max 3.6 V** |

* FT = five-volt tolerant in digital mode only. **No STM32 pin is 5 V
  tolerant in analog (ADC) mode** — every analog input needs a divider.
* All dividers use 1 % resistors; place the 100 nF capacitors at the header.

## 6. Pull-ups / pull-downs summary

| Node | Pull | Where | Purpose |
|---|---|---|---|
| PWM buffer input (PC6 side) | 10 kΩ **down** | external | motor off while STM32 is reset/unpowered |
| PC6 | pull-down | internal (CubeMX) | extra margin when the timer channel is off |
| FG, H1–H3 at STM32 | 100 kΩ down (divider) | external | defined level when unplugged; internal pulls **off** |
| PD2 brake | ≈40 kΩ **up** | internal (CubeMX) | idle = not braking (active low) |
| PC3 ext throttle | 15 kΩ down (divider) | external | broken wire → 0 V → fault, not full throttle |
| PA5 / PA4 | divider bottom resistor | external | 0 V when unplugged |

## 7. Power, wire gauge, fusing and grounding

* **Never feed the battery into the dev board.** Its input (CON1/P1) goes
  through a 24 V PPTC, a 30 V TVS and an XL4005 buck (32 V max). Use a
  36/48 V → 12 V DC-DC converter (≥ 1 A) for the dev board.
* **Fuse** the battery + lead within 10 cm of the pack: 25–30 A, DC-rated for
  ≥ 80 V. Add a key switch / contactor and an anti-spark connector (XT90-S) or
  a precharge resistor (≈ 100 Ω, 5 W for 1–2 s): the module's input capacitors
  cause a large inrush spark at 36–60 V.
* **Wire gauge:** battery and phase wires ≥ **2.5 mm² (13 AWG)** for 20 A
  continuous (module rating), 4 mm² (12 AWG) for long runs or 30 A peaks;
  crimped ferrules/fork lugs in the screw terminal. Signal wires 0.14–0.25 mm²
  (24–26 AWG); twist PWM and FG each with a ground wire; keep them away from
  the phase wires.
* **Common ground (mandatory):** connect SNR8503M control-port GND (pin 6 or
  10) to the dev board GND (P11-10) with a short dedicated wire. Without it
  the PWM/FG levels are meaningless and can damage inputs.
* **Star ground:** battery − goes to the module power terminal 1 (GND); the
  DC-DC input − also goes to that point. Motor current must never flow
  through the signal ground wire or the dev board.
* The SNR8503M needs a heatsink above 5 A (manual §6.3); an e-bike hub motor
  will exceed that.
* Do **not** connect the module's control-port **5 V (pin 7)** to the dev
  board 5 V (two regulators fighting); leave it open.
* **Power terminal order:** the manual's table says 1 GND, 2 U, 3 V, 4 W, 5 VCC,
  but the board silkscreen/photo show GND, **W**, V, **U**, VCC — follow the
  silkscreen and see docs/ASSUMPTIONS.md. Phase order is found by trial anyway
  (manual §6.2).

## 8. Things not to do

* Don't connect or disconnect any signal with the battery connected.
* Don't use pull-up based level shifters on the PWM line (§4.1).
* Don't switch CW/CCW (pin 11) while the motor turns.
* Don't power the motor from the dev board's 5 V or the module's 5 V pins.
* Don't flash/debug the STM32 with the wheel on the ground: a halted CPU keeps
  the last PWM duty until the watchdog resets it (≈ 1 s).
