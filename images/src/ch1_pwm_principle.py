"""PWM principle: duty cycle D = t_on / T and average voltage V_avg = D * V_DC (idealised)."""
import numpy as np
from common_mpl import plt, save, style_axes, S1, TXT, TXT2

fig, axes = plt.subplots(2, 1, figsize=(7.2, 4.6), sharex=True)
T = 1.0
for ax, duty in zip(axes, (0.25, 0.75)):
    t = np.linspace(0, 3 * T, 3001)
    v = ((t % T) < duty * T).astype(float)
    ax.plot(t, v, color=S1, lw=1.8, solid_joinstyle="round", solid_capstyle="round")
    ax.hlines(duty, 0, 3 * T, color=TXT2, lw=1.2, ls=(0, (5, 3)))
    ax.text(3.08 * T, duty, f"V$_{{avg}}$ = {duty:.2f} V$_{{DC}}$", va="center", ha="left", fontsize=9.5, color=TXT)
    # t_on and T dimension arrows in the second period
    y_on, y_T = 1.12, 1.30
    ax.annotate("", xy=(T, y_on), xytext=(T + duty * T, y_on),
                arrowprops=dict(arrowstyle="<->", color=TXT, lw=0.9, shrinkA=0, shrinkB=0))
    ax.text(T + duty * T / 2, y_on + 0.03, "t$_{on}$", ha="center", va="bottom", fontsize=9.5, color=TXT)
    ax.annotate("", xy=(2 * T, y_T), xytext=(3 * T, y_T),
                arrowprops=dict(arrowstyle="<->", color=TXT, lw=0.9, shrinkA=0, shrinkB=0))
    ax.text(2.5 * T, y_T + 0.03, "T = 1 / f$_{PWM}$", ha="center", va="bottom", fontsize=9.5, color=TXT)
    ax.set_ylim(-0.12, 1.55)
    ax.set_yticks([0, 1])
    ax.set_yticklabels(["0", "V$_{DC}$"])
    ax.set_title(f"D = t$_{{on}}$ / T = {int(duty * 100)} %", loc="left", fontsize=10, color=TXT, pad=2)
    style_axes(ax)
axes[-1].set_xticks([0, T, 2 * T, 3 * T])
axes[-1].set_xticklabels(["0", "T", "2T", "3T"])
axes[-1].set_xlabel("time")
axes[0].set_xlim(0, 3.75 * T)
fig.tight_layout(h_pad=1.2)
save(fig, "ch1_pwm_principle")
print("ok")
