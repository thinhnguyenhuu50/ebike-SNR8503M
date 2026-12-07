"""SNR8503M FG output: (a) speed feedback, (b) fault code pattern (manual V1.0, section 6.1)."""
import numpy as np
from common_mpl import plt, save, style_axes, S1, S2, TXT, TXT2

fig, (a1, a2) = plt.subplots(2, 1, figsize=(8.4, 4.6), gridspec_kw=dict(hspace=0.62))

# (a) speed: one FG period per electrical revolution
T = 1.0
t = np.linspace(0, 4.2, 4201)
fg = ((t % T) < 0.5 * T).astype(float)
a1.plot(t, fg * 5, color=S1, lw=1.8)
a1.annotate("", xy=(1, 6.0), xytext=(2, 6.0), arrowprops=dict(arrowstyle="<->", color=TXT, lw=0.9, shrinkA=0, shrinkB=0))
a1.text(1.5, 6.25, "T$_{FG}$ = 1 / f$_{FG}$", ha="center", va="bottom", fontsize=9.3, color=TXT)
a1.set_xlim(0, 4.2)
a1.set_ylim(-0.6, 7.6)
a1.set_yticks([0, 5])
a1.set_yticklabels(["0", "5 V"])
a1.set_xticks([])
a1.set_xlabel("time (one FG period per electrical revolution)")
a1.set_title(r"(a) Normal operation: speed feedback, rpm = f$_{FG}$ $\times$ 60 / p  (p = pole pairs; 26 for the test motor)",
              loc="left", fontsize=10, color=TXT)
style_axes(a1, grid_y=False)

# (b) fault code N = 4: four 200 ms low pulses, then 2 s high; the group repeats
seg = []  # (duration_ms, level)
for _ in range(2):
    for _ in range(4):
        seg += [(200, 0), (200, 1)]
    seg[-1] = (2000, 1)
tt, vv, now = [0], [1], 0
seg = [(300, 1)] + seg
for d, lvl in seg:
    tt += [now, now + d]
    vv += [lvl, lvl]
    now += d
tt, vv = np.array(tt[1:]) / 1000, np.array(vv[1:]) * 5
a2.plot(tt, vv, color=S2, lw=1.8)
a2.annotate("", xy=(0.3, 6.0), xytext=(0.5, 6.0), arrowprops=dict(arrowstyle="<->", color=TXT, lw=0.9, shrinkA=0, shrinkB=0))
a2.text(0.4, 6.25, "200 ms low", ha="center", va="bottom", fontsize=8.8, color=TXT)
a2.annotate("", xy=(1.7, 6.0), xytext=(3.7, 6.0), arrowprops=dict(arrowstyle="<->", color=TXT, lw=0.9, shrinkA=0, shrinkB=0))
a2.text(2.7, 6.25, "2 s high", ha="center", va="bottom", fontsize=8.8, color=TXT)
a2.text(0.3, -1.0, "N = 4 low pulses  ->  fault code 4 (locked rotor)", ha="left", va="top", fontsize=8.8, color=TXT)
a2.text(4.55, -1.0, "same group repeated", ha="center", va="top", fontsize=8.8, color=TXT2)
a2.set_xlim(0, now / 1000)
a2.set_ylim(-2.4, 7.6)
a2.set_yticks([0, 5])
a2.set_yticklabels(["0", "5 V"])
a2.set_xlabel("time (s)")
a2.set_title("(b) Fault: N low pulses of 200 ms, then 2 s high (N = fault code)", loc="left", fontsize=10, color=TXT)
style_axes(a2, grid_y=False)
fig.subplots_adjust(left=0.08, right=0.98, top=0.93, bottom=0.12)
save(fig, "ch1_fg_signal")
print("ok")
