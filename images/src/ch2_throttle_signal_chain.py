"""Throttle signal chain of System A, from the rider input to the SNR8503M speed input.
(App/Control/control.c, App/Control/speed_cal.c, App/Throttle/*)"""
from common_mpl import plt, save, block, arrow, TXT, TXT2, INK

BLUE_E, BLUE_F = "#1D4ED8", "#DBEAFE"
GRN_E, GRN_F = "#15803D", "#ECFDF5"
ORG_E, ORG_F = "#C2410C", "#FED7AA"
RED_E, RED_F = "#B91C1C", "#FEE2E2"

fig, ax = plt.subplots(figsize=(11.6, 5.3))
ax.set_xlim(0, 11.6)
ax.set_ylim(-0.95, 4.95)
ax.set_aspect("equal")
ax.axis("off")
fig.subplots_adjust(left=0, right=1, top=1, bottom=0)

# ---- row 1: input processing ----
pot = block(ax, 0.1, 3.45, 2.1, 0.95, "Potentiometer VR1", "PC1, ADC1_IN11\n150-3950 counts = 0-100 %", GRN_F, GRN_E)
thr = block(ax, 0.1, 2.3, 2.1, 1.0, "Hall throttle", "PC3, ADC1_IN13, divider 0.6\n1.1-3.9 V = 0-100 %\n< 0.4 V or > 4.7 V: THR fault",
            GRN_F, GRN_E)
src = block(ax, 2.6, 2.95, 1.2, 0.85, "Source", "POT (default)\nor EXT")
db = block(ax, 4.2, 2.95, 1.3, 0.85, "Deadband", "3 %, then\nrescaled")
arm = block(ax, 5.9, 2.95, 1.3, 0.85, "Arming", "needs 0 for\n200 ms")
cap = block(ax, 7.6, 2.95, 1.55, 0.85, "Speed cap (×)", "duty for max speed\n(calibration table)", BLUE_F, BLUE_E)
gov = block(ax, 9.55, 2.95, 1.5, 0.85, "Governor (min)", "lowers the output if\nFG speed > limit", BLUE_F, BLUE_E)
mx = block(ax, 7.6, 4.2, 3.45, 0.6, "Max speed 10-26 km/h", "LCD, web, console; EEPROM", "#F1F5F9", "#64748B", fs=9, bfs=8)

arrow(ax, [pot["r"], (2.4, pot["r"][1]), (2.4, 3.5), (src["l"][0], 3.5)])
arrow(ax, [thr["r"], (2.4, thr["r"][1]), (2.4, 3.25), (src["l"][0], 3.25)])
arrow(ax, [src["r"], db["l"]])
arrow(ax, [db["r"], arm["l"]])
arrow(ax, [arm["r"], cap["l"]])
arrow(ax, [cap["r"], gov["l"]])
arrow(ax, [(8.4, 4.2), (8.4, cap["t"][1])], ls="--")
arrow(ax, [(10.3, 4.2), (10.3, gov["t"][1])], ls="--")

# ---- row 2: output stage ----
ramp = block(ax, 0.6, 0.55, 1.5, 0.9, "Ramp", "+50 %/s up\n-250 %/s down")
dmap = block(ax, 2.5, 0.55, 1.65, 0.9, "Duty map", "0 if out < 0.5 %,\nelse 10 % + 0.9 × out")
tim = block(ax, 4.55, 0.55, 1.55, 0.9, "TIM3_CH1", "PC6, 5 kHz, 3.3 V", BLUE_F, BLUE_E)
lvl = block(ax, 6.5, 0.55, 1.55, 0.9, "2 x 2N3904", "3.3 V -> 5 V\n(P11 testboard)", GRN_F, GRN_E)
snr = block(ax, 8.45, 0.55, 1.6, 0.9, "SNR8503M", "pin 8 VSP/PWM\nopen loop, 16 kHz", ORG_F, ORG_E)
mot = block(ax, 10.45, 0.55, 1.05, 0.9, "Hub\nmotor", None, "#FFEDD5", ORG_E)

arrow(ax, [(9.85, gov["b"][1]), (9.85, 2.12), (ramp["t"][0], 2.12), ramp["t"]])
arrow(ax, [ramp["r"], dmap["l"]])
arrow(ax, [dmap["r"], tim["l"]])
arrow(ax, [tim["r"], lvl["l"]])
arrow(ax, [lvl["r"], snr["l"]])
arrow(ax, [snr["r"], mot["l"]], color=ORG_E, lw=1.8)
arrow(ax, [(10.0, snr["t"][1]), (10.0, gov["b"][1])], ls="--")
ax.text(10.08, 2.3, "FG speed\n(pin 9 -> PC7)", fontsize=8, color=TXT2, ha="left", va="center")
ax.text(5.0, 2.2, "out = target after the limits (0-100 %)", fontsize=8, color=TXT2, ha="center", va="bottom")

# ---- protective path ----
kill = block(ax, 1.5, -0.85, 5.2, 0.62, "Brake (PD2, EXTI2) or cutting fault",
             "ramp bypassed: output = 0 at once; PWM pin forced low", RED_F, RED_E, fs=9, bfs=8)
arrow(ax, [(ramp["b"][0], kill["t"][1]), ramp["b"]], color=RED_E, ls="--")
arrow(ax, [(tim["b"][0], kill["t"][1]), tim["b"]], color=RED_E, ls="--")
ax.text(7.0, -0.55, "Example (firmware integer maths): max 15 km/h -> cap 68.8 %;\n"
        "throttle 60 % after deadband -> target 41.2 % -> duty 47.0 %",
        fontsize=8.3, color=TXT2, ha="left", va="center")

save(fig, "ch2_throttle_signal_chain")
print("ok")
