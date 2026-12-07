"""Steady-state PWM duty versus throttle demand for four max-speed settings (System A).
Computed with the firmware's own integer arithmetic (fw_math.py); ramp settled, governor inactive."""
from common_mpl import plt, save, style_axes, S1, S2, S3, S4, TXT, TXT2
import fw_math as fw

SETTINGS = [(10, S1), (15, S2), (20, S3), (26, S4)]    # fixed slot order, one colour per setting
thr = list(range(0, 1001))
x = [t / 10 for t in thr]
start = fw.zero_speed_duty() / 10                      # ~28.2 % duty: table extrapolated to 0 km/h

fig, ax = plt.subplots(figsize=(8.6, 4.9))
style_axes(ax, grid_y=True, grid_x=True)

# context bands (recessive)
ax.axvspan(0, fw.DEADBAND / 10, color="#e7e7e7", lw=0, zorder=0)
ax.text(fw.DEADBAND / 10 + 1.4, 4.0, "deadband 3 % (duty 0)", fontsize=8.3, color=TXT2, ha="left", va="center")
ax.axhspan(fw.DMIN / 10, start, color="#f3f3f3", lw=0, zorder=0)
ax.text(99, (fw.DMIN / 10 + start) / 2,
        "10-28 % duty: wheel at rest\n(calibration table extrapolated to 0 km/h)",
        fontsize=8.2, color=TXT2, ha="right", va="center", linespacing=1.25)

for kmh, col in SETTINGS:
    y = [fw.steady_duty(t, kmh) / 10 for t in thr]
    ax.plot(x, y, color=col, lw=2.0, solid_capstyle="round", label=f"{kmh} km/h", zorder=3)
    end = y[-1]
    ax.text(101.5, end, f"{kmh} km/h: {end:.1f} %", fontsize=8.6, color=TXT, ha="left", va="center")

ax.set_xlim(0, 100)
ax.set_ylim(0, 102)
ax.set_xticks(range(0, 101, 10))
ax.set_yticks(range(0, 101, 10))
ax.set_xlabel("throttle demand before the deadband (% of travel)", fontsize=9.5)
ax.set_ylabel("PWM duty at TIM3_CH1 = SNR8503M pin 8 (%)", fontsize=9.5)
leg = ax.legend(title="max-speed setting", loc="upper left", bbox_to_anchor=(0.04, 0.97), frameon=False,
                fontsize=8.6, title_fontsize=8.6, labelcolor=TXT2)
leg.get_title().set_color(TXT2)
ax.text(0, -15.5, "Firmware integer arithmetic (control.c, speed_cal.c), SCALE limit mode, ramp settled, governor "
        "inactive.\nDuty = 0 while the output is < 0.5 %, then 10 % + 0.9 x output; full throttle gives the cap "
        "for the selected limit.", fontsize=8, color=TXT2, ha="left", va="top", transform=ax.transData,
        linespacing=1.3)

save(fig, "ch2_duty_mapping")
print("ok")
