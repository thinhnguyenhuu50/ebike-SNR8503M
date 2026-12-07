"""System A: small interface testboard plugged into header P11 of the STM32F407 board.

Component values follow docs/PINOUT.md (sections 4.1, 4.2, 4.4). If the fitted board
differs, change the values below and re-run this script.
"""
import schemdraw
import schemdraw.elements as elm

R_PD, R_B1, R_C1, R_B2, R_C2, R_OUT = "10 kΩ", "4.7 kΩ", "10 kΩ", "10 kΩ", "4.7 kΩ", "100 Ω"
R_FG_TOP, R_FG_BOT = "47 kΩ", "100 kΩ"
R_TH_TOP, R_TH_BOT, C_TH = "10 kΩ", "15 kΩ", "100 nF"

schemdraw.use("matplotlib")
INK = "#1f2937"
NOTE = "#475569"
XL, XR = 0.0, 14.0          # P11 terminals (left) and SNR8503M / throttle terminals (right)

with schemdraw.Drawing(show=False) as d:
    d.config(unit=2.0, fontsize=10.5, font="DejaVu Sans", color=INK, lw=1.3)

    # ======================= (1) PWM output: 2 x 2N3904, non-inverting, fail-safe low =======================
    y = 9.0
    elm.Label().at((XL - 0.3, y + 3.35)).label("(1) Speed command PWM: 3.3 V -> 5 V, non-inverting, fail-safe low",
                                             halign="left", fontsize=11)
    elm.Dot(open=True).at((XL, y)).label("P11-6  PC6\nTIM3_CH1, 3.3 V, 5 kHz", loc="left", ofst=0.15, fontsize=9.5)
    elm.Line().at((XL, y)).to((1.4, y))
    elm.Dot().at((1.4, y))
    elm.Resistor().at((1.4, y)).to((1.4, y - 2.0)).label(f"R1 {R_PD}\npull-down", loc="bottom", ofst=0.12, fontsize=9.5)
    elm.Ground().at((1.4, y - 2.0))
    elm.Resistor().at((1.4, y)).to((3.6, y)).label(f"R2 {R_B1}", loc="top", ofst=0.08, fontsize=9.5)
    q1 = elm.BjtNpn().right().anchor("base").at((3.6, y)).label("Q1\n2N3904", loc="right", ofst=(0.1, -0.2), fontsize=9.5)
    elm.Line().at(q1.emitter).to((q1.emitter[0], y - 2.0))
    elm.Ground().at((q1.emitter[0], y - 2.0))
    xb = q1.collector[0]
    elm.Line().at(q1.collector).to((xb, y + 0.9))
    elm.Dot().at((xb, y + 0.9))
    elm.Resistor().at((xb, y + 0.9)).to((xb, y + 2.3)).label(f"R3 {R_C1}", loc="bottom", ofst=0.12, fontsize=9.5)
    elm.Vdd().at((xb, y + 2.3)).label("+5 V", fontsize=9.5)
    elm.Line().at((xb, y + 0.9)).to((6.2, y + 0.9))
    elm.Resistor().at((6.2, y + 0.9)).to((8.2, y + 0.9)).label(f"R4 {R_B2}", loc="top", ofst=0.08, fontsize=9.5)
    elm.Line().at((8.2, y + 0.9)).to((8.2, y))
    q2 = elm.BjtNpn().right().anchor("base").at((8.2, y)).label("Q2\n2N3904", loc="right", ofst=(0.1, -0.2), fontsize=9.5)
    elm.Line().at(q2.emitter).to((q2.emitter[0], y - 2.0))
    elm.Ground().at((q2.emitter[0], y - 2.0))
    xc = q2.collector[0]
    elm.Line().at(q2.collector).to((xc, y + 0.9))
    elm.Dot().at((xc, y + 0.9))
    elm.Resistor().at((xc, y + 0.9)).to((xc, y + 2.3)).label(f"R5 {R_C2}", loc="bottom", ofst=0.12, fontsize=9.5)
    elm.Vdd().at((xc, y + 2.3)).label("+5 V", fontsize=9.5)
    elm.Line().at((xc, y + 0.9)).to((11.4, y + 0.9))
    elm.Resistor().at((11.4, y + 0.9)).to((13.2, y + 0.9)).label(f"R6 {R_OUT}", loc="top", ofst=0.08, fontsize=9.5)
    elm.Line().at((13.2, y + 0.9)).to((XR, y + 0.9))
    elm.Dot(open=True).at((XR, y + 0.9)).label("SNR8503M pin 8\nVSP/PWM, 0 / 5 V", loc="right", ofst=0.15, fontsize=9.5)
    elm.Label().at((9.7, y - 1.0)).label("PC6 high: Q1 on, Q2 off -> pin 8 = 5 V\nPC6 low or floating: Q1 off, Q2 on -> pin 8 ≈ 0 V\n+5 V = P11-9",
                                          halign="left", fontsize=9, color=NOTE)

    # ======================= (2) FG input: 5 V -> 3.4 V divider =======================
    y = 3.2
    elm.Label().at((XL - 0.3, y + 1.35)).label("(2) FG speed / fault input: 5 V -> 3.4 V", halign="left", fontsize=11)
    elm.Dot(open=True).at((XR, y)).label("SNR8503M pin 9\nFG, 0 / 5 V", loc="right", ofst=0.15, fontsize=9.5)
    elm.Resistor().at((XR, y)).to((9.0, y)).label(f"R7 {R_FG_TOP}", loc="bottom", ofst=0.08, fontsize=9.5)
    elm.Line().at((9.0, y)).to((XL, y))
    elm.Dot().at((7.0, y))
    elm.Resistor().at((7.0, y)).to((7.0, y - 1.9)).label(f"R8 {R_FG_BOT}", loc="bottom", ofst=0.12, fontsize=9.5)
    elm.Ground().at((7.0, y - 1.9))
    elm.Dot(open=True).at((XL, y)).label("P11-8  PC7\nEXTI7, 0 / 3.4 V", loc="left", ofst=0.15, fontsize=9.5)
    elm.Label().at((3.4, y - 1.05)).label("5 V × 100 / (47 + 100) = 3.40 V", halign="center", fontsize=9, color=NOTE)

    # ======================= (3) external throttle: divider 0.6 + filter =======================
    y = -1.6
    elm.Label().at((XL - 0.3, y + 1.35)).label("(3) External Hall throttle: 0.8-4.2 V -> 0.48-2.52 V", halign="left", fontsize=11)
    elm.Dot(open=True).at((XR, y)).label("throttle signal\n(green)", loc="right", ofst=0.15, fontsize=9.5)
    elm.Resistor().at((XR, y)).to((10.6, y)).label(f"R9 {R_TH_TOP}", loc="bottom", ofst=0.08, fontsize=9.5)
    elm.Line().at((10.6, y)).to((XL, y))
    elm.Dot().at((9.0, y))
    elm.Resistor().at((9.0, y)).to((9.0, y - 1.9)).label(f"R10 {R_TH_BOT}", loc="bottom", ofst=0.12, fontsize=9.5)
    elm.Ground().at((9.0, y - 1.9))
    elm.Dot().at((7.0, y))
    elm.Capacitor().at((7.0, y)).to((7.0, y - 1.9)).label(f"C1 {C_TH}", loc="top", ofst=0.12, fontsize=9.5)
    elm.Ground().at((7.0, y - 1.9))
    elm.Dot(open=True).at((XL, y)).label("P11-5  PC3\nADC1_IN13", loc="left", ofst=0.15, fontsize=9.5)
    elm.Label().at((3.4, y - 1.05)).label("V$_{PC3}$ = 0.6 × V$_{throttle}$", halign="center", fontsize=9, color=NOTE)

    # supply and ground of the throttle and the module
    y = -5.0
    elm.Dot(open=True).at((XL, y)).label("P11-9  +5 V", loc="left", ofst=0.15, fontsize=9.5)
    elm.Line().at((XL, y)).to((XR, y))
    elm.Dot(open=True).at((XR, y)).label("throttle supply (red)", loc="right", ofst=0.15, fontsize=9.5)
    y = -6.2
    elm.Dot(open=True).at((XL, y)).label("P11-10  GND", loc="left", ofst=0.15, fontsize=9.5)
    elm.Line().at((XL, y)).to((XR, y))
    elm.Dot(open=True).at((XR, y)).label("throttle GND (black),\nSNR8503M pin 6 GND", loc="right", ofst=0.15, fontsize=9.5)
    elm.Label().at((7.0, -7.0)).label("All ground symbols are this common signal ground (one short wire to the module control port).",
                                      halign="center", fontsize=9, color=NOTE)

    d.save("../ch2_p11_testboard_schematic.png", dpi=300, transparent=False)
    d.save("../ch2_p11_testboard_schematic.pdf", transparent=False)
print("ok")
