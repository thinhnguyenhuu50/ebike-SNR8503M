"""Speed calibration of System A: measured wheel speed versus PWM duty (CFG_SPEED_CAL_TABLE,
wheel off the ground) and the piecewise-linear curve the firmware uses to turn a km/h limit into a duty cap."""
from common_mpl import plt, save, style_axes, S1, TXT, TXT2
import fw_math as fw

pts = [(d / 10, v / 10) for d, v in fw.CAL]
x0 = fw.zero_speed_duty() / 10                              # extrapolated duty at 0 km/h (~28.2 %)

fig, ax = plt.subplots(figsize=(8.2, 4.9))
style_axes(ax, grid_y=True, grid_x=True)

# context: selectable limit range and the module's minimum duty
ax.axhspan(fw.SPEED_MIN, fw.SPEED_MAX, color="#f3f3f3", lw=0, zorder=0)
ax.text(11.5, fw.SPEED_MAX - 0.4, "selectable max speed\n10-26 km/h", fontsize=8.3, color=TXT2, ha="left", va="top",
        linespacing=1.25)
ax.axvline(fw.DMIN / 10, color="#9a9a9a", lw=1.0, ls=":", zorder=1)
ax.text(fw.DMIN / 10 + 0.8, 5.6, "SNR8503M minimum\nduty 10 % (below: stop)", fontsize=8.2, color=TXT2, ha="left",
        va="bottom", linespacing=1.25)

# firmware curve: dashed extrapolation of the first segment, solid between measured points
ax.plot([x0, pts[0][0]], [0, pts[0][1]], color=S1, lw=2.0, ls=(0, (4, 3)), zorder=3)
ax.plot([p[0] for p in pts], [p[1] for p in pts], color=S1, lw=2.0, zorder=3)
ax.scatter([p[0] for p in pts], [p[1] for p in pts], s=58, color=S1, edgecolor="white", linewidth=1.6, zorder=4)
for (d, v), (dx, dy, ha) in zip(pts, [(1.2, -0.2, "left"), (1.2, -0.4, "left"), (1.2, -0.4, "left"),
                                      (-1.4, 0.9, "right")]):
    ax.text(d + dx, v + dy, f"{d:.1f} %, {v:.1f} km/h", fontsize=8.3, color=TXT, ha=ha, va="top")
ax.text(x0 + 5.5, 0.3, f"0 km/h at {x0:.1f} % (extrapolated)", fontsize=8.2, color=TXT2, ha="left", va="bottom")

# example: default limit 15 km/h -> duty cap
d15 = fw.duty_for_speed(150) / 10
ax.plot([0, d15, d15], [15, 15, 0], color="#7a7a7a", lw=1.0, ls="--", zorder=2)
ax.text(d15 + 1.0, 14.6, f"limit 15 km/h -> duty {d15:.1f} %\n(cap {fw.output_cap(15) / 10:.1f} % of the output range)",
        fontsize=8.3, color=TXT, ha="left", va="top", linespacing=1.25)

ax.set_xlim(0, 104)
ax.set_ylim(0, 28)
ax.set_xticks(range(0, 101, 10))
ax.set_xlabel("PWM duty at SNR8503M pin 8 (%)", fontsize=9.5)
ax.set_ylabel("steady wheel speed (km/h)", fontsize=9.5)
ax.text(0, -4.6, "Points: CFG_SPEED_CAL_TABLE in App/config.h, measured with the wheel lifted off the ground, speed read "
        "on the LCD (from FG).\nSolid line: linear interpolation used by speed_cal.c; dashed: its extrapolation of the "
        "first segment.", fontsize=8, color=TXT2, ha="left", va="top", linespacing=1.3)

save(fig, "ch4_speed_calibration")
print("ok")
