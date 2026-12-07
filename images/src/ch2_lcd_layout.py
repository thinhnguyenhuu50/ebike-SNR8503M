"""LCD user interface of System A (2.8-inch ILI9341, 240 x 320, touch), annotated.
The screens are PC renders of the firmware's GUI code (App/GUI/gui_screens.c, LVGL 9.6) fed with idle
telemetry (wheel stopped); they are not photographs. Render inputs: lcd_src/*.ppm, written by the host
harness lcd_src/lcd_layout.c (built on the PC against App/GUI and LVGL, with stubbed telemetry)."""
import os
from PIL import Image
from matplotlib.patches import Circle, Rectangle
from common_mpl import plt, save, TXT, TXT2

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "lcd_src")
SCREENS = [("lcd_dash_ready.ppm", "(a) Dashboard, state READY"),
           ("lcd_dash_arming.ppm", "(b) ARMING: throttle not yet at zero"),
           ("lcd_dash_brake.ppm", "(c) BRAKE: brake lever pulled"),
           ("lcd_max_screen.ppm", "(d) Max-speed screen")]
SW, SH = 240, 320                    # screen pixels
S = 2.05 / SW                        # inch per screen pixel
GAP = 0.42                           # inch between screens
X0, Y0 = 0.25, 1.8                  # lower-left corner of the first screen (inch)
FW = X0 * 2 + 4 * SW * S + 3 * GAP
FH = Y0 + SH * S + 0.12

fig, ax = plt.subplots(figsize=(FW, FH))
ax.set_xlim(0, FW)
ax.set_ylim(0, FH)
ax.set_aspect("equal")
ax.axis("off")
fig.subplots_adjust(left=0, right=1, top=1, bottom=0)

origins = []
for i, (fn, cap) in enumerate(SCREENS):
    im = Image.open(os.path.join(SRC, fn)).convert("RGB").resize((SW * 3, SH * 3), Image.LANCZOS)
    x = X0 + i * (SW * S + GAP)
    ax.imshow(im, extent=(x, x + SW * S, Y0, Y0 + SH * S), interpolation="lanczos", zorder=1)
    ax.add_patch(Rectangle((x, Y0), SW * S, SH * S, fill=False, ec="#334155", lw=1.0, zorder=2))
    ax.text(x + SW * S / 2, Y0 - 0.1, cap, ha="center", va="top", fontsize=8.6, color=TXT)
    origins.append(x)


def badge(screen, px, py, n):
    """Numbered marker at screen pixel (px, py) (origin top-left)."""
    x = origins[screen] + px * S
    y = Y0 + (SH - py) * S
    ax.add_patch(Circle((x, y), 0.105, fc="#FDE047", ec="#1F2937", lw=0.9, zorder=5))
    ax.text(x, y - 0.005, str(n), ha="center", va="center", fontsize=7.4, fontweight="bold", color="#111827",
            zorder=6)


for px, py, n in [(80, 14, 1), (252, 14, 2), (80, 55, 3), (172, 93, 4), (252, 128, 5), (252, 200, 6),
                  (78, 259, 7), (128, 296, 8), (252, 296, 9)]:
    badge(0, px, py, n)
for px, py, n in [(30, 60, 10), (168, 88, 11), (150, 158, 12), (121, 250, 13), (166, 300, 14)]:
    badge(3, px, py, n)

items = [
    "1  Controller state: INIT, READY, ARMING, DRIVE, BRAKE, FAULT",
    "2  Web link (ESP8266 Wi-Fi access point): off / on",
    "3  Wheel speed computed from the FG signal (km/h)",
    "4  Active max-speed limit",
    "5  THR: throttle demand, OUT: controller output (0-100 %)",
    "6  Source, PWM duty, motor rpm, Hall, battery, current,",
    "    brake, limiter (\"n/a\", \"--\": not measured in this build)",
    "7  Fault text or hint (\"No faults\", \"Release throttle to arm\")",
    "8  Throttle source: potentiometer or external throttle",
    "9  Opens the max-speed screen",
    "10  Back to the dashboard",
    "11  Selected limit (km/h)",
    "12  Slider, 10-26 km/h",
    "13  -1 / +1 km/h",
    "14  Save state: Saving... / Saved / EEPROM error",
]
col1, col2 = items[:9], items[9:]
for j, t in enumerate(col1):
    ax.text(X0, 1.38 - j * 0.145, t, ha="left", va="center", fontsize=7.9, color=TXT)
for j, t in enumerate(col2):
    ax.text(origins[2] + 0.35, 1.38 - j * 0.145, t, ha="left", va="center", fontsize=7.9, color=TXT)
ax.text(origins[2] + 0.35, 1.38 - 7.2 * 0.145, "Screens: PC render of the firmware GUI code (App/GUI, LVGL 9.6)\n"
        "with idle telemetry; not photographs of the LCD.", ha="left", va="center", fontsize=7.6, color=TXT2,
        linespacing=1.25)

save(fig, "ch2_lcd_layout")
print("ok")
