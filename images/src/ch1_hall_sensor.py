"""Hall sensors of a BLDC hub motor.

(a) Developed view: three latch-type Hall sensors 120 electrical degrees apart above the
    rotor magnets, with the output code at one rotor position.
(b) Interface of one open-collector Hall sensor, values from the System B testboard
    (channel HA: R8 4.7 k pull-up to 3.3 V, R9 1 k, C23 4.7 nF; sensor supplied from 5 V,
    connector P6 pin 4 = HA_IN; HA goes to PB6 = TIM4_CH1 of the STM32F103).
"""
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch, FancyArrowPatch
import schemdraw
import schemdraw.elements as elm

from common_mpl import save, TXT, TXT2, INK

N_FILL, N_EDGE = "#FDE8E8", "#B91C1C"
S_FILL, S_EDGE = "#E3ECFD", "#1D4ED8"
SENSOR_FILL, SENSOR_EDGE = "#FFF7E0", "#B45309"
NOTE = "#475569"
P = 26  # pole pairs of the hub motor

fig = plt.figure(figsize=(9.4, 7.4))
gs = fig.add_gridspec(2, 1, height_ratios=[1.0, 1.25], hspace=0.2)
ax = fig.add_subplot(gs[0])
bx = fig.add_subplot(gs[1])

# ------------------------------------------------------------------ (a) placement
ax.set_xlim(-60, 770)
ax.set_ylim(-1.0, 3.05)
ax.axis("off")
ax.text(-60, 2.98, "(a) Three Hall sensors 120° electrical apart above the rotor magnets (developed view)",
        ha="left", va="top", fontsize=10.5, fontweight="bold", color=TXT)

# rotor magnets: N/S poles, 180 electrical degrees each
for k in range(4):
    x0 = 180 * k
    north = (k % 2 == 0)
    ax.add_patch(Rectangle((x0, 0.0), 180, 0.75, fc=N_FILL if north else S_FILL,
                           ec=N_EDGE if north else S_EDGE, lw=1.1))
    ax.text(x0 + 90, 0.375, "N" if north else "S", ha="center", va="center",
            fontsize=13, fontweight="bold", color=N_EDGE if north else S_EDGE)
ax.text(-12, 0.375, "rotor\nmagnets", ha="right", va="center", fontsize=8.8, color=TXT2)

# stator surface (air gap) and the three sensors
ax.plot([0, 720], [1.02, 1.02], color="#94A3B8", lw=0.8, ls=(0, (4, 3)), zorder=0.5)
ax.text(-12, 1.03, "stator\n(sensors)", ha="right", va="center", fontsize=8.8, color=TXT2)
sensors = [("H$_A$", 30, 1), ("H$_B$", 150, 1), ("H$_C$", 270, 0)]
for name, xc, out in sensors:
    ax.add_patch(FancyBboxPatch((xc - 22, 0.86), 44, 0.34, boxstyle="round,pad=0,rounding_size=6",
                                fc=SENSOR_FILL, ec=SENSOR_EDGE, lw=1.2, mutation_aspect=0.02))
    ax.text(xc, 1.03, name, ha="center", va="center", fontsize=9.5, fontweight="bold", color=TXT)
    ax.text(xc, 1.36, f"out = {out}", ha="center", va="bottom", fontsize=9, color=TXT)

# 120 degree spacing
for xa, xb_ in ((30, 150), (150, 270)):
    ax.add_patch(FancyArrowPatch((xa, 1.95), (xb_, 1.95), arrowstyle="<|-|>,head_length=4,head_width=2.2",
                                 color=INK, lw=0.9, mutation_scale=1.0, shrinkA=0, shrinkB=0))
    ax.text((xa + xb_) / 2, 2.02, "120° el.", ha="center", va="bottom", fontsize=8.8, color=TXT)
for xc in (30, 150, 270):
    ax.plot([xc, xc], [1.62, 2.05], color=INK, lw=0.6)

ax.text(415, 2.62,
        "Rotor position shown: H$_A$ H$_B$ H$_C$ = 1 1 0.\n"
        "Latch Hall IC: output 1 over a N pole, 0 over a S pole\n"
        "(polarity depends on the sensor and its mounting).\n"
        "Each output toggles every 180° el.; the three together\n"
        "give 6 codes per 360° el. (000 and 111 never occur).",
        ha="left", va="top", fontsize=8.6, color=TXT, linespacing=1.3)

# one pole pair
ax.plot([0, 0, 360, 360], [-0.22, -0.32, -0.32, -0.22], color=INK, lw=0.9)
ax.text(180, -0.42, f"1 pole pair = 360° el. = 360°/p mech. ({360 / P:.1f}° for p = {P});\n"
                    f"120° el. between sensors = {120 / P:.1f}° mech.",
        ha="center", va="top", fontsize=8.6, color=TXT, linespacing=1.25)

# rotor motion
ax.add_patch(FancyArrowPatch((440, -0.32), (600, -0.32), arrowstyle="-|>,head_length=6,head_width=3",
                             color=INK, lw=1.1, mutation_scale=1.0))
ax.text(612, -0.32, "rotor motion", ha="left", va="center", fontsize=8.8, color=TXT2)

# ------------------------------------------------------------------ (b) interface
bx.axis("off")
with schemdraw.Drawing(canvas=bx, show=False) as d:
    d.config(unit=2.0, fontsize=9.5, font="DejaVu Sans", color=TXT, lw=1.2)

    # Hall IC (inside the motor)
    elm.Rect(corner1=(0, 0), corner2=(3.6, 3.4), lw=1.2)
    elm.Label().at((0.05, -0.2)).label("Hall IC (latch,\nopen collector)", fontsize=9,
                                        halign="left", valign="top")
    elm.Label().at((0.72, 2.1)).label("Hall element\n+ amplifier\n+ Schmitt\ntrigger", fontsize=8.2,
                                        halign="center", color=NOTE)
    q = elm.BjtNpn().right().anchor("base").at((1.75, 1.45))
    elm.Line().at((1.35, 1.45)).to((1.75, 1.45))
    elm.Line().at(q.collector).to((q.collector[0], 2.4))
    elm.Line().at((q.collector[0], 2.4)).to((3.6, 2.4))
    elm.Line().at(q.emitter).to((q.emitter[0], -0.6))
    elm.Ground().at((q.emitter[0], -0.6))
    elm.Line().at((1.0, 3.4)).to((1.0, 4.2))
    elm.Vdd().at((1.0, 4.2)).label("+5 V (sensor supply)", fontsize=9)
    elm.Label().at((1.0, 3.17)).label("VCC", fontsize=8.2, color=NOTE)
    elm.Label().at((3.47, 2.66)).label("OUT", fontsize=8.2, halign="right", color=NOTE)
    elm.Label().at((q.emitter[0] - 0.12, 0.2)).label("GND", fontsize=8.2, halign="right", color=NOTE)

    # motor / controller boundary
    elm.Line().at((4.6, -1.0)).to((4.6, 4.3)).linestyle("--").color("#94A3B8")
    elm.Label().at((4.45, 4.1)).label("motor", fontsize=8.5, halign="right", color=NOTE)
    elm.Label().at((4.75, 4.1)).label("controller\nboard", fontsize=8.5, halign="left", color=NOTE)

    # output line, pull-up, RC filter, MCU input
    elm.Line().at((3.6, 2.4)).to((7.0, 2.4))
    elm.Label().at((5.8, 2.66)).label("HA_IN (P6-4)", fontsize=8.5)
    elm.Dot().at((7.0, 2.4))
    elm.Resistor().at((7.0, 2.4)).to((7.0, 4.4)).label("R8 4.7 kΩ\npull-up", loc="bottom", ofst=0.12, fontsize=9)
    elm.Vdd().at((7.0, 4.4)).label("+3.3 V", fontsize=9)
    elm.Resistor().at((7.0, 2.4)).to((9.6, 2.4)).label("R9 1 kΩ", loc="top", ofst=0.08, fontsize=9)
    elm.Dot().at((9.6, 2.4))
    elm.Capacitor().at((9.6, 2.4)).to((9.6, 0.4)).label("C23\n4.7 nF", loc="bottom", ofst=0.12, fontsize=9)
    elm.Ground().at((9.6, 0.4))
    elm.Line().at((9.6, 2.4)).to((11.4, 2.4))
    elm.Dot(open=True).at((11.4, 2.4)).label("HA -> PB6\n(STM32F103,\nTIM4_CH1)", loc="right", ofst=0.15, fontsize=9)

    elm.Label().at((5.0, -0.55)).label(
        "S pole over the sensor -> output transistor on -> input ≈ 0 V;\n"
        "N pole -> transistor off, R8 pulls the input to 3.3 V.\n"
        "Pull-up to 3.3 V keeps the MCU pin within its supply.\n"
        "RC filter: τ = 1 kΩ × 4.7 nF = 4.7 µs (f_c ≈ 34 kHz).\n"
        "Same circuit for HB (R18, R19, C30 -> PB7) and HC (R24, R25, C36 -> PB8).",
        halign="left", valign="top", fontsize=8.5, color=NOTE)
d.draw(show=False, canvas=bx)

bx.text(0.0, 1.07, "(b) Interface of an open-collector Hall sensor (System B testboard, channel HA)",
        transform=bx.transAxes, ha="left", va="bottom", fontsize=10.5, fontweight="bold", color=TXT)

save(fig, "ch1_hall_sensor")
