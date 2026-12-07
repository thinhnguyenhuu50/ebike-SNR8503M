"""Use case diagram of System A (UML style, drawn by hand)."""
from common_mpl import plt, Ellipse, FancyBboxPatch, FancyArrowPatch, actor, save, INK, BLUE, BLUE_FILL, GREY_FILL

fig, ax = plt.subplots(figsize=(15.0, 9.0))
ax.set_xlim(0, 17.6)
ax.set_ylim(0.3, 10.45)
ax.set_aspect("equal")
ax.axis("off")

# ---------------------------------------------------------------- boundary
ax.add_patch(FancyBboxPatch((2.75, 0.55), 12.15, 9.6, boxstyle="round,pad=0.02,rounding_size=0.15",
                            fill=False, lw=1.8, ec=BLUE))
ax.text(8.8, 9.85, "System A - e-bike throttle controller prototype", ha="center", va="center",
        fontsize=12.5, fontweight="bold", color="#0F172A")

W, H = 3.0, 0.92  # ellipse size
uc = {
    # column A - operator / developer
    "UC1": (5.0, 8.9, "UC1  Adjust motor speed\nwith the throttle", True),
    "UC2": (4.6, 7.55, "UC2  Select throttle source\n(potentiometer / external)", True),
    "UC3": (4.4, 6.2, "UC3  Cut motor power\nwith the brake", True),
    "UC5": (4.6, 4.85, "UC5  View status on the\nLCD dashboard", True),
    "UC4": (5.0, 3.5, "UC4  Set maximum speed\non the LCD", True),
    "UC8": (4.6, 2.25, "UC8  Calibrate wheel and\nspeed table", True),
    # column B - included / extending behaviour
    "I1": (9.85, 7.95, "Arm the output only\nafter throttle release", False),
    "I2": (8.65, 6.6, "Limit speed to the\nset maximum", False),
    "E1": (8.75, 4.85, "Detect and report faults\n(incl. SNR8503M FG codes)", False),
    "I3": (8.75, 2.6, "Save setting in EEPROM\n(A/B records + CRC)", False),
    # column C - web user / module
    "I4": (12.95, 8.9, "Send PWM speed command\nto the module", False),
    "UC6": (12.95, 4.85, "UC6  View telemetry and\nlog on the web page", True),
    "UC9": (12.95, 3.5, "UC9  Set maximum speed\non the web page", True),
    "UC7": (12.95, 1.25, "UC7  Run console commands\n(RS232 or web console)", True),
}
for key, (x, y, label, main) in uc.items():
    ax.add_patch(Ellipse((x, y), W, H, fc=BLUE_FILL if main else GREY_FILL,
                         ec=BLUE if main else "#64748B", lw=1.3))
    ax.text(x, y, label, ha="center", va="center", fontsize=9.2, color="#0F172A")


def edge_point(key, toward):
    """Point on the ellipse border of use case `key` in the direction of `toward`."""
    import math
    x, y = uc[key][0], uc[key][1]
    dx, dy = toward[0] - x, toward[1] - y
    a, b = W / 2, H / 2
    t = 1.0 / math.sqrt((dx / a) ** 2 + (dy / b) ** 2)
    return x + dx * t, y + dy * t


def assoc(p, key, label=None, label_pos=0.5, dy=0.12, tip=True, dx=0.0, ha="center"):
    """Actor association, attached to the west/east tip of the ellipse
    (or to the border point facing the actor when tip=False)."""
    x, y = uc[key][0], uc[key][1]
    if tip:
        q = (x - W / 2, y) if p[0] < x else (x + W / 2, y)
    else:
        q = edge_point(key, p)
    ax.plot([p[0], q[0]], [p[1], q[1]], color=INK, lw=1.1)
    if label:
        lx = p[0] + (q[0] - p[0]) * label_pos
        ly = p[1] + (q[1] - p[1]) * label_pos
        ax.text(lx + dx, ly + dy, label, fontsize=8.5, color=INK, ha=ha, va="bottom", style="italic")


def dep(src, dst, text):
    """Dashed dependency arrow (<<include>> / <<extend>>) between two use cases."""
    p = edge_point(src, uc[dst][:2])
    q = edge_point(dst, uc[src][:2])
    ax.add_patch(FancyArrowPatch(p, q, arrowstyle="->,head_length=6,head_width=3.5", lw=1.1,
                                 ls=(0, (4, 3)), color=INK, mutation_scale=1.0))
    mx, my = (p[0] + q[0]) / 2, (p[1] + q[1]) / 2
    ax.text(mx, my + 0.08, text, fontsize=8.3, color=INK, ha="center", va="bottom",
            bbox=dict(fc="white", ec="none", pad=0.4))


# ---------------------------------------------------------------- actors
op = (1.25, 6.2)
dev = (1.25, 1.5)
web = (16.3, 3.3)
snr = (16.3, 8.4)
actor(ax, *op, "Operator", "(rider / tester)")
actor(ax, *dev, "Developer", "(PC + RS232)")
actor(ax, *web, "Web user", "(phone / laptop)")
actor(ax, *snr, "SNR8503M", "(secondary actor)")

hand_l = lambda a: (a[0] + 0.32, a[1] + 0.05)
hand_r = lambda a: (a[0] - 0.32, a[1] + 0.05)
for k in ("UC1", "UC2", "UC3", "UC5", "UC4"):
    assoc(hand_l(op), k)
assoc(hand_l(dev), "UC8")
assoc(hand_l(dev), "UC7")
for k in ("UC6", "UC9", "UC7"):
    assoc(hand_r(web), k)
assoc(hand_r(snr), "I4")
assoc(hand_r(snr), "E1", "FG speed / fault code", label_pos=0.42, dy=-0.05, tip=False, dx=-0.25, ha="right")

# ---------------------------------------------------------------- dependencies
dep("UC1", "I1", "<<include>>")
dep("UC1", "I2", "<<include>>")
dep("UC1", "I4", "<<include>>")
dep("UC4", "I3", "<<include>>")
dep("UC9", "I3", "<<include>>")
dep("E1", "UC5", "<<extend>>")
dep("E1", "UC6", "<<extend>>")

save(fig, "ch2_usecase_systemA")
print("ok")
