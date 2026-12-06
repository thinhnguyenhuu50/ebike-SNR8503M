# STM32 ⇄ ESP8266 serial protocol (version 1)

Used on two links with the identical format:

* **ESP link** — STM32 USART2 (PA2 TX, PA3 RX) ⇄ ESP-12E UART0, bidirectional.
* **RS232 debug port** — STM32 USART1 → MAX232 → DB9. The STM32 emits the same
  `$LOG`/`$TEL` frames there ("structured lines suitable for forwarding"), and
  accepts `$CMD` frames plus plain-text console commands.

Implementations: STM32 [`App/Link/protocol.c`](../App/Link/protocol.c),
ESP [`esp8266/src/link_protocol.cpp`](../esp8266/src/link_protocol.cpp).
Interoperability is tested in `tests/host` (`make -C tests/host`).

## 1. Physical layer

| Parameter | Value |
|---|---|
| Baud rate | 115200, 8 data bits, no parity, 1 stop bit, no flow control |
| Levels | 3.3 V TTL on the ESP link (330 Ω series on the board); RS-232 on the DB9 |
| Ready handshake | ESP GPIO5 → `ESP12_BUSY` → STM32 PF9. **High = ESP firmware ready.** The STM32 transmits only while it is high (≥ 300 ms) and puts its TX pin in high-impedance while it is low |

## 2. Frame format

```
$<TYPE>,<SEQ>[,<FIELD>]...*<CRC>\r\n
```

* One frame per line, ASCII 0x20–0x7E only, max **256 characters** including
  CR LF. Receivers accept `\n` or `\r\n` and resynchronise on every `$`.
* `TYPE`: 3 upper-case letters (`TEL`, `INF`, `LOG`, `ACK`, `CMD`).
* `SEQ`: decimal 0…2³¹−1, incremented by the sender for every frame on that link.
* `CRC`: CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF, no reflection, no final
  XOR) over every character **between `$` and the last `*`**, written as exactly
  4 upper-case hex digits. Check value: `"123456789"` → `29B1`.
* Frames with a bad CRC or format are dropped silently (counted). There is no
  NAK: the sender of a command retries on ACK timeout.

Reference CRC (Python):

```python
def crc16(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc
frame = "$%s*%04X\r\n" % (body, crc16(body.encode()))
```

## 3. STM32 → ESP frames

### 3.1 `$TEL` — telemetry (every 100 ms on the ESP link, every 1 s on RS232)

Fields are `key=value` pairs; all values are **integers**. Optional keys are
omitted when the quantity is not available.

| Key | Meaning | Unit / encoding |
|---|---|---|
| `up` | uptime | s |
| `st` | controller state | 0 INIT, 1 ARMING (waiting for throttle = 0), 2 READY, 3 DRIVE, 4 BRAKE, 5 FAULT |
| `src` | active throttle source | 0 potentiometer, 1 external throttle, 2 remote |
| `arm` | output armed | 0/1 |
| `dem` | throttle demand after deadband | ‰ (0…1000) |
| `out` | output after speed limit + ramp | ‰ |
| `duty` | PWM duty applied to SNR8503M VSP/PWM | ‰ (0 or 100…1000) |
| `cap` | open-loop cap derived from the speed limit | ‰ |
| `gov` | closed-loop over-speed governor cap | ‰ |
| `maxs` | max-speed setting | km/h |
| `lim` | speed limiter currently reducing the output | 0/1 |
| `spd` | road speed | 0.1 km/h |
| `spdok` | speed measurement valid | 0/1 |
| `rpm` | motor (rotor) RPM from FG | rpm |
| `brk` | brake active | 0/1 |
| `flt` | fault/warning bitmask (§5) | bits |
| `mfc` | SNR8503M fault code from FG (§5) | 0 = none |
| `hall` | Hall state H3H2H1 (optional) | 1…6 valid, 0/7 invalid |
| `hrpm` | RPM from Hall taps (optional) | rpm |
| `vb` | battery voltage (optional) | mV |
| `ib` | motor/battery current (optional) | mA, signed |
| `pot` | potentiometer position | ‰ |
| `ext` | external throttle position | ‰ |
| `extmv` | external throttle wire voltage | mV |

```
$TEL,1205,up=125,st=3,src=1,arm=1,dem=456,out=400,duty=460,cap=714,gov=1000,maxs=25,lim=0,spd=183,spdok=1,rpm=192,brk=0,flt=0,mfc=0,vb=38400,pot=0,ext=456,extmv=2380*C433
```

### 3.2 `$INF` — device information (at boot, when the ESP becomes ready, every 5 s, on `INFO`)

Values are integers or simple tokens (`[A-Za-z0-9._-]`).

| Key | Meaning |
|---|---|
| `fw` | STM32 firmware version (token) |
| `proto` | protocol version (1) |
| `smin`, `smax`, `sstep` | allowed max-speed range and step, km/h |
| `pwmhz`, `dmin`, `dmax` | PWM frequency, min/max duty ‰ |
| `pp`, `gear`, `circ`, `vfull` | pole pairs, gear ratio ×100, wheel circumference mm, speed at 100 % duty km/h (from `CFG_SPEED_CAL_TABLE`) |
| `hall`, `batt`, `curr`, `remote` | optional features enabled (0/1) |
| `rst` | reset cause: 1 power-on, 2 brown-out, 3 pin, 4 software, 5 IWDG, 6 WWDG, 7 low-power |

```
$INF,1206,fw=1.0.0,proto=1,smin=10,smax=35,sstep=1,pwmhz=5000,dmin=100,dmax=1000,pp=23,gear=100,circ=1590,vfull=35,hall=0,batt=1,curr=0,remote=0,rst=1*9070
```

### 3.3 `$LOG` — debug log line

```
$LOG,<SEQ>,<uptime-ms>,<level>,<tag>,<message>*CRC
```

`level` is `D`, `I`, `W` or `E`; `tag` is ≤ 5 characters (no `,`/`*`);
`message` is the rest of the line up to the last `*` and **may contain commas
and asterisks**. Messages are ≤ 100 printable ASCII characters.

```
$LOG,1207,125034,W,SAFE,battery undervoltage 30950 mV < 31000 mV*B016
$LOG,1208,125100,I,CTRL,disarmed: brake - release throttle to re-arm*822A
```

### 3.4 `$ACK` — command result

```
$ACK,<SEQ>,<CMD-SEQ>,<code>,<text>*CRC
```

| Code | Meaning |
|---|---|
| 0 | OK |
| 1 | format error (missing/invalid argument) |
| 2 | unknown command |
| 3 | value out of range |
| 4 | denied (not allowed in the current configuration/state) |
| 5 | busy |

## 4. ESP → STM32 frames: `$CMD`

```
$CMD,<SEQ>,<NAME>[,<ARG>]*CRC
```

| Command | Argument | Effect | Typical ACK |
|---|---|---|---|
| `MAXSPD` | km/h, integer | set the max speed (range from `$INF` smin…smax, default 10…35); saved to EEPROM after 1.5 s | `0 maxs=25`, `3 range 10..35` |
| `SRC` | 0 = potentiometer, 1 = external, 2 = remote | select the throttle source; the new source only drives after its throttle returned to zero | `0 src=1`, `4 remote throttle disabled` |
| `THR` | 0…1000 ‰ | remote throttle value. **Only if `CFG_ALLOW_REMOTE_THROTTLE` = 1** and source = 2; must be repeated at least every 500 ms (dead-man), otherwise the output drops to 0 and `FLT_REMOTE_LINK` is raised | `0 thr=250`, `4 remote throttle disabled` |
| `PING` | number of Wi-Fi clients (optional) | keep-alive (ESP sends it every 1 s); clients count shown on the LCD | `0 pong` |
| `INFO` | — | request an immediate `$INF` | `0 fw=1.0.0` |
| `CON` | console line (1…60 printable ASCII characters, no `,` `*` `$`) | runs the line in the STM32 console exactly like typed on RS232 (`status`, `fg`, `max 20`, …); the output is sent as normal `$LOG` lines, preceded by an echo `web> <line>`. A retry with the same `SEQ` within 2 s is not executed twice. Only if `CFG_ALLOW_WEB_CONSOLE` = 1 | `0 ok`, `5 console busy, retry`, `4 web console disabled` |

Exchange examples:

```
ESP  → $CMD,17,MAXSPD,25*A1BA
STM32→ $ACK,903,17,0,maxs=25*0EA1
ESP  → $CMD,18,MAXSPD,40*D08A
STM32→ $ACK,904,18,3,range 10..35*27CD
ESP  → $CMD,19,SRC,1*F1A2
STM32→ $ACK,905,19,0,src=1*9F58
ESP  → $CMD,20,THR,250*78E1
STM32→ $ACK,906,20,4,remote throttle disabled*6B98
ESP  → $CMD,21,PING,2*79C7
STM32→ $ACK,907,21,0,pong*E834
ESP  → $CMD,22,INFO*20D3
ESP  → $CMD,23,CON,status*68E7
STM32→ $ACK,908,23,0,ok*57EA
STM32→ $LOG,909,48213,I,CON,web> status*A073   (then the status lines)
```

Command rules:

* The ESP has at most **one command outstanding**; it waits 300 ms for the ACK
  with the same `CMD-SEQ`, resends the same frame (same SEQ) up to 3 times, then
  reports "no answer". Commands are idempotent, so a duplicate is harmless.
* The web UI sends `MAXSPD`, `PING` and `CON` (the console box under the log).
  Through `CON` the web page can do everything the RS232 console can (e.g.
  `src pot|ext`, `reboot`), with the same rules. `THR` is for bench automation
  only and disabled by default; it is not reachable through `CON` either.
* On the RS232 port, ACK results are printed as `$LOG …,CON,ACK seq=… code=…`.

## 5. Fault bits (`flt`) and module fault codes (`mfc`)

| Bit | Name | Cuts throttle | Meaning |
|---|---|---|---|
| 0 | UV | yes | battery undervoltage |
| 1 | OV | yes | battery overvoltage |
| 2 | OC | yes | overcurrent (optional sensor) |
| 3 | THR | yes | external throttle voltage outside 0.4…4.7 V |
| 4 | MOD | yes | SNR8503M reports a fault on FG (see `mfc`) |
| 5 | HALL | no (configurable) | Hall taps show 000/111 |
| 6 | ADC | yes | ADC acquisition stopped or misconfigured |
| 7 | LINK | yes (remote source only) | remote throttle not refreshed |
| 8 | NOISE | no | FG/Hall interrupt storm (line masked 100 ms) |
| 9 | WDT | no | last reset was caused by the watchdog |
| 10 | EEP | no | EEPROM read/write error |

`mfc` (SNR8503M manual §6.1, number of 200 ms low pulses on FG): 1 short
circuit, 2 undervoltage, 3 overvoltage, 4 locked rotor, 5 system bias, 6 MOS
over-temperature, 10 overcurrent, 12 MOS self-test failure (7, 8, 9, 11 are
"reserve" in the manual).

## 6. Timing summary

| Item | Value |
|---|---|
| `$TEL` to ESP / RS232 | 100 ms / 1000 ms |
| `$INF` | 5 s (and on demand) |
| ESP `PING` | 1 s |
| Link considered down (STM32 side) | no valid frame for 3 s |
| Link considered down (ESP side) | no `$TEL` for 2 s |
| ACK timeout / retries | 300 ms / 3 |
| STM32 power-cycles a silent ESP | after 60 s |

## 7. Versioning

`proto` in `$INF` is bumped on incompatible changes. Receivers must ignore
unknown frame types and unknown `key=value` fields, so fields can be added
without a version change.
