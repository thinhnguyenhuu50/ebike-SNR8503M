"""Three-phase MOSFET inverter (six switches) driving a star-connected BLDC motor."""
import schemdraw
import schemdraw.elements as elm

schemdraw.use("matplotlib")
INK = "#1f2937"
TOP, BOT = 7.0, 0.0          # DC+ rail and negative rail of the bridge
LEGS = [("U", 5.6, "Q1", "Q2"), ("V", 9.6, "Q3", "Q4"), ("W", 13.6, "Q5", "Q6")]

with schemdraw.Drawing(show=False) as d:
    d.config(unit=2.0, fontsize=11, font="DejaVu Sans", color=INK, lw=1.3)

    # ---- supply, bus capacitor, shunt ----
    elm.Line().at((0, BOT)).to((0, 2.3))
    elm.BatteryCell().at((0, 4.7)).to((0, 2.3)).label("V$_{DC}$\n(battery)", loc="bottom", ofst=0.35)
    elm.Line().at((0, 4.7)).to((0, TOP))
    elm.Line().at((0, TOP)).to((LEGS[-1][1], TOP))
    elm.Dot().at((2.6, TOP))
    elm.Capacitor().at((2.6, TOP)).to((2.6, BOT)).label("C$_{bus}$", loc="bottom", ofst=0.25)
    elm.Dot().at((2.6, BOT))
    elm.Line().at((0, BOT)).to((2.6, BOT))
    elm.Resistor().at((2.6, BOT)).to((4.4, BOT)).label("R$_{shunt}$", loc="bottom", ofst=0.2)
    elm.Line().at((4.4, BOT)).to((LEGS[-1][1], BOT))
    elm.Ground().at((0, BOT))
    elm.Label().at((7.6, TOP + 0.45)).label("DC+", halign="center")

    for ph, x, qh, ql in LEGS:
        elm.Dot().at((x, TOP))
        elm.Line().at((x, TOP)).to((x, 6.2))
        hi = elm.NFet().right().reverse().anchor("drain").at((x, 6.2)).label(qh, loc="right", ofst=(0.25, 0))
        elm.Line().at(hi.source).to((x, 3.9))
        elm.Dot().at((x, 3.9))
        elm.Line().at((x, 3.9)).to((x, 2.95))
        lo = elm.NFet().right().reverse().anchor("drain").at((x, 2.95)).label(ql, loc="right", ofst=(0.25, 0))
        elm.Line().at(lo.source).to((x, BOT))
        elm.Dot().at((x, BOT))
        # body diodes
        for q in (hi, lo):
            dx = x + 0.75
            elm.Line().at(q.drain).to((dx, q.drain[1]))
            elm.Diode().at((dx, q.source[1])).to((dx, q.drain[1]))
            elm.Line().at(q.source).to((dx, q.source[1]))
        # gate labels
        elm.Line().at(hi.gate).to((hi.gate[0] - 0.35, hi.gate[1])).label(f"G$_{{{ph}H}}$", loc="left", ofst=0.08)
        elm.Line().at(lo.gate).to((lo.gate[0] - 0.35, lo.gate[1])).label(f"G$_{{{ph}L}}$", loc="left", ofst=0.08)
        # phase output to a net label
        elm.Line().at((x, 3.9)).to((x + 1.45, 3.9))
        elm.Dot(open=True).at((x + 1.45, 3.9)).label(ph, loc="right", ofst=0.1)

    # ---- motor: star-connected windings, each R + L + back-EMF ----
    mx = 17.2
    ys = {"U": 5.6, "V": 3.9, "W": 2.2}
    for ph, y in ys.items():
        elm.Dot(open=True).at((mx, y)).label(ph, loc="left", ofst=0.1)
        elm.Resistor().at((mx, y)).to((mx + 1.6, y)).label("R", loc="top", ofst=0.05)
        elm.Inductor2(loops=3).at((mx + 1.6, y)).to((mx + 3.2, y)).label("L", loc="top", ofst=0.05)
        # plain source circle with explicit + / - marks (SourceV draws "-" as a bar when horizontal)
        elm.Source().right().at((mx + 3.2, y)).length(1.8).label(f"e$_{ph}$", loc="top", ofst=0.05)
        elm.Label().at((mx + 4.1 - 0.2, y)).label("+", fontsize=13, halign="center", valign="center")
        elm.Label().at((mx + 4.1 + 0.2, y)).label("−", fontsize=13, halign="center", valign="center")
    elm.Line().at((mx + 5.0, ys["U"])).to((mx + 5.0, ys["W"]))
    elm.Dot().at((mx + 5.0, ys["V"])).label("N", loc="right", ofst=0.12)
    x0, y0, x1, y1 = mx - 0.55, ys["W"] - 0.95, mx + 5.75, ys["U"] + 0.95
    for a, b in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))):
        elm.Line().at(a).to(b).linestyle("--").color("#64748b").linewidth(1.0)
    elm.Label().at((mx + 2.6, ys["W"] - 1.35)).label("BLDC motor (star connected)", halign="center",
                                                    color="#475569", fontsize=10)

    d.save("../ch1_three_phase_inverter.png", dpi=300, transparent=False)
    d.save("../ch1_three_phase_inverter.pdf", transparent=False)
print("ok")
