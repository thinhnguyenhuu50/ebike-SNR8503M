"""Shared matplotlib helpers for the report figures (English labels)."""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Ellipse, FancyBboxPatch, FancyArrowPatch

plt.rcParams.update({
    "font.family": "DejaVu Sans",
    "font.size": 10,
    "pdf.fonttype": 42,
    "ps.fonttype": 42,
    "savefig.bbox": "tight",
    "savefig.pad_inches": 0.08,
})

INK = "#334155"
BLUE = "#1D4ED8"
BLUE_FILL = "#EFF6FF"
GREY_FILL = "#F1F5F9"

# Chart palette (data-viz reference palette, light mode, fixed slot order).
S1, S2, S3, S4 = "#257de0", "#f47230", "#00b894", "#f2a600"   # blue, orange, aqua, yellow
TXT = "#191919"        # primary ink
TXT2 = "#666666"       # secondary ink (ticks, axis titles, legend)
GRID = "#e7e7e7"       # hairline gridlines
AXIS = "#c2c2c2"       # baseline / axis


def style_axes(ax, grid_y=True, grid_x=False):
    """Recessive chart chrome: hairline solid grid, light axes, secondary ink ticks."""
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(AXIS)
        ax.spines[side].set_linewidth(0.8)
    ax.tick_params(colors=TXT2, labelsize=9, length=3, width=0.6)
    ax.xaxis.label.set_color(TXT2)
    ax.yaxis.label.set_color(TXT2)
    ax.set_axisbelow(True)
    if grid_y:
        ax.grid(axis="y", color=GRID, lw=0.6, ls="-")
    if grid_x:
        ax.grid(axis="x", color=GRID, lw=0.6, ls="-")


def save(fig, name, dpi=300):
    """Write ../<name>.png and ../<name>.pdf next to the src folder."""
    fig.savefig(f"../{name}.png", dpi=dpi)
    fig.savefig(f"../{name}.pdf")
    plt.close(fig)


def actor(ax, x, y, name, sub=None, s=1.0):
    """UML stick figure with its feet at about y - 0.55*s."""
    lw = 1.6
    ax.add_patch(Ellipse((x, y + 0.42 * s), 0.22 * s, 0.22 * s, fill=False, lw=lw, color=INK))
    ax.plot([x, x], [y + 0.31 * s, y - 0.12 * s], color=INK, lw=lw)
    ax.plot([x - 0.25 * s, x + 0.25 * s], [y + 0.18 * s, y + 0.18 * s], color=INK, lw=lw)
    ax.plot([x, x - 0.2 * s], [y - 0.12 * s, y - 0.5 * s], color=INK, lw=lw)
    ax.plot([x, x + 0.2 * s], [y - 0.12 * s, y - 0.5 * s], color=INK, lw=lw)
    ax.text(x, y - 0.68 * s, name, ha="center", va="top", fontsize=10.5, fontweight="bold", color="#0F172A")
    if sub:
        ax.text(x, y - 0.98 * s, sub, ha="center", va="top", fontsize=8.5, color=INK)


# ---------------------------------------------------------------- block-diagram helpers
def block(ax, x, y, w, h, title, body=None, fc="#F8FAFC", ec="#475569", lw=1.2, fs=9.5, bfs=8.3):
    """Rounded box with lower-left corner (x, y); bold title and optional smaller body text."""
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.0,rounding_size=0.12",
                                fc=fc, ec=ec, lw=lw))
    if body:
        ax.text(x + w / 2, y + h - 0.13, title, ha="center", va="top", fontsize=fs, fontweight="bold", color=TXT)
        ax.text(x + w / 2, y + h - 0.40, body, ha="center", va="top", fontsize=bfs, color=TXT, linespacing=1.15)
    else:
        ax.text(x + w / 2, y + h / 2, title, ha="center", va="center", fontsize=fs, fontweight="bold", color=TXT)
    return dict(l=(x, y + h / 2), r=(x + w, y + h / 2), t=(x + w / 2, y + h), b=(x + w / 2, y),
                x=x, y=y, w=w, h=h)


def arrow(ax, pts, color=INK, ls="-", lw=1.1, head=True):
    """Polyline through pts with an arrow head at the last point."""
    xs, ys = zip(*pts)
    if len(pts) > 2:
        ax.plot(xs[:-1], ys[:-1], color=color, lw=lw, ls=ls, solid_capstyle="butt")
    ax.add_patch(FancyArrowPatch(pts[-2], pts[-1], arrowstyle="-|>,head_length=5,head_width=3" if head else "-",
                                 color=color, lw=lw, ls=ls, mutation_scale=1.0, shrinkA=0, shrinkB=0))
