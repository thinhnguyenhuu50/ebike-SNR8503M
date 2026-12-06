# Assumptions and items to verify

Everything below could **not** be confirmed from the SNR8503M user manual V1.0,
the dev-board schematic or the `.ioc`. Each item is marked **TODO** for you to
verify; the matching setting is named so you can correct it. Values in
`App/config.h` that depend on these carry a `TODO(verify)` comment.

## SNR8503M module

1. **TODO – VSP/PWM input threshold.** The manual lists pin 8 as a 5 V input
   but gives no V<sub>IH</sub>. Assumed a 3.3 V level may not be recognised →
   the design uses a 74AHCT1G125 5 V buffer (docs/PINOUT.md §4.1). Verify on
   the scope that the module reacts to the buffered signal.
2. **TODO – PWM frequency.** Manual: 1–20 kHz. 5 kHz chosen
   (`CFG_PWM_FREQ_HZ`). If the module's response is jumpy, try 1–2 kHz or 10 kHz.
3. **TODO – duty mapping.** Manual: "duty cycle 10–100 %". Assumed < 10 % =
   stop, 10 % = minimum speed, 100 % = full speed, linear in between
   (`CFG_PWM_DUTY_MIN_PERMILLE` = 100, `MAX` = 1000). Verify at which duty the
   motor actually starts and adjust the minimum.
4. **TODO – 100 % duty.** At 100 % the PWM is a constant 5 V (no edges). Assumed
   the module then reads full speed (PWM or analog VSP interpretation both give
   full speed at 5 V). If it misbehaves, set `CFG_PWM_DUTY_MAX_PERMILLE` to 980.
5. **TODO – FG electrical behaviour.** Assumed FG is a push-pull 5 V output
   ("O, 5 V, default Low") with one period per electrical revolution
   (RPM = f × 60 / pole pairs). If FG turns out to be open-drain, add a 4.7 kΩ
   pull-up to the module's 5 V before the 47 k/100 k divider.
6. **TODO – FG fault pattern timing.** The manual gives "N low pulses of 200 ms,
   followed by a high level of 2 s" but not the high gap between pulses
   (assumed ~200 ms, like the LED). The decoder accepts 120–300 ms pulses, gaps
   ≤ 800 ms inside a group, ≥ 1.5 s between groups, and needs 2 identical
   groups (`CFG_FG_FAULT_*`). Codes 7, 8, 9, 11 are "reserve" in the manual.
7. **TODO – power terminal order.** Manual table: 1 GND, 2 U, 3 V, 4 W, 5 VCC;
   the board silkscreen and photo show GND, W, V, U, VCC. Follow the
   silkscreen; the phase order is found by the manual's trial table anyway.
8. **TODO – control-port pin 7 "5V power supply (Power supply not recommended)".**
   Interpreted as "do not draw power from / feed power into it" → left
   unconnected; sensors are powered from the dev board's 5 V.
9. **TODO – Hall angle.** Module default 120°; assumed the Kingbike motor uses
   120° Hall spacing (typical for e-bike hub motors). For 60° the manufacturer
   must reconfigure the module (manual §6.2).
10. **The module's UART (pins 22–25)** is "support, you need to debug and turn
    on the function" with no documented protocol → not used. Consequently the
    module provides **no current, voltage or temperature telemetry**; only FG.
11. **Brake input of the module** ("Downtime brake: no brake by default") is not
    used; the STM32 cuts the throttle instead.
12. **CW/CCW (pin 11):** floating = CW, GND = CCW (manual). Assumed fixed by a
    jumper, not switched by firmware.

## Motor, wheel, battery (Kingbike e-bike)

13. **Motor pole pairs** `CFG_MOTOR_POLE_PAIRS` = 26 (calibrated on the
    actual motor).
14. **TODO – gear ratio** `CFG_MOTOR_GEAR_RATIO_X100` = 100 (direct drive).
    Geared hubs ≈ 440–500. Measure both 13 and 14 together with the `fg`
    console command (docs/BRINGUP.md stage 5.4).
15. **Wheel circumference** `CFG_WHEEL_CIRCUMFERENCE_MM` = 1200 mm, from the
    tyre size 14 × 2.50 (ETRTO 64-254): π × (254 + 2 × 64) mm. Nominal value;
    a roll-out under load may read slightly lower.
16. **Speed vs duty** `CFG_SPEED_CAL_TABLE` — measured on the stand (bench
    supply): 44.5 % → 5.5, 62 % → 11.4, 79 % → 17.6, 100 % → 25.6 km/h.
    Determines how the km/h limit becomes a duty cap. Re-measure with the
    real battery (speed scales with battery voltage).
17. **TODO – battery** assumed 36 V nominal (10S Li-ion): UV 31.0 V
    (recover 33.0 V), OV 44.0 V. For 48 V (13S) use e.g. UV 40.0 V / recover
    42.0 V / OV 56.0 V (divider range 62 V is fine).
18. **TODO – external throttle** assumed a standard 3-wire Hall throttle,
    5 V supply, ≈ 0.8 V released / 4.2 V full (`CFG_EXT_THR_MIN_MV` = 1100,
    `MAX` = 3900 at the wire).
19. **Brake levers** assumed normally-open switches (or open-collector Hall
    sensors) pulling the signal to GND when braking — **active low**, as stated
    in the requirements.
20. **TODO – max motor current.** Module: 20 A continuous (with heatsink),
    50 A max, its own over-current protection. Over-current cut-off in the
    STM32 (25 A) only works with the optional current sensor.

## Dev board

21. **Header pins** P10/P11 taken from the schematic (sheet "Debug"); PA4/PA5,
    PC3, PC6, PC7, PD2, PG12–PG14 are not used elsewhere on the board.
22. **TODO – dev-board supply.** VIN path: 24 V PPTC, SMAJ30CA TVS, XL4005
    (32 V max) → assumed ≤ 24 V input; use a 12 V DC-DC from the battery.
23. **TODO – clock source.** The generated `SystemClock_Config` uses the HSI
    (16 MHz RC) although PH0/PH1 are set as HSE. Recommended: switch the PLL to
    the 8 MHz crystal (docs/CUBEMX_CHECKLIST.md step 17) after confirming it is
    fitted.
24. **IWDG timing** uses the LSI (17–47 kHz on STM32F4) → the configured ~1 s
    timeout is really 0.68–1.9 s.
25. **On-board potentiometer** VR1 (via LM358 buffer) assumed to reach close to
    0 V and 3.3 V; usable window 150–3950 counts (`CFG_POT_RAW_*`).
26. **On-board ACS712** measures only the dev board's own supply current
    (1 A PPTC in series) and is therefore not used for motor current.
27. **EEPROM map:** settings at 0x0100 and 0x0180 (two 128-byte pages). The
    touch driver uses 0x0000–0x000E (calibration) and `at24c_Check()` writes
    0x55 to 0xFFFF; nothing else is assumed to use the AT24C512.
28. **ESP-12E wiring** from the schematic: UART0 to USART2 through 330 Ω,
    GPIO5 = `ESP12_BUSY` (LED4 + PF9, used as "ready"), CH340 on UART0 via
    DIP SW2, power switched by PF10.

## Software / tooling

29. **ESP8266 + FreeRTOS:** not available with the Arduino ESP8266 core (NON-OS
    SDK); the ESP firmware uses cooperative tasks with the requested split and
    bounded queues (esp8266/README.md). Libraries:
    `esp32async/ESPAsyncWebServer` 3.12.1, `esp32async/ESPAsyncTCP` 2.0.0,
    LittleFS from the core (platform espressif8266 4.2.1, Arduino core 3.1.2).
30. **CubeMX regeneration:** the generated files in `Core/` were edited by hand
    to match docs/CUBEMX_CHECKLIST.md so the project builds now. CubeMX output
    may differ cosmetically (line order); verify with `git diff` after
    regenerating. The `.ioc` itself was not modified.
31. **LVGL** submodule is at v9.6 (release/v9.6, `lv_conf.h` from its
    template). `LV_USE_OS = LV_OS_CMSIS_RTOS2` makes LVGL render in its own
    "swdraw" thread (8 KB stack from the FreeRTOS heap) at
    `LV_DRAW_THREAD_PRIO = LV_THREAD_PRIO_MID` (= osPriorityNormal, like
    GUI_Task) — keep it below the Control/EspLink tasks. LVGL memory comes from
    `malloc` (`LV_STDLIB_CLIB`), which the linker wraps to the thread-safe
    FreeRTOS heap in external SRAM (`__wrap_malloc` in `Core/Src/freertos.c`).
    Other LVGL versions may need small API adjustments.
32. **Touch calibration** is read from the EEPROM by the existing driver
    (`touch_Init`); if the panel was never calibrated, the driver's default
    factors are used and touches may be offset (`touch_Calibrate()` exists but is
    not wired to the UI).
