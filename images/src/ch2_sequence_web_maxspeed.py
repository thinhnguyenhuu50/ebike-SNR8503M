"""Sequence diagram: changing the max speed from the web page (System A).
Sources: esp8266/src/web_task.cpp, cmd_tx_task.cpp (300 ms ACK timeout, 3 tries), App/Link/protocol.c
(MAXSPD -> settings_set_max_speed, $ACK maxs=N), App/Settings/settings.c (1.5 s save delay, A/B slots,
read-back verify)."""
from matplotlib.patches import FancyBboxPatch
from common_mpl import plt, save, block, arrow, TXT, TXT2, INK

W, H = 10.2, 8.45
fig, ax = plt.subplots(figsize=(W, H + 0.5))
ax.set_xlim(0, W)
ax.set_ylim(-0.5, H)
ax.set_aspect("equal")
ax.axis("off")
fig.subplots_adjust(left=0, right=1, top=1, bottom=0)

WIFI, UART, CALL, I2C = "#15803D", "#1D4ED8", "#475569", "#C2410C"
L = {"web": 0.85, "esp": 3.05, "link": 5.35, "set": 7.45, "ee": 9.35}
heads = [("web", "Browser", "phone or laptop"), ("esp", "ESP8266", "WebTask, CmdTxTask"),
         ("link", "STM32: EspLink", "task, USART2 + DMA"), ("set", "STM32: settings", "Control, GUI, Service"),
         ("ee", "AT24C512", "I2C1, slots A/B")]
TOP, BOTTOM = 7.62, 0.15
for k, t, b in heads:
    block(ax, L[k] - 0.82, TOP, 1.64, 0.68, t, b, "#F8FAFC", "#475569", fs=9.6, bfs=8.2)
    ax.plot([L[k], L[k]], [TOP, BOTTOM], color="#94A3B8", lw=1.0, ls=(0, (4, 3)), zorder=0)


def msg(y, a, b, text, color=CALL, dashed=False, lines=1):
    x1, x2 = L[a], L[b]
    arrow(ax, [(x1, y), (x2, y)], color=color, ls="--" if dashed else "-", lw=1.2)
    ax.text((x1 + x2) / 2, y + 0.06, text, ha="center", va="bottom", fontsize=8.8, color=TXT,
            linespacing=1.15, bbox=dict(fc="white", ec="none", pad=0.6))


def self_msg(y, k, text, color=CALL):
    x = L[k]
    ax.plot([x, x + 0.32, x + 0.32], [y + 0.13, y + 0.13, y - 0.13], color=color, lw=1.2)
    arrow(ax, [(x + 0.32, y - 0.13), (x, y - 0.13)], color=color, lw=1.2)
    ax.text(x + 0.42, y, text, ha="left", va="center", fontsize=8.6, color=TXT, linespacing=1.15,
            bbox=dict(fc="white", ec="none", pad=0.6))


def note(x0, x1, y0, y1, text):
    ax.add_patch(FancyBboxPatch((x0, y0), x1 - x0, y1 - y0, boxstyle="round,pad=0,rounding_size=0.06",
                                fc="#FEF9C3", ec="#CA8A04", lw=0.9, zorder=3))
    ax.text((x0 + x1) / 2, (y0 + y1) / 2, text, ha="center", va="center", fontsize=8.4, color=TXT,
            linespacing=1.2, zorder=4)


msg(7.28, "web", "esp", "POST /api/maxspeed   kmh=N", WIFI)
self_msg(6.88, "esp", "range check N in smin..smax (from $INF);\nout of range: HTTP 400, nothing sent")
msg(6.45, "esp", "web", "202 {\"id\": n}  (queued)", WIFI, dashed=True)
msg(6.05, "esp", "link", "$CMD,seq,MAXSPD,N*CRC", UART)
msg(5.65, "link", "set", "settings_set_max_speed(N)")
msg(5.25, "set", "link", "ok: RAM value set, save pending", dashed=True)
msg(4.85, "link", "esp", "$ACK,seq,0,maxs=N*CRC", UART)
msg(4.45, "esp", "web", "SSE event \"cmd\": ok", WIFI)
note(L["esp"] - 0.55, L["link"] + 0.55, 3.7, 4.15,
     "no $ACK within 300 ms: resend with the same seq\n(3 tries), then SSE \"cmd\": no answer from controller")
note(L["set"] - 0.95, L["ee"] + 0.7, 3.7, 4.15,
     "Control uses the new cap in its next 10 ms cycle;\nGUI_Task shows MAX N on the LCD")
msg(3.3, "link", "esp", "$TEL,...,maxs=N,...*CRC  (10 Hz)", UART)
msg(2.9, "esp", "web", "SSE event \"tel\": page shows N", WIFI)

# time gap before the deferred save
ax.plot([L["link"] - 0.6, L["ee"] + 0.75], [2.55, 2.55], color="#94A3B8", lw=0.9, ls=":")
ax.text((L["set"] + L["ee"]) / 2 - 0.9, 2.55, "1.5 s after the last change (Service task, 100 ms period)",
        ha="center", va="center", fontsize=8.4, color=TXT2, style="italic",
        bbox=dict(fc="white", ec="none", pad=1.0))
msg(2.05, "set", "ee", "write record (seq, max,\nsource, CRC16), older slot", I2C)
msg(1.6, "ee", "set", "read back, compare", I2C, dashed=True)
msg(1.2, "set", "link", "LOG_I to the log ring", CALL, dashed=True)
msg(0.8, "link", "esp", "$LOG,...,saved to slot A|B*CRC", UART)
msg(0.4, "esp", "web", "SSE event \"log\"", WIFI)

# legend for the colour of the arrows (one row under the lifelines)
lx, ly = 0.2, -0.28
ax.text(lx, ly, "Arrow colour:", fontsize=8.4, fontweight="bold", color=TXT, ha="left", va="center")
x = lx + 1.05
for c, t in [(WIFI, "HTTP / SSE over Wi-Fi"), (UART, "UART frame, 115200 8N1"), (CALL, "call inside the STM32"),
             (I2C, "I2C bus")]:
    ax.plot([x, x + 0.35], [ly, ly], color=c, lw=1.6)
    tx = ax.text(x + 0.43, ly, t, fontsize=8.2, color=TXT2, ha="left", va="center")
    x += 0.43 + 0.062 * len(t) + 0.45
ax.text(x, ly, "dashed: reply", fontsize=8.2, color=TXT2, ha="left", va="center")

save(fig, "ch2_sequence_web_maxspeed")
print("ok")
