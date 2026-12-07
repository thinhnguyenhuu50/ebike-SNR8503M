"""System A firmware: interrupts, FreeRTOS tasks (CMSIS-RTOS2 priority, period) and peripherals."""
from common_mpl import plt, save, block, arrow, TXT, TXT2, INK

RED_E, RED_F = "#B91C1C", "#FEE2E2"
BLUE_E, BLUE_F = "#1D4ED8", "#BFDBFE"
GRN_E, GRN_F = "#15803D", "#ECFDF5"
ISR_F, ISR_E = "#FEF2F2", "#B91C1C"

fig, ax = plt.subplots(figsize=(12.5, 6.0))
ax.set_xlim(0, 12.5)
ax.set_ylim(-0.95, 5.05)
ax.set_aspect("equal")
ax.axis("off")
fig.subplots_adjust(left=0, right=1, top=1, bottom=0)

W, G = 1.6, 0.18
X = [0.12 + i * (W + G) for i in range(7)]
names = [("Supervisor", "Realtime, 20 ms\nheartbeats, IWDG", RED_F, RED_E),
         ("Control", "High, 10 ms\nthrottle loop + FSM", BLUE_F, BLUE_E),
         ("EspLink", "AboveNormal, <= 10 ms\n$TEL 10 Hz, $CMD/$ACK", "#F8FAFC", "#475569"),
         ("CommandParser", "Normal, on event\nRS232 + web console", "#F8FAFC", "#475569"),
         ("GUI_Task", "Normal, LVGL\nrefresh 100 ms", "#F8FAFC", "#475569"),
         ("Service", "Low, 100 ms\ndeferred EEPROM write", "#F8FAFC", "#475569"),
         ("LogTx", "BelowNormal, event\nlog ring -> RS232", "#F8FAFC", "#475569")]
T = [block(ax, X[i], 2.05, W, 0.95, n, b, fc, ec, lw=1.6 if n == "Control" else 1.2)
     for i, (n, b, fc, ec) in enumerate(names)]

# interrupts (row above)
isr_ctl = block(ax, X[0] + 0.25, 3.75, 2 * W + G - 0.25, 1.05, "EXTI2 / EXTI9_5 / ADC1 + DMA2",
                "brake PD2 (forces PWM low at once)\nFG PC7 edges, 1 µs stamps (TIM5)\n5-channel ADC scan, circular DMA",
                ISR_F, ISR_E, fs=9, bfs=8)
isr_u2 = block(ax, X[2], 3.75, W, 1.05, "USART2 + DMA", "ESP-12E link\n115200 8N1", ISR_F, ISR_E, fs=9, bfs=8)
isr_u1 = block(ax, X[3], 3.75, W, 1.05, "USART1 + DMA", "RS232 console\n115200 8N1", ISR_F, ISR_E, fs=9, bfs=8)
isr_lcd = block(ax, X[4], 3.75, W, 1.05, "DMA2 Stream1", "LCD flush\n(FSMC), touch", ISR_F, ISR_E, fs=9, bfs=8)
ax.text(X[5] + 0.05, 4.45, "Interrupts: NVIC priority 5\n(FreeRTOS-safe API only)", fontsize=8.5, color=TXT2,
        ha="left", va="center")
arrow(ax, [(X[1] + W / 2, 3.75), T[1]["t"]])
arrow(ax, [isr_u2["b"], T[2]["t"]])
arrow(ax, [isr_u1["b"], T[3]["t"]])
arrow(ax, [isr_lcd["b"], T[4]["t"]], ls="--")

# shared data (note box at the bottom)
ax.add_patch(plt.Rectangle((0.12, -0.62), 12.26, 0.9, fc="#F1F5F9", ec="#CBD5E1", lw=0.8, zorder=0))
ax.text(0.25, 0.2, "Shared data between tasks (copied under short critical sections)", fontsize=8.6, fontweight="bold",
        color=TXT, ha="left", va="top")
ax.text(0.25, -0.05, "telemetry snapshot: written by Control every 10 ms; read by EspLink, GUI_Task, LogTx.   "
        "settings (max speed, source): written by GUI_Task, EspLink, CommandParser;\nread by Control, saved by Service.   "
        "log ring (48 lines): written by every task; read by LogTx (RS232) and EspLink (web log).   "
        "Not shown: ledBlinking (Normal; LED 1 Hz, 4 Hz on brake/fault).",
        fontsize=8.2, color=TXT, ha="left", va="top", linespacing=1.3)

# peripherals (row below)
P = {0: ("IWDG", "~1 s timeout"), 1: ("TIM3_CH1 PWM", "PC6 -> SNR8503M"), 2: ("ESP-12E", "Wi-Fi AP, web"),
     4: ("LCD + touch", "ILI9341 / XPT2046"), 5: ("AT24C512", "I2C1, A/B + CRC"), 6: ("USART1 TX", "MAX232 -> DB9")}
for i, (n, b) in P.items():
    pb = block(ax, X[i], 0.6, W, 0.95, n, b, GRN_F, GRN_E, fs=9, bfs=8)
    arrow(ax, [T[i]["b"], pb["t"]])
arrow(ax, [(X[0] + W * 0.8, 2.05), (X[1] + 0.25, 1.55)], color=RED_E, ls="--")
ax.text(X[0] + W * 0.8 + 0.1, 1.78, "cut PWM\non stall", fontsize=8, color=RED_E, ha="right", va="center")
ax.text(X[3] + W / 2, 1.07, "(console output goes\nto the log ring)", fontsize=8, color=TXT2, ha="center", va="center")

save(fig, "ch2_software_tasks")
print("ok")
