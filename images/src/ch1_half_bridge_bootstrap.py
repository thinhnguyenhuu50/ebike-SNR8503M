"""One half-bridge leg with a bootstrap gate driver (IR2104), redrawn from the System B
testboard schematic (Schematic_testboard.pdf, phase U: U5, Q1, Q2)."""
import schemdraw
import schemdraw.elements as elm

schemdraw.use("matplotlib")
INK = "#1f2937"
NOTE = "#475569"

with schemdraw.Drawing(show=False) as d:
    d.config(unit=2.0, fontsize=10.5, font="DejaVu Sans", color=INK, lw=1.3)

    # ---- driver IC (pins listed bottom -> top) ----
    ic = elm.Ic(pins=[elm.IcPin(name="COM", pin="4", side="left"), elm.IcPin(name="$\\overline{SD}$", pin="3", side="left", anchorname="SD"),
                      elm.IcPin(name="IN", pin="2", side="left"), elm.IcPin(name="VCC", pin="1", side="left"),
                      elm.IcPin(name="LO", pin="5", side="right"), elm.IcPin(name="VS", pin="6", side="right"),
                      elm.IcPin(name="HO", pin="7", side="right"), elm.IcPin(name="VB", pin="8", side="right")],
                size=(2.6, 4.2), pinspacing=1.0, leadlen=0.6).right().at((0, 0))
    elm.Label().at((1.3, -0.35)).label("U5  IR2104", halign="center", fontsize=10.5)

    # ---- 12 V supply, decoupling, bootstrap path ----
    elm.Line().at(ic.VCC).to((-1.4, 3.6))
    elm.Line().at((-1.4, 3.6)).to((-1.4, 5.6))
    elm.Dot().at((-1.4, 5.6))
    elm.Line().at((-1.4, 5.6)).to((-1.4, 6.3))
    elm.Vdd().at((-1.4, 6.3)).label("+12 V", fontsize=10.5)
    elm.Line().at((-1.4, 5.6)).to((-2.9, 5.6))
    elm.Capacitor().at((-2.9, 5.6)).to((-2.9, 4.25)).label("C35, C37\n100 nF + 100 µF", loc="top", ofst=0.15, fontsize=9.5)
    elm.Ground().at((-2.9, 4.25))
    elm.Resistor().at((-1.4, 5.6)).to((0.8, 5.6)).label("R12 4.7 Ω", loc="top", ofst=0.1)
    elm.Diode().at((0.8, 5.6)).to((3.2, 5.6)).label("D4 UF4007", loc="top", ofst=0.1)
    elm.Line().at((3.2, 5.6)).to((6.8, 5.6))
    elm.Dot().at((4.6, 5.6))
    elm.Line().at(ic.VB).to((4.6, 3.6))
    elm.Line().at((4.6, 3.6)).to((4.6, 5.6))
    elm.Capacitor().at((6.8, 5.6)).to((6.8, 3.8)).label("C$_{BS}$: C25 + C26\n2.2 µF + 10 µF", loc="bottom", ofst=0.15, fontsize=9.5)

    # ---- logic inputs ----
    elm.Resistor().at((-1.6, 2.6)).to((-3.8, 2.6)).label("R17 470 Ω", loc="top", ofst=0.1)
    elm.Line().at(ic.IN).to((-1.6, 2.6))
    elm.Line().at((-3.8, 2.6)).to((-4.6, 2.6))
    elm.Dot(open=True).at((-4.6, 2.6)).label("U_IN\n(PA8, TIM1_CH1)", loc="left", ofst=0.15, fontsize=9.5)
    elm.Resistor().at((-1.6, 1.6)).to((-3.8, 1.6)).label("R20 470 Ω", loc="bottom", ofst=0.1)
    elm.Line().at(ic.SD).to((-1.6, 1.6))
    elm.Dot().at((-1.2, 1.6))
    elm.Resistor().at((-1.2, 1.6)).to((-1.2, -0.6)).label("R21\n100 kΩ", loc="top", ofst=0.15, fontsize=9.5)
    elm.Line().at((-1.2, -0.6)).to((-0.6, -0.6))
    elm.Line().at((-3.8, 1.6)).to((-4.6, 1.6))
    elm.Dot(open=True).at((-4.6, 1.6)).label("U_SD\n(PB13, TIM1_CH1N)", loc="left", ofst=0.15, fontsize=9.5)
    elm.Line().at(ic.COM).to((-0.6, -0.6))
    elm.Ground().at((-0.6, -0.6))

    # ---- MOSFETs ----
    XQ, YT = 11.6, 8.6                      # MOSFET drain/source column, VBAT_POWER rail
    q1 = elm.NFet().right().reverse().anchor("drain").at((XQ, 8.0)).label("Q1\nIRFB4115", loc="right", ofst=(0.25, 0), fontsize=10)
    q2 = elm.NFet().right().reverse().anchor("drain").at((XQ, 2.0)).label("Q2\nIRFB4115", loc="right", ofst=(0.25, 0), fontsize=10)
    elm.Line().at((XQ, 8.0)).to((XQ, YT))
    elm.Line().at((XQ, YT)).to((14.5, YT))
    elm.Label().at((13.0, YT + 0.35)).label("VBAT_POWER", halign="center", fontsize=10)
    elm.Line().at(q1.source).to((XQ, 3.8))
    elm.Line().at((XQ, 3.8)).to(q2.drain)
    elm.Dot().at((XQ, 3.8))
    elm.Dot().at((XQ, 5.4))
    elm.Line().at((XQ, 3.8)).to((13.3, 3.8))
    elm.Dot(open=True).at((13.3, 3.8)).label("phase U\n(P7)", loc="top", ofst=0.12, fontsize=10)
    elm.Line().at(q2.source).to((XQ, -0.6))
    elm.Line().at((XQ, -0.6)).to((15.5, -0.6))
    elm.Dot().at((14.5, -0.6))
    elm.Capacitor().at((14.5, YT)).to((14.5, -0.6)).label("C31, C32\n100 nF + 1 µF\n100 V", loc="bottom", ofst=0.15, fontsize=9.5)
    elm.Dot().at((14.5, YT))
    elm.Dot(open=True).at((15.5, -0.6)).label("current_sense\n(to 2.5 mΩ shunt)", loc="right", ofst=0.12, fontsize=9.5)

    # ---- VS: driver reference = switching node ----
    elm.Line().at(ic.VS).to((6.2, 1.6))
    elm.Line().at((6.2, 1.6)).to((6.2, 3.8))
    elm.Line().at((6.2, 3.8)).to((XQ, 3.8))
    elm.Dot().at((6.8, 3.8))

    # ---- high-side gate network: R_G with turn-off diode, R_GS ----
    yg = q1.gate[1]
    elm.Line().at(ic.HO).to((5.4, 2.6))
    elm.Line().at((5.4, 2.6)).to((5.4, yg))
    elm.Line().at((5.4, yg)).to((7.6, yg))
    elm.Dot().at((7.6, yg))
    elm.Resistor().at((7.6, yg)).to((9.4, yg)).label("R13 10 Ω", loc="bottom", ofst=0.08, fontsize=9.5)
    elm.Line().at((9.4, yg)).to(q1.gate)
    elm.Dot().at((9.4, yg))
    elm.Line().at((7.6, yg)).to((7.6, yg + 0.85))
    elm.Diode().at((9.4, yg + 0.85)).to((7.6, yg + 0.85)).label("D5 SS14", loc="top", ofst=0.08, fontsize=9.5)
    elm.Line().at((9.4, yg + 0.85)).to((9.4, yg))
    elm.Dot().at((9.9, yg))
    elm.Resistor().at((9.9, yg)).to((9.9, 5.4)).label("R16\n10 kΩ", loc="top", ofst=0.1, fontsize=9.5)
    elm.Line().at((9.9, 5.4)).to((XQ, 5.4))

    # ---- low-side gate network ----
    yl = q2.gate[1]
    elm.Line().at(ic.LO).to((5.4, 0.6))
    elm.Line().at((5.4, 0.6)).to((5.4, yl))
    elm.Line().at((5.4, yl)).to((7.6, yl))
    elm.Dot().at((7.6, yl))
    elm.Resistor().at((7.6, yl)).to((9.4, yl)).label("R22 10 Ω", loc="bottom", ofst=0.08, fontsize=9.5)
    elm.Line().at((9.4, yl)).to(q2.gate)
    elm.Dot().at((9.4, yl))
    elm.Line().at((7.6, yl)).to((7.6, yl + 0.85))
    elm.Diode().at((9.4, yl + 0.85)).to((7.6, yl + 0.85)).label("D6 SS14", loc="top", ofst=0.08, fontsize=9.5)
    elm.Line().at((9.4, yl + 0.85)).to((9.4, yl))
    elm.Dot().at((9.9, yl))
    elm.Resistor().at((9.9, yl)).to((9.9, -0.6)).label("R23\n10 kΩ", loc="top", ofst=0.1, fontsize=9.5)
    elm.Dot().at((9.9, -0.6))
    elm.Line().at((9.9, -0.6)).to((XQ, -0.6))
    elm.Dot().at((XQ, -0.6))

    d.save("../ch1_half_bridge_bootstrap.png", dpi=300, transparent=False)
    d.save("../ch1_half_bridge_bootstrap.pdf", transparent=False)
print("ok")
