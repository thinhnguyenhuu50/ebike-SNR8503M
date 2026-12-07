"""Sensorless six-step: terminal voltage of phase U and back-EMF zero-crossing detection (idealised),
plus the usual start-up sequence of a sensorless BLDC drive."""
import numpy as np
from matplotlib.patches import FancyBboxPatch
from common_mpl import plt, save, style_axes, S1, S2, S3, TXT, TXT2, GRID

VDC, E = 1.0, 0.36            # normalised DC bus and back-EMF amplitude
th = np.linspace(0, 360, 3601)


def u_terminal(theta):
    """Phase U: high side on [0,120), floating [120,180), low side [180,300), floating [300,360)."""
    x = theta % 360
    falling = VDC / 2 + E * (1 - 2 * (x - 120) / 60)     # +E -> -E, zero crossing at 150
    rising = VDC / 2 - E * (1 - 2 * (x - 300) / 60)      # -E -> +E, zero crossing at 330
    return np.select([x < 120, x < 180, x < 300], [VDC, falling, 0.0], rising)


fig = plt.figure(figsize=(8.6, 5.6))
gs = fig.add_gridspec(2, 1, height_ratios=[2.3, 1], hspace=0.5)
ax = fig.add_subplot(gs[0])
v = u_terminal(th)
ax.plot(th, v, color=S1, lw=1.8, label="terminal voltage of phase U (PWM chopping not shown)")
ax.axhline(VDC / 2, color=TXT2, lw=1.1, ls=(0, (5, 3)))
ax.text(362, VDC / 2, "V$_{DC}$/2\n(virtual neutral)", va="center", ha="left", fontsize=8.8, color=TXT2)
for a, b in ((120, 180), (300, 360)):
    ax.axvspan(a, b, color="#f1f5f9", zorder=0, lw=0)
    ax.text((a + b) / 2, 1.08, "U floating:\nBEMF visible", ha="center", va="bottom", fontsize=8.3, color=TXT2)
for zc, cm, ya, ly, va in ((150, 180, 0.68, VDC / 2 - 0.05, "top"), (330, 360, 0.3, VDC / 2 + 0.05, "bottom")):
    ax.plot([zc], [VDC / 2], marker="o", ms=7, mfc=S2, mec="white", mew=1.6, zorder=5)
    ax.annotate("", xy=(cm, ya), xytext=(zc, ya),
                arrowprops=dict(arrowstyle="->", color=TXT, lw=0.9, shrinkA=0, shrinkB=0))
    ax.text((zc + cm) / 2, ya + 0.03, "+30°", ha="center", va="bottom", fontsize=8.8, color=TXT)
    ax.axvline(cm, color=TXT, lw=0.9, ls=(0, (2, 2)))
    ax.text(zc - 3, ly, "zero\ncrossing", ha="right", va=va, fontsize=8.5, color=TXT)
ax.text(60, VDC + 0.03, "high side on (U+)", ha="center", va="bottom", fontsize=8.5, color=TXT)
ax.text(240, 0.03, "low side on (U-)", ha="center", va="bottom", fontsize=8.5, color=TXT)
ax.text(178, -0.16, "commutate", ha="right", va="top", fontsize=8.5, color=TXT)
ax.text(358, -0.16, "commutate", ha="right", va="top", fontsize=8.5, color=TXT)
ax.set_xlim(0, 360)
ax.set_ylim(-0.3, 1.32)
ax.set_xticks(range(0, 361, 60))
ax.set_yticks([0, VDC / 2, VDC])
ax.set_yticklabels(["0", "", "V$_{DC}$"])
ax.set_xlabel("electrical angle (degrees)")
ax.set_title("(a) Back-EMF zero-crossing detection on the floating phase (idealised)", loc="left",
             fontsize=10, color=TXT)
style_axes(ax, grid_y=False)
for s in range(0, 361, 60):
    ax.axvline(s, color=GRID, lw=0.8, zorder=0)

# (b) start-up sequence
bx = fig.add_axes([0.03, 0.02, 0.95, 0.27])
bx.axis("off")
bx.set_xlim(-0.1, 10.15)
bx.set_ylim(0, 2.2)
stages = [
    (0.0, 2.9, S3, "1. Alignment", "two phases energised at low\nduty: rotor locks to a known\nposition (no BEMF at standstill)"),
    (3.4, 3.0, S2, "2. Open-loop forced start", "commutate at a fixed, rising rate\nwith a set start duty until the\nBEMF is large enough to detect"),
    (6.9, 3.1, S1, "3. Closed-loop (BEMF)", "commutate 30° after each detected\nzero crossing; speed set by the\nPWM duty"),
]
for x, w, col, head, body in stages:
    bx.add_patch(FancyBboxPatch((x, 0.15), w, 1.55, boxstyle="round,pad=0.02,rounding_size=0.08",
                                fc="white", ec=col, lw=1.6))
    bx.text(x + 0.12, 1.5, head, ha="left", va="top", fontsize=9.3, fontweight="bold", color=TXT)
    bx.text(x + 0.12, 1.08, body, ha="left", va="top", fontsize=8.3, color=TXT)
for x in (2.95, 6.45):
    bx.annotate("", xy=(x + 0.42, 0.93), xytext=(x, 0.93),
                arrowprops=dict(arrowstyle="-|>", color=TXT, lw=1.0, shrinkA=0, shrinkB=0))
bx.text(0, 2.05, "(b) Typical start-up sequence of a sensorless BLDC drive", ha="left", va="center",
        fontsize=10, color=TXT)
fig.subplots_adjust(left=0.08, right=0.86, top=0.95, bottom=0.03)
save(fig, "ch1_bldc_sensorless")
print("ok")
