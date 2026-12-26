"""Pond oxygen sensor board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
import boardkit
from boardkit import Board, run
# The converter and the RS485 chip are fed through transistors, which KiCad's check does not
# take for a supply. Their inputs are therefore marked as ordinary pins. The library is read once, so this stays inside this board.
for lib, part, number in (("Regulator_Switching", "MT3608", "5"), ("Interface_UART", "SP3485EN", "8")):
    boardkit.symbol(lib + ":" + part)
    for s in boardkit.kids(boardkit._libs[lib], "symbol"):
        # Some symbols take their pins from another one
        own = next(i for i in boardkit.kids(boardkit._libs[lib], "symbol") if boardkit.bare(i[1]) == part)
        if boardkit.bare(s[1]) not in (part, *(boardkit.bare(e[1]) for e in boardkit.kids(own, "extends"))): continue
        for unit in boardkit.kids(s, "symbol"):
            for pin in boardkit.kids(unit, "pin"):
                if boardkit.bare(boardkit.kids(pin, "number")[0][1]) == number: pin[1] = "passive"
# The whole tray, but for the corner where the wires come up
b = Board("pond_oxygen", "Pond oxygen sensor board", version="0.1", date="2026-12-26",
          outline=[(-33, -20, 4.5), (34, -20, 4.5), (34, 20, 4.5), (-17.9, 20), (-17.9, 9.8, 0), (-33, 9.8)],
          texts=[(t, x, 0.2, dict(size=0.9)) for t, x in (("15V", -20.15), ("A", -23.65), ("B", -27.15), ("G", -30.65))],
          notes=["Pins as in pond_oxygen.ino: D6 HIGH = probe on, D7 data to U5, D0 data from U5.",
                 "While D7 is LOW, U5 lets go of D0 and drives the line. While D7 is HIGH, U5 listens.",
                 "15 V is set by R7 and R8: 0.6 V x (1 + 240k / 10k). Nothing to adjust."])
# The radio boards' pins keep clear of the tray's steel screw heads at (31, 15.5) and (31, -15.5): don't move them outward
b.core(xiao=(19.4, 9.6), wio=(19.4, -9.0), rot=-90, d0="BUS_RX", d6="PROBE_ON", d7="BUS_TX")
b.battery(plug=(-15.3, 14.0), fet=(13.0, 10.4), res=(13.2, 6.4))
b.solar(panel=(-7.8, 13.9), switch=(0.6, 13.9), zener=(15.8, -7.6), schottky=(19.4, -7.6), zener_rot=90, schottky_rot=90)
b.radio_caps(c10u=(27.6, -5.0), c100n=(23.7, -9.2), rot10=90)

S = "Switches the battery to the step-up converter"
b.add("Q2", "Transistor_BJT:SS8550", "Package_TO_SOT_SMD:SOT-23", "SS8550", {1: "Q2_B", 2: "BAT+", 3: "BOOST_PWR"}, (3.0, 4.6), 180, "SS8550", "PNP transistor, SOT-23, pins 1 B, 2 E, 3 C", S)
b.res("R2", "10k", {1: "BAT+", 2: "Q2_B"}, (7.0, 7.4), 90, block=S)
b.res("R3", "470", {1: "Q2_B", 2: "Q3_C"}, (7.0, 2.6), 90, block=S)
b.add("Q3", "Transistor_BJT:BC847", "Package_TO_SOT_SMD:SOT-23", "BC847", {1: "Q3_B", 2: "GND", 3: "Q3_C"}, (3.0, -1.0), 180, "BC847B", "NPN transistor, SOT-23, pins 1 B, 2 E, 3 C", S)
b.res("R4", "10k", {1: "PROBE_ON", 2: "Q3_B"}, (7.0, -2.2), 90, block=S)
b.res("R5", "100k", {1: "Q3_B", 2: "GND"}, (3.0, -4.8), 0, block=S)

U = "Step-up converter, 15 V"
b.cap("C3", "22uF", {1: "BOOST_PWR", 2: "GND"}, (-1.2, 7.1), 0, "1206", "X5R 10 V", U)
b.add("L1", "Device:L", "Inductor_SMD:L_Changjiang_FNR6028S", "22uH", {1: "BOOST_PWR", 2: "SW_PWR"}, (-4.6, 2.2), 180, "FNR6028S220MT", "Inductor 22 uH, at least 1 A, 6 x 6 mm", U)
b.add("U3", "Regulator_Switching:MT3608", "Package_TO_SOT_SMD:SOT-23-6", "MT3608", {1: "SW_PWR", 2: "GND", 3: "FB", 4: "BOOST_PWR", 5: "BOOST_PWR", 6: None}, (-4.6, -4.6), 0, "MT3608", "Step-up converter, SOT-23-6", U)
b.add("D3", "Diode:SS14", "Diode_SMD:D_SMA", "SS14", {1: "V15_PWR", 2: "SW_PWR"}, (-12.6, 1.6), 0, "SS14", "Schottky diode 40 V 1 A, SMA", U)
b.cap("C4", "10uF", {1: "V15_PWR", 2: "GND"}, (-12.6, -2.4), 0, "1206", "X5R 35 V", U)
b.cap("C5", "10uF", {1: "V15_PWR", 2: "GND"}, (-12.6, -5.4), 0, "1206", "X5R 35 V", U)
b.res("R7", "240k", {1: "V15_PWR", 2: "FB"}, (-9.6, -8.6), 0, block=U)
b.res("R8", "10k", {1: "FB", 2: "GND"}, (-4.6, -8.6), 0, block=U)

P = "Probe: terminals 15V, A, B and G"
b.add("F1", "Device:Polyfuse", "Fuse:Fuse_BelFuse_0ZRE0005FF_L8.3mm_W3.8mm", "50mA 60V", {1: "V15_PWR", 2: "PROBE_PWR"}, (-24.6, -9.6), 180, "RXEF005", "Resettable fuse, 50 mA hold, 60 V, pins 5.1 mm apart", P)
b.add("D4", "Diode:SMAJ16A", "Diode_SMD:D_SMA", "SMAJ16A", {1: "PROBE_PWR", 2: "GND"}, (-20.6, -3.9), 90, "SMAJ16A", "Surge diode 16 V, one way, SMA", P, ref_at=(-4.0, 0))
# Its wire holes face the opening in the tray where the cable's cores come up
b.add("J4", "Connector:Screw_Terminal_01x04", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-4-3.5-H_1x04_P3.50mm_Horizontal", "PROBE", {1: "PROBE_PWR", 2: "BUS_A", 3: "BUS_B", 4: "GND"},
      (-20.15, 4.25), 180, "Phoenix PT 1,5/ 4-3,5-H or the same size", "Screw terminal block, 4 ways, 3.5 mm apart", P)

R = "RS485 at 3.3 V"
b.add("D5", "Diode:SM712_SOT23", "Package_TO_SOT_SMD:SOT-23", "SM712", {1: "BUS_A", 2: "BUS_B", 3: "GND"}, (-17.8, -11.0), 90, "SM712", "Surge diodes for RS485, SOT-23", R)
b.res("R9", "680", {1: "RS_PWR", 2: "BUS_A"}, (-17.4, -15.0), 0, block=R)
b.res("R10", "680", {1: "BUS_B", 2: "GND"}, (-17.4, -17.8), 0, block=R)
b.add("U5", "Interface_UART:SP3485EN", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", "SP3485EN", {1: "BUS_RX", 2: "RS_DIR", 3: "RS_DIR", 4: "GND", 5: "GND", 6: "BUS_A", 7: "BUS_B", 8: "RS_PWR"}, (-9.8, -14.6), 180, "SP3485EN-L/TR", "RS485 chip for 3.3 V, SOIC-8", R)
b.add("Q5", "Transistor_BJT:BC847", "Package_TO_SOT_SMD:SOT-23", "BC847", {1: "Q5_B", 2: "GND", 3: "RS_DIR"}, (-3.4, -13.0), 180, "BC847B", "NPN transistor, SOT-23. Turns the line round while D7 sends", R)
b.res("R11", "47k", {1: "BUS_TX", 2: "Q5_B"}, (1.4, -11.2), 0, block=R)
b.res("R13", "10k", {1: "RS_PWR", 2: "BUS_RX"}, (3.4, -14.8), 0, block=R)
b.res("R12", "1k", {1: "RS_PWR", 2: "RS_DIR"}, (-3.4, -16.4), 180, block=R)
b.cap("C6", "100nF", {1: "RS_PWR", 2: "GND"}, (-3.4, -18.4), 0, block=R)
b.add("Q4", "Transistor_FET:AO3401A", "Package_TO_SOT_SMD:SOT-23", "AO3401A", {1: "Q3_C", 2: "+3V3", 3: "RS_PWR"}, (3.2, -8.4), 180, "AO3401A", "P-channel MOSFET, SOT-23, switches the RS485 chip on with the probe", R)
b.cap("C7", "1uF", {1: "RS_PWR", 2: "GND"}, (2.4, -18.4), 0, "0805", "X7R 16 V", R)
run(b)
