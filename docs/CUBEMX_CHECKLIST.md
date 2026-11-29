# STM32CubeMX checklist for `ebike-SNR8503M.ioc`

The `.ioc` file has **not** been modified. Apply the steps below in
STM32CubeMX 6.17.0 (firmware package STM32Cube FW_F4 V1.28.3, as recorded in
the `.ioc`), then **GENERATE CODE**.

So that the project builds today, the code these steps generate has already
been applied by hand to the generated files in `Core/`, `cmake/stm32cubemx/`
and `Drivers/STM32F4xx_HAL_Driver/` (IWDG driver). After you regenerate,
`git diff Core/ cmake/` should be empty or only show cosmetic differences
(ordering of lines/defines). All application code lives in `App/` or inside
`USER CODE BEGIN/END` blocks, so regeneration keeps it.

Pin labels matter: the firmware uses the generated `xxx_Pin` /
`xxx_GPIO_Port` / `xxx_EXTI_IRQn` macros.

---

## A. Pinout & peripherals

1. **Back up** the `.ioc` (or commit it), open it in CubeMX.

2. **PC6 → TIM3_CH1** (throttle PWM)
   1. Pinout view: click **PC6** → `TIM3_CH1`. (Do not use PA6/PB4: they are
      `INPUT_X0` and `SPI1_MISO` on this board.)
   2. Right-click PC6 → *Enter User Label* → `THROTTLE_PWM`.
   3. *System Core → GPIO → TIM* tab → PC6: GPIO Pull-up/Pull-down =
      **Pull-down**, Maximum output speed = **Low**.

3. **TIM3** (*Timers → TIM3*)
   1. Mode: Clock Source = **Internal Clock**; Channel1 = **PWM Generation CH1**.
   2. Parameter Settings → Counter Settings: Prescaler = **0**,
      Counter Mode = Up, Counter Period = **16799** (84 MHz / 16800 = 5 kHz),
      Internal Clock Division = No Division, auto-reload preload = **Enable**.
   3. Trigger Output: Master/Slave mode = Disable, TRGO = Reset.
   4. PWM Generation Channel 1: Mode = **PWM mode 1**, Pulse = **0**,
      Output compare preload = **Enable**, Fast Mode = Disable,
      CH Polarity = **High**.
   5. NVIC: no TIM3 interrupt.
   (The firmware recomputes prescaler/period from `CFG_PWM_FREQ_HZ` at start-up.)

4. **TIM5** (*Timers → TIM5*) — free-running 1 µs time base
   1. Mode: Clock Source = **Internal Clock**, all channels Disable.
   2. Prescaler = **84-1**, Counter Mode = Up, Counter Period = **4294967295**,
      auto-reload preload = Disable.
   3. NVIC: no TIM5 interrupt.

5. **PC7 → GPIO_EXTI7** (motor FG)
   1. Click **PC7** → `GPIO_EXTI7`, user label **`MOTOR_FG`**.
   2. *System Core → GPIO → GPIO* tab → PC7: GPIO mode = **External Interrupt
      Mode with Rising/Falling edge trigger detection**, Pull = **No pull-up
      and no pull-down**.

6. **PD2 → GPIO_EXTI2** (brake, active low)
   1. Click **PD2** → `GPIO_EXTI2`, user label **`BRAKE_IN`**.
   2. GPIO mode = **External Interrupt Mode with Rising/Falling edge trigger
      detection**, Pull = **Pull-up**.

7. **PG12 / PG13 / PG14 → GPIO_EXTI12 / 13 / 14** (optional Hall taps —
   configure them even if not wired; the firmware disables them at run time
   when `CFG_HALL_TAP_ENABLE` is 0)
   1. Labels: PG12 = **`HALL_A`**, PG13 = **`HALL_B`**, PG14 = **`HALL_C`**.
   2. Each: **External Interrupt Mode with Rising/Falling edge trigger
      detection**, **No pull**.

8. **NVIC** (*System Core → NVIC*)
   1. Enable **EXTI line2 interrupt**, **EXTI line[9:5] interrupts**,
      **EXTI line[15:10] interrupts**.
   2. Preemption Priority = **5** for all three, Sub Priority 0, and tick
      **Uses FreeRTOS functions**.
   3. *Code generation* tab: for the three EXTI lines keep "Generate IRQ
      handler" and "Call HAL handler" checked.

9. **ADC1** (*Analog → ADC1*)
   1. Mode: keep **IN11**, additionally tick **IN4**, **IN5**, **IN13** and
      **Vrefint Channel**.
   2. User labels: PC1 = **`POT_ADC`**, PC3 = **`EXT_THROTTLE`**,
      PA4 = **`CURR_SENSE`**, PA5 = **`BATT_SENSE`**.
   3. Parameter Settings → ADC_Settings: Clock Prescaler = PCLK2 divided by 2
      (with APB2 /4 → ADCCLK 21 MHz; use **divided by 4** if APB2 is /2, see
      step 17 — ADCCLK must stay ≤ 36 MHz), Resolution 12 bits, Data Alignment Right, Scan Conversion Mode
      **Enabled**, Continuous Conversion Mode **Enabled**, Discontinuous
      Disabled, DMA Continuous Requests **Enabled**, End Of Conversion
      Selection = EOC flag at the end of single channel conversion.
   4. ADC_Regular_ConversionMode: Number Of Conversion = **5**,
      External Trigger = Regular Conversion launched by software:

      | Rank | Channel | Sampling time | Signal |
      |---|---|---|---|
      | 1 | Channel 11 | 480 Cycles | onboard potentiometer (PC1) |
      | 2 | Channel 13 | 480 Cycles | external throttle (PC3) |
      | 3 | Channel 5 | 480 Cycles | battery voltage (PA5) |
      | 4 | Channel 4 | 480 Cycles | current sensor (PA4) |
      | 5 | Channel Vrefint | 480 Cycles | internal reference |

      **The order is checked by the firmware at start-up**; a mismatch logs an
      error and blocks the throttle (FLT_ADC).
   5. DMA Settings: keep the existing ADC1 request (DMA2 Stream 0, Peripheral
      to Memory, **Circular**, Half Word / Half Word, Priority High).

10. **USART2** (*Connectivity → USART2*, ESP8266 link, PA2/PA3 already set)
    1. Parameter Settings unchanged: 115200 Bits/s, 8 bits, None, 1 stop.
    2. DMA Settings → **Add** `USART2_RX`: Stream **DMA1 Stream 5**,
       Direction Peripheral To Memory, Priority **Low**, Mode **Circular**,
       Increment Address Memory, Data Width Byte/Byte.
    3. DMA Settings → **Add** `USART2_TX`: Stream **DMA1 Stream 6**,
       Direction Memory To Peripheral, Priority **Low**, Mode **Normal**,
       Increment Address Memory, Data Width Byte/Byte.
       (Add RX first, then TX.)
    4. NVIC: USART2 global interrupt stays enabled (priority 5). The DMA1
       Stream5 / Stream6 interrupts are enabled automatically ("Force DMA
       channels interrupts" is on) — check they are at priority **5**.

11. **IWDG** (*System Core → IWDG*)
    1. Mode: **Activated**.
    2. IWDG counter clock prescaler = **32**, IWDG down-counter reload value
       = **1000** (≈ 1.0 s with the nominal 32 kHz LSI; 0.7–1.9 s over LSI
       tolerance).

## B. FreeRTOS (*Middleware → FREERTOS*, CMSIS_V2)

12. **Tasks and Queues** tab
    1. **Delete** task `ReadSensor` (entry `StartTask_Sensor`) — replaced by
       the application `Control` task created in `App/AppMain/app_main.c`.
    2. **Delete** queue `potQueue`.
    3. Keep `ledBlinkingTask`, `GUI_Task` (StartTask_LVGL, As external,
       static, 2048 words), `CommandParser` (StartTask_CommandParser, As
       external, 512 words) and queue `uartRxQueue` (3 × uint16_t).
13. **Timers and Semaphores** / **Mutexes**: keep `uart_tx_sem` (binary,
    used by the RS232 logger) and `lvgl_mutex` (unused, may stay).
14. **Config parameters** tab
    1. `CHECK_FOR_STACK_OVERFLOW` = **Option2**.
    2. `USE_MALLOC_FAILED_HOOK` = **Enabled**.
    3. Leave the rest (heap_5 + external SRAM region set up in `main.c`,
       `USE_NEWLIB_REENTRANT` Enabled).

## C. Project Manager

15. *Project Manager → Advanced Settings → Generated Function Calls*: make sure
    the order is
    `SystemClock_Config, MX_GPIO_Init, MX_DMA_Init, MX_FSMC_Init, MX_I2C1_Init,
    MX_TIM1_Init, MX_USART1_UART_Init, MX_USART2_UART_Init, MX_ADC1_Init,
    MX_TIM3_Init, MX_TIM5_Init, MX_IWDG_Init` — **IWDG last**, DMA before
    ADC/USART.
16. Keep "Generate peripheral initialization as a pair of '.c/.h' files per
    peripheral" = on, toolchain **CMake**, "Keep User Code when re-generating"
    = on, "Copy only the necessary library files".

## D. Optional (recommended)

17. **RCC clock source (not mirrored in code — apply only after checking the
    board):** `SystemClock_Config()` currently runs the PLL from the internal
    16 MHz HSI. HSI drifts up to several percent over temperature, which can
    disturb the 115200 baud links on a bike outdoors. The board has an 8 MHz
    crystal on PH0/PH1 (already set as HSE in the pinout): in *Clock
    Configuration* select **PLL Source Mux = HSE**, then
    **/M = 4** (8 MHz / 4 = 2 MHz PLL input, the value RM0090 recommends for
    low jitter), **×N = 168** (VCO 336 MHz), **/P = 2** → SYSCLK 168 MHz.
    (/M = 8 was only right for the 16 MHz HSI.)
    1. Typing 168 into HCLK makes CubeMX also change **APB2 Prescaler to /2**.
       Set it back to **/4** (APB1 /4, APB2 /4: PCLK1 = PCLK2 = 42 MHz,
       timers 84 MHz), which keeps every peripheral clock identical to the
       tested build. If you keep APB2 /2 instead, you **must** set ADC1 Clock
       Prescaler = PCLK2 divided by **4** (step 9.3): ADCCLK would otherwise
       be 42 MHz, above the 36 MHz maximum of the STM32F407.
    2. Optional: /Q = 7 gives 48 MHz on the USB/SDIO/RNG clock (unused here,
       but it clears CubeMX's red marker).
    3. Verify the 8 MHz crystal is populated before doing this. If HSE does not
       start, `HAL_RCC_OscConfig` fails → `Error_Handler` → the board resets
       in a loop with a blank LCD.

## E. Generate and verify

18. **GENERATE CODE**.
19. `git diff --stat` — expected: no functional change in `Core/` versus what
    is committed (the mirrored code), `.ioc` modified, maybe `.mxproject`.
20. Build: `cmake --preset Debug && cmake --build build/Debug` → 0 warnings.
21. If CubeMX re-adds `Drivers/Rs232` / `Drivers/Sensor` references anywhere
    (it should not — they were user code), remove them: that code now lives in
    `App/Log/console.c` and `App/Throttle/analog_in.c`.

### Reference: generated symbols the firmware depends on

| Symbol | From step |
|---|---|
| `htim3`, `MX_TIM3_Init`, `HAL_TIM_MspPostInit`, `THROTTLE_PWM_Pin/_GPIO_Port` | 2–3 |
| `htim5`, `MX_TIM5_Init` | 4 |
| `MOTOR_FG_Pin/_GPIO_Port/_EXTI_IRQn` | 5 |
| `BRAKE_IN_Pin/_GPIO_Port/_EXTI_IRQn` | 6 |
| `HALL_A/B/C_Pin/_GPIO_Port/_EXTI_IRQn` | 7 |
| `EXTI2_IRQHandler`, `EXTI9_5_IRQHandler`, `EXTI15_10_IRQHandler` | 8 |
| ADC1 5-rank sequence, `POT_ADC_Pin`, `EXT_THROTTLE_Pin`, `CURR_SENSE_Pin`, `BATT_SENSE_Pin` | 9 |
| `hdma_usart2_rx`, `hdma_usart2_tx`, `DMA1_Stream5/6_IRQHandler` | 10 |
| `hiwdg`, `MX_IWDG_Init`, `HAL_IWDG_MODULE_ENABLED` | 11 |
| `vApplicationStackOverflowHook`, `vApplicationMallocFailedHook` (bodies in USER CODE 4/5) | 14 |
