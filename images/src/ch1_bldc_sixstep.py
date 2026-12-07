"""Hall-sensored six-step (trapezoidal) commutation over one electrical revolution (idealised).

Angles are electrical degrees, origin at the first commutation instant. Hall edges
coincide with the commutation instants (sensors placed 30 deg after the BEMF zero
crossings), so every 60 deg sector has one valid 3-bit Hall code.
"""
import numpy as np
from common_mpl import plt, save, style_axes, S1, S2, S3, TXT, TXT2, GRID, AXIS

th = np.linspace(0, 360, 3601)[:-1]   # exclude 360 (= 0 of the next turn)


def trapezoid(theta, shift):
    """Normalised trapezoidal BEMF: +1 on [0,120), falls on [120,180), -1 on [180,300), rises on [300,360)."""
    x = (theta - shift) % 360
    return np.select([x < 120, x < 180, x < 300], [1.0, 1 - (x - 120) / 30, -1.0], -1 + (x - 300) / 30)


# Hall signals (A high on [0,180), B on [120,300), C on [240,420))
def hall(theta, start):
    return (((theta - start) % 360) < 180).astype(float)


phases = [("U", 0, S1), ("V", 120, S2), ("W", 240, S3)]
sectors = [  # (start, Hall code ABC, high-side phase, low-side phase)
    (0, "101", "U", "V"), (60, "100", "U", "W"), (120, "110", "V", "W"),
    (180, "010", "V", "U"), (240, "011", "W", "U"), (300, "001", "W", "V"),
]

fig = plt.figure(figsize=(8.6, 7.9))
gs = fig.add_gridspec(7, 1, height_ratios=[0.62, 0.5, 0.5, 0.5, 1, 1, 1], hspace=0.3)
hdr = fig.add_subplot(gs[0])
axes = [fig.add_subplot(gs[i]) for i in range(1, 7)]

for ax, (name, start, col) in zip(axes[:3], [("H$_A$", 0, S1), ("H$_B$", 120, S2), ("H$_C$", 240, S3)]):
    ax.plot(th, hall(th, start), color=col, lw=1.8, drawstyle="steps-post")
    ax.set_ylim(-0.25, 1.3)
    ax.set_yticks([0, 1])
    ax.set_ylabel(name, rotation=0, ha="right", va="center", color=TXT, fontsize=10)

for ax, (name, shift, col) in zip(axes[3:], phases):
    # ideal phase current: +1 while high side conducts, -1 while low side conducts, 0 when floating
    cur = np.zeros_like(th)
    for s0, _, hi, lo in sectors:
        m = (th >= s0) & (th < s0 + 60)
        if hi == name:
            cur[m] = 1.0
        elif lo == name:
            cur[m] = -1.0
    ax.fill_between(th, 0, 0.82 * cur, color=col, alpha=0.18, lw=0, step=None)
    ax.plot(th, 0.82 * cur, color=col, lw=1.8, label="phase current (ideal)")
    ax.plot(th, trapezoid(th, shift + 0), color=TXT2, lw=1.2, ls=(0, (4, 2)), label="back-EMF")
    # mark the floating intervals
    for s0, _, hi, lo in sectors:
        if name not in (hi, lo):
            ax.axvspan(s0, s0 + 60, color="#f1f5f9", zorder=0, lw=0)
            ax.text(s0 + 30, -1.32, "floating", ha="center", va="bottom", fontsize=7.5, color=TXT2)
    ax.set_ylim(-1.38, 1.3)
    ax.set_yticks([-1, 0, 1])
    ax.set_yticklabels(["-", "0", "+"])
    ax.set_ylabel(f"phase {name}", rotation=0, ha="right", va="center", color=TXT, fontsize=10)

for i, ax in enumerate(axes):
    style_axes(ax, grid_y=False)
    ax.set_xlim(0, 360)
    for s0, *_ in sectors:
        ax.axvline(s0, color=GRID, lw=0.8, zorder=0)
    if i < 5:
        ax.tick_params(labelbottom=False)
axes[-1].set_xticks(range(0, 361, 60))
axes[-1].set_xlabel("electrical angle (degrees)")

# sector header: number, Hall code, conducting pair
hdr.set_xlim(0, 360)
hdr.set_ylim(0, 1)
hdr.axis("off")
for s0, code, hi, lo in sectors:
    hdr.text(s0 + 30, 0.98, f"sector {s0 // 60 + 1}", ha="center", va="top", fontsize=8.5, color=TXT2)
    hdr.text(s0 + 30, 0.6, f"H$_A$H$_B$H$_C$ = {code}", ha="center", va="top", fontsize=8.8, color=TXT)
    hdr.text(s0 + 30, 0.25, f"{hi}+  {lo}-", ha="center", va="top", fontsize=8.8, color=TXT, fontweight="bold")
    if s0:
        hdr.axvline(s0, color=GRID, lw=0.8)

h1, l1 = axes[3].get_legend_handles_labels()
fig.legend([h1[1]], ["back-EMF (trapezoidal, phase-to-neutral)"], loc="lower left", bbox_to_anchor=(0.12, 0.0),
           frameon=False, fontsize=8.8, labelcolor=TXT2)
fig.text(0.56, 0.012, "coloured block = ideal phase current (+ into the phase, - out of it)", fontsize=8.8,
         color=TXT2, ha="left", va="bottom")
fig.subplots_adjust(left=0.11, right=0.98, top=0.97, bottom=0.1)
save(fig, "ch1_bldc_sixstep")
print("ok")
