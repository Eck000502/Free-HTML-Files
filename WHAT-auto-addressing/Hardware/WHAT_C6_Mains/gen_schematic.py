#!/usr/bin/env python3
"""WHAT_C6_Mains generator - modular C6 socket board. Edit this, not the .kicad_sch."""
"""Generate the WHAT C6 Remote conversion schematic (.kicad_sch, KiCad 8).

Rev 0.3: readability pass. Local clusters (power chain, all 7 input
channels, all 7 FET channels, NeoPixel feed) are drawn with real wires;
global labels remain only for rails and cross-sheet fan-out (module,
74AHCT245, buttons, USB, headers). The generator self-checks: it rebuilds
connectivity from the emitted wires/labels/junctions and asserts it
matches the intended netlist exactly before writing the file.
"""
import uuid, json, os
from collections import defaultdict

OUT_DIR = os.path.dirname(os.path.abspath(__file__))
import sys
PROJ = os.path.basename(OUT_DIR)
TITLE = PROJ.replace("_"," ")
SCH = os.path.join(OUT_DIR, PROJ + ".kicad_sch")
PRO = os.path.join(OUT_DIR, PROJ + ".kicad_pro")

def U():
    return str(uuid.uuid4())

def esc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')

FONT = '(effects (font (size 1.27 1.27)))'

# ---------------------------------------------------------------- symbols
def box_symbol(name, ref, pins, half_w=7.62, pin_len=2.54):
    nL = sum(1 for p in pins if p[2] == 'L')
    nR = sum(1 for p in pins if p[2] == 'R')
    rows = max(nL, nR, 1)
    half_h = (rows + 1) * 1.27
    tip = half_w + pin_len
    lines = []
    lines.append(f'(symbol "{esc(name)}" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes)')
    lines.append(f'  (property "Reference" "{ref}" (at 0 {-half_h - 2.54:.2f} 0) {FONT})')
    lines.append(f'  (property "Value" "{esc(name)}" (at 0 {half_h + 2.54:.2f} 0) {FONT})')
    lines.append('  (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
    lines.append('  (property "Datasheet" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
    lines.append(f'  (symbol "{esc(name)}_0_1"')
    lines.append(f'    (rectangle (start {-half_w:.2f} {-half_h:.2f}) (end {half_w:.2f} {half_h:.2f})'
                 ' (stroke (width 0.254) (type default)) (fill (type background)))')
    lines.append('  )')
    lines.append(f'  (symbol "{esc(name)}_1_1"')
    seen = {'L': 0, 'R': 0}
    tips = {}
    for (num, pname, side, _slot) in pins:
        i = seen[side]; seen[side] += 1
        y = half_h - 2.54 * (i + 1)
        if side == 'L':
            x, rot = -tip, 180
        else:
            x, rot = tip, 0
        lines.append(f'    (pin passive line (at {x:.2f} {y:.2f} {rot}) (length {pin_len})'
                     f' (name "{esc(pname)}" {FONT}) (number "{num}" {FONT}))')
        tips[str(num)] = (x, y, side)
    lines.append('  )')
    lines.append(')')
    return "\n".join(lines), tips, half_h

SYMS = {}

def defsym(name, ref, pins, half_w=7.62):
    text, tips, half_h = box_symbol(name, ref, pins, half_w)
    SYMS[name] = (text, tips, ref, half_h)

for nm, rp in [("R_Generic", "R"), ("C_Generic", "C"), ("D_Schottky", "D")]:
    defsym(nm, rp, [("1", "1", 'L', 0), ("2", "2", 'R', 0)], half_w=3.81)
defsym("Conn_01x02", "J", [("1", "Pin_1", 'L', 0), ("2", "Pin_2", 'L', 1)], half_w=3.81)
defsym("Conn_01x03", "J", [("1", "Pin_1", 'L', 0), ("2", "Pin_2", 'L', 1), ("3", "Pin_3", 'L', 2)], half_w=3.81)
defsym("Conn_01x04", "J", [("1", "Pin_1", 'L', 0), ("2", "Pin_2", 'L', 1),
                           ("3", "Pin_3", 'L', 2), ("4", "Pin_4", 'L', 3)], half_w=3.81)
defsym("SW_Push", "SW", [("1", "1", 'L', 0), ("2", "2", 'R', 0)], half_w=3.81)
defsym("Q_NMOS_TO220", "Q", [("1", "G", 'L', 0), ("2", "D", 'R', 0), ("3", "S", 'L', 1)], half_w=5.08)
defsym("LM61", "U", [("1", "Vs", 'L', 0), ("2", "VOUT", 'R', 0), ("3", "GND", 'L', 1)], half_w=5.08)
defsym("REG_5V", "U", [("1", "IN", 'L', 0), ("2", "GND", 'L', 1), ("3", "OUT", 'R', 0)], half_w=5.08)
defsym("AP2112K", "U", [("1", "VIN", 'L', 0), ("2", "GND", 'L', 1), ("3", "EN", 'L', 2),
                        ("4", "NC", 'R', 0), ("5", "VOUT", 'R', 1)], half_w=5.08)
defsym("AHCT245", "U", [("1", "DIR", 'L', 0), ("2", "A0", 'L', 1), ("3", "A1", 'L', 2),
                        ("4", "A2", 'L', 3), ("5", "A3", 'L', 4), ("6", "A4", 'L', 5),
                        ("7", "A5", 'L', 6), ("8", "A6", 'L', 7), ("9", "A7", 'L', 8),
                        ("10", "GND", 'L', 9),
                        ("20", "VCC", 'R', 0), ("19", "OE", 'R', 1), ("18", "B0", 'R', 2),
                        ("17", "B1", 'R', 3), ("16", "B2", 'R', 4), ("15", "B3", 'R', 5),
                        ("14", "B4", 'R', 6), ("13", "B5", 'R', 7), ("12", "B6", 'R', 8),
                        ("11", "B7", 'R', 9)], half_w=7.62)
defsym("WS2812B", "LED", [("1", "VDD", 'L', 0), ("2", "DIN", 'L', 1),
                          ("3", "VSS", 'L', 2), ("4", "DOUT", 'R', 0)], half_w=5.08)
defsym("USB_C", "J", [("1", "GND", 'L', 0), ("2", "VBUS", 'L', 1), ("3", "CC1", 'L', 2),
                      ("4", "D+", 'L', 3), ("5", "D-", 'L', 4), ("6", "SBU1", 'L', 5),
                      ("7", "GND", 'R', 0), ("8", "VBUS", 'R', 1), ("9", "CC2", 'R', 2),
                      ("10", "D+", 'R', 3), ("11", "D-", 'R', 4), ("12", "SBU2", 'R', 5),
                      ("13", "SHIELD", 'R', 6)], half_w=5.08)
MOD_LEFT = [("2", "3V3"), ("1", "GND"), ("3", "EN"), ("8", "IO0"), ("9", "IO1"),
            ("27", "IO2"), ("26", "IO3"), ("4", "IO4"), ("5", "IO5"), ("6", "IO6"),
            ("7", "IO7"), ("10", "IO8"), ("15", "IO9"), ("11", "IO10"), ("12", "IO11")]
MOD_RIGHT = [("13", "IO12"), ("14", "IO13"), ("23", "IO15"), ("25", "TXD0"), ("24", "RXD0"),
             ("16", "IO18"), ("17", "IO19"), ("18", "IO20"), ("19", "IO21"), ("20", "IO22"),
             ("21", "IO23"), ("22", "NC"), ("28", "GND"), ("29", "EPAD")]
mod_pins = [(n, nm, 'L', i) for i, (n, nm) in enumerate(MOD_LEFT)] + \
           [(n, nm, 'R', i) for i, (n, nm) in enumerate(MOD_RIGHT)]
defsym("ESP32-C6-WROOM-1", "U", mod_pins, half_w=12.7)


defsym("Q_PMOS_TO220", "Q", [("1", "G", 'L', 0), ("2", "D", 'R', 0), ("3", "S", 'L', 1)], half_w=5.08)
defsym("Q_NMOS_SOT23", "Q", [("1", "G", 'L', 0), ("2", "S", 'L', 1), ("3", "D", 'R', 0)], half_w=5.08)
defsym("D_Generic", "D", [("1", "A", 'L', 0), ("2", "K", 'R', 0)], half_w=3.81)
defsym("TRIAC", "Q", [("1", "MT1", 'L', 0), ("2", "MT2", 'R', 0), ("3", "G", 'L', 1)], half_w=5.08)
defsym("OPTO_TRIAC", "U", [("1", "LED_A", 'L', 0), ("2", "LED_K", 'L', 1), ("4", "OUT1", 'R', 0), ("6", "OUT2", 'R', 1)], half_w=5.08)
defsym("HLK_PM01", "U", [("1", "AC_L", 'L', 0), ("2", "AC_N", 'L', 1), ("3", "DC+", 'R', 0), ("4", "DC-", 'R', 1)], half_w=7.62)
defsym("MOV", "RV", [("1", "1", 'L', 0), ("2", "2", 'R', 0)], half_w=3.81)
# C6 Super Mini socket: two header rows. ASSUMED breakout (verify vs board silkscreen):
# 5V,GND,3V3,IO0,1,2,3,4,5,6,7,10,11,14,15,18,19,20,21,22,23. IO8 pixel + IO9 BOOT onboard only.
SOCK_LEFT = [("1","5V"),("2","GND"),("3","3V3"),("4","IO0"),("5","IO1"),("6","IO2"),("7","IO3"),("8","IO4"),("9","IO5"),("10","IO6"),("11","IO7")]
SOCK_RIGHT = [("12","IO10"),("13","IO11"),("14","IO14"),("15","IO15"),("16","IO18"),("17","IO19"),("18","IO20"),("19","IO21"),("20","IO22"),("21","IO23"),("22","EN")]
sock_pins=[(n,nm,'L',i) for i,(n,nm) in enumerate(SOCK_LEFT)]+[(n,nm,'R',i) for i,(n,nm) in enumerate(SOCK_RIGHT)]
defsym("C6_SUPERMINI_SOCKET", "J", sock_pins, half_w=12.7)
# ---------------------------------------------------------------- circuit
PARTS = []
def add(lib, ref, value, x, y, nets):
    PARTS.append((lib, ref, value, x, y, nets))
GND="GND"; P5="+5V"; P3="+3V3"
def socket_and_io():
    add("C6_SUPERMINI_SOCKET","J_C6","ESP32-C6 Super Mini SOCKET (plug-in, underside OK)",210,80,
        {"1":P5,"2":GND,"3":P3,"4":"TMPTR","5":"VSENSE","6":"AIn0","7":"AIn1","8":"AIn2","9":"AIn3","10":None,"11":None,
         "12":None,"13":None,"14":"PIX_IN","15":None,"16":"OUT1","17":"OUT2","18":"OUT3","19":"OUT4","20":None,"21":"NET_BTN","22":None})
    add("C_Generic","C5","100nF",165,45,{"1":P3,"2":GND})
    add("R_Generic","R82","10k",265,130,{"1":P3,"2":"NET_BTN"})
    add("SW_Push","SW3","NETWORK BUTTON",265,145,{"1":"NET_BTN","2":GND})
    add("C_Generic","C81","100nF",265,160,{"1":"NET_BTN","2":GND})
    add("LM61","U6","LM61 tmptr - BOARD EDGE, away from heat",150,175,{"1":P3,"2":"TMPTR","3":GND})
    add("WS2812B","LED1","WS2812B NeoPixel (chain)",335,45,{"1":P5,"2":"PIX_DATA","3":GND,"4":"PIX_OUT"})
    add("Conn_01x03","J5","PIX_CHAIN",370,45,{"1":P5,"2":"PIX_OUT","3":GND})
    # ANALOG INPUT NETWORK (Gary, Dec 26, 2026, his schematic): 4 channels.
    # AInXs terminal -> Ri 1k -> node; node -> Rs (3.3k ch0/1, 1k ch2/3) -> AInX
    # (C6 analog pin); node -> Rd 1k pull-down via jumper B1 (ch0/1) / B2 (ch2/3)
    # to GND; node -> Ru 200k pull-up to 3V3. Resistors can provide: pull-up,
    # pull-down, series current limiting, and input voltage division - values
    # change to suit analog / digital / switch inputs. AIn0-3 = IO2/IO3/IO4/IO5.
    for i in range(4):
        cx=20+i*52; rs="3.3k" if i<2 else "1k"; pd="PD_B1" if i<2 else "PD_B2"
        add("Conn_01x02",f"J_AIn{i}s",f"AIn{i}s_TERM TBD-conn",cx,233.73,{"1":f"AIn{i}s_T","2":GND})
        add("R_Generic",f"R{i}i","1k",cx+18,235,{"1":f"AIn{i}s_T","2":f"AIn{i}_N"})
        add("R_Generic",f"R{i}s",rs,cx+36,235,{"1":f"AIn{i}_N","2":f"AIn{i}"})
        add("R_Generic",f"R{i}d","1k",cx+36,248,{"1":f"AIn{i}_N","2":pd})
        add("R_Generic",f"R{i}u","200k",cx+36,258,{"1":f"AIn{i}_N","2":P3})
    add("Conn_01x02","B1","JUMPER pull-down enable AIn0/1",93,264.73,{"1":"PD_B1","2":GND})
    add("Conn_01x02","B2","JUMPER pull-down enable AIn2/3",197,264.73,{"1":"PD_B2","2":GND})
def dc_power():
    add("Conn_01x02","J1","VIN_IN up to 30V TBD-conn",30,38.73,{"1":"VIN_RAW","2":GND})
    add("D_Schottky","D1","SS34 RevProt",80,40,{"1":"VIN_RAW","2":"VIN_PROT"})  # no input fuse (Gary, Dec 26, 2026): the supply feeding the board is fused
    add("C_Generic","C1","47uF 50V",105,33,{"1":"VIN_PROT","2":GND})
    add("REG_5V","U1","OKI-78SR-5 buck (7-36V in)",130,40,{"1":"VIN_PROT","2":GND,"3":P5})
    add("C_Generic","C2","10uF",155,33,{"1":P5,"2":GND})
    add("Conn_01x02","J2","5V_IN TBD-conn",30,68.73,{"1":"EXT_5V","2":GND})
    add("D_Schottky","D2","SS34",55,70,{"1":"EXT_5V","2":P5})
    add("R_Generic","R83","100k",175,195,{"1":"VIN_PROT","2":"VSENSE"})
    add("R_Generic","R84","10k",200,195,{"1":"VSENSE","2":GND})
    add("C_Generic","C82","100nF",225,195,{"1":"VSENSE","2":GND})
def shifter():
    add("AHCT245","U3","74AHCT245 (5V drive)",285,80,
        {"1":P5,"2":"OUT1","3":"OUT2","4":"OUT3","5":"OUT4","6":None,"7":None,"8":None,"9":"PIX_IN","10":GND,
         "20":P5,"19":GND,"18":"DRV1","17":"DRV2","16":"DRV3","15":"DRV4","14":None,"13":None,"12":None,"11":"PIX_SER"})
    add("C_Generic","C84","100nF",310,30,{"1":P5,"2":GND})
    for i in range(4):
        add("R_Generic",f"R5{i+1}","100k",248,55+i*9,{"1":f"OUT{i+1}","2":GND})
    add("R_Generic","R58","100k",248,100,{"1":"PIX_IN","2":GND})
    add("R_Generic","R85","330",318,45,{"1":"PIX_SER","2":"PIX_DATA"})
WIRED=set()
def W(*refs):
    for r in refs: WIRED.add(r)
def wired_common(dc=True):
    if dc:
        W(("J1","1"),("D1","1"),("D1","2"),("C1","1"),("J2","1"),("D2","1"))
        W(("R83","2"),("R84","1"),("C82","1"))
    W(("R85","2"),("LED1","2"))
    for i in range(4):
        W((f"J_AIn{i}s","1"),(f"R{i}i","1"),(f"R{i}i","2"),(f"R{i}s","1"),(f"R{i}s","2"),
          (f"R{i}d","1"),(f"R{i}d","2"),(f"R{i}u","1"))
    W(("B1","1"),("B2","1"))

# Mains power: MOV -> HLK brick -> +5V. No input fuse (Gary, Dec 26, 2026): the supply feeding the board is fused. VSENSE reads +5V rail divider instead of VIN.
add("Conn_01x02","J1","MAINS IN 110V TBD-conn",30,38.73,{"1":"AC_L","2":"AC_N"})  # no input fuse (Gary, Dec 26, 2026): the supply feeding the board is fused
add("MOV","RV1","MOV 275VAC",80,52,{"1":"AC_L","2":"AC_N"})
add("HLK_PM01","U1","HLK-PM01 5V isolated brick",115,45,{"1":"AC_L","2":"AC_N","3":P5,"4":GND})
add("C_Generic","C2","470uF",155,33,{"1":P5,"2":GND})
add("C_Generic","C1","100nF",155,55,{"1":P5,"2":GND})
add("R_Generic","R83","100k",175,195,{"1":P5,"2":"VSENSE"})
add("R_Generic","R84","10k",200,195,{"1":"VSENSE","2":GND})
add("C_Generic","C82","100nF",225,195,{"1":"VSENSE","2":GND})
socket_and_io()
add("R_Generic","R85","330",318,45,{"1":"PIX_IN","2":"PIX_DATA"})
for i in range(4):
    n=i+1; Y=108+i*23
    add("R_Generic",f"R{30+n}","330 opto LED",285,Y,{"1":f"OUT{n}","2":f"OPTO_LED{n}"})
    add("OPTO_TRIAC",f"U{10+n}","MOC3021 opto-triac",310,Y,{"1":f"OPTO_LED{n}","2":GND,"4":f"TRIAC_G_R{n}","6":"AC_L"})
    add("R_Generic",f"R{40+n}","360 gate",335,Y-8,{"1":f"TRIAC_G_R{n}","2":f"TRIAC_G{n}"})
    add("TRIAC",f"Q{n}","BTA16-600B triac (Gary 15A ckt)",335,Y+4,{"1":"AC_N","2":f"LOAD{n}","3":f"TRIAC_G{n}"})
    add("R_Generic",f"R{60+n}","100 snubber",355,Y+12,{"1":f"LOAD{n}","2":f"SNUB{n}"})
    add("C_Generic",f"C{30+n}","100nF X2 snubber",370,Y+12,{"1":f"SNUB{n}","2":"AC_N"})
    add("Conn_01x02",f"J2{n}",f"LOAD{n}_TERM TBD-conn",370,Y-6,{"1":f"LOAD{n}","2":"AC_N"})
wired_common(dc=False)
W(("J1","1"),("RV1","1"),("R83","2"),("R84","1"),("C82","1"))
for i in range(4):
    n=i+1
    W((f"R{30+n}","2"),(f"U{10+n}","1"),(f"U{10+n}","4"),(f"R{40+n}","1"),(f"R{40+n}","2"),(f"Q{n}","3"),
      (f"Q{n}","2"),(f"J2{n}","1"),(f"R{60+n}","1"),(f"R{60+n}","2"),(f"C{30+n}","1"))
NOTES1=["WHAT C6 MAINS - modular socket board, 110V triac switching, 4 channels, ON/OFF first",
"ISOLATION: HLK-PM01 brick + MOC3021 optos are the ONLY crossings. Keep mains copper >=6mm from LV copper, slot under optos/brick if possible.",
"ESP32-C6 Super Mini in J_C6 socket (LV side only). Triacs BTA16-600B, Gary's simple circuit, 60W bulbs proven, claimed 15A - heatsink for real loads.",
"AIn0-3 analog network (IO2-IO5) is LOW-VOLTAGE side only: Ri 1k, Rs 3.3k/3.3k/1k/1k, Rd 1k via B1/B2, Ru 200k to 3V3. LM61 tmptr IO0 at board edge. Button IO23, pixel IO14."]
NOTES2=["Mains in -> MOV -> brick + triac MT2 side. Snubber 100 ohm + 100nF X2 across each triac. Load terminals TBD connectors. No onboard input fuse by design - the supply feeding the board is fused (Gary, Dec 26, 2026).",
"WARNING: mains voltage on J1, J2x, triacs, opto output pins. No LV test points on mains side. Enclose before energizing.",
"Connectors TBD: Gary's modular unpluggable connectors - placeholders drawn. Confirm creepage at PCB stage.",
"Socket pinout ASSUMED - verify against ACEIRMC Super Mini silkscreen before PCB.",
"Analog resistors can provide pull-up, pull-down, series current limiting, and input voltage division (Gary). LM61 at board edge, away from heat."]
# ---------------------------------------------------------------- geometry
PINPOS = {}
for (lib, ref, value, x, y, nets) in PARTS:
    _t, tips, _rp, _hh = SYMS[lib]
    PINPOS[ref] = {num: (x + tx, y + ty, side) for num, (tx, ty, side) in tips.items()}

def pp(ref, num):
    x, y, _s = PINPOS[ref][num]
    return (round(x, 2), round(y, 2))

SEGS = []   # (x1, y1, x2, y2)
TAGS = []   # (x, y, net, rot) label anchors sitting on wires
def seg(a, b):
    SEGS.append((a[0], a[1], b[0], b[1]))
def tag(p, net, rot=0):
    TAGS.append((p[0], p[1], net, rot))


def seg_common(dc=True):
    if dc:
        seg(pp("J1","1"),pp("D1","1"))  # straight through, no input fuse
        _c1=pp("C1","1"); _d=pp("D1","2")
        seg(_d,(_c1[0],_d[1])); seg((_c1[0],_d[1]),_c1); tag((_c1[0],_d[1]),"VIN_PROT")
        seg(pp("J2","1"),pp("D2","1"))
        _a=pp("R83","2"); _b=pp("R84","1"); _c=pp("C82","1")
        seg(_a,(_a[0],190)); seg((_a[0],190),(222.46,190)); tag((222.46,190),"VSENSE")
        seg(_b,(_b[0],190)); seg((_c[0],190),_c)
    seg(pp("R85","2"),pp("LED1","2"))
    for i in range(4):
        cx=20+i*52; nx=round(cx+29.65,2); vx=round(cx+48,2)
        seg(pp(f"J_AIn{i}s","1"),pp(f"R{i}i","1"))
        seg(pp(f"R{i}i","2"),pp(f"R{i}s","1"))
        seg((nx,235),(nx,258))  # node bus: Rs/Rd/Ru pin 1s
        seg(pp(f"R{i}d","2"),(vx,248)); seg((vx,248),(vx,266))  # pull-down to jumper rail
        tag(pp(f"R{i}s","2"),f"AIn{i}")
    seg((68,266),(120,266))   # B1 rail (pin 1 at 86.65,266)
    seg((172,266),(224,266))  # B2 rail (pin 1 at 190.65,266)

_f=pp("RV1","1"); seg(pp("J1","1"),_f); tag(_f,"AC_L")  # straight through, no input fuse; MOV kept
_a=pp("R83","2"); _b=pp("R84","1"); _c=pp("C82","1")
seg(_a,(_a[0],190)); seg((_a[0],190),(222.46,190)); tag((222.46,190),"VSENSE")
seg(_b,(_b[0],190)); seg((_c[0],190),_c)
seg(pp("R85","2"),pp("LED1","2"))
for i in range(4):
    cx=20+i*52; nx=round(cx+29.65,2); vx=round(cx+48,2)
    seg(pp(f"J_AIn{i}s","1"),pp(f"R{i}i","1"))
    seg(pp(f"R{i}i","2"),pp(f"R{i}s","1"))
    seg((nx,235),(nx,258))
    seg(pp(f"R{i}d","2"),(vx,248)); seg((vx,248),(vx,266))
    tag(pp(f"R{i}s","2"),f"AIn{i}")
seg((68,266),(120,266))
seg((172,266),(224,266))
for i in range(4):
    n=i+1
    seg(pp(f"R{30+n}","2"),pp(f"U{10+n}","1"))
    seg(pp(f"U{10+n}","4"),pp(f"R{40+n}","1"))
    seg(pp(f"R{40+n}","2"),pp(f"Q{n}","3"))
    d=pp(f"Q{n}","2")
    seg(d,pp(f"J2{n}","1")); seg(d,pp(f"R{60+n}","1"))
    seg(pp(f"R{60+n}","2"),pp(f"C{30+n}","1"))
# ---------------------------------------------------------------- self-check
def build_connectivity():
    parent = {}
    def find(a):
        parent.setdefault(a, a)
        while parent[a] != a:
            parent[a] = parent[parent[a]]; a = parent[a]
        return a
    def union(a, b):
        ra, rb = find(a), find(b)
        if ra != rb:
            parent[ra] = rb
    all_segs = list(SEGS)
    points = set()
    for (x1, y1, x2, y2) in all_segs:
        points.add((x1, y1)); points.add((x2, y2))
    stub_ends = {}
    for (lib, ref, value, x, y, nets) in PARTS:
        for num, net in nets.items():
            if net is None or (ref, num) in WIRED:
                continue
            px, py, side = PINPOS[ref][num]
            ex = px - 3.81 if side == 'L' else px + 3.81
            stub_ends[(ref, num)] = (round(ex, 2), round(py, 2))
            all_segs.append((round(px, 2), round(py, 2), round(ex, 2), round(py, 2)))
            points.add((round(px, 2), round(py, 2))); points.add((round(ex, 2), round(py, 2)))
    for (x1, y1, x2, y2) in all_segs:
        union((x1, y1), (x2, y2))
    def on_seg(p, s):
        (x1, y1, x2, y2) = s; (px, py) = p
        if x1 == x2:
            return px == x1 and min(y1, y2) < py < max(y1, y2)
        if y1 == y2:
            return py == y1 and min(x1, x2) < px < max(x1, x2)
        return False
    junctions = set()
    cand = set(points)
    for (lib, ref, value, x, y, nets) in PARTS:
        for num in PINPOS[ref]:
            px, py, _s = PINPOS[ref][num]
            cand.add((round(px, 2), round(py, 2)))
    for (tx, ty, _n, _r) in TAGS:
        cand.add((tx, ty))
    for p in cand:
        for s in all_segs:
            if on_seg(p, s):
                union(p, (s[0], s[1])); junctions.add(p)
    label_groups = defaultdict(set)
    for (ref, num), e in stub_ends.items():
        net = dict((pp_[1], pp_[5]) for pp_ in PARTS)[ref][num]
        label_groups[net].add(e)
    for (tx, ty, net, _r) in TAGS:
        label_groups[net].add((tx, ty))
    for net, ends in label_groups.items():
        ends = list(ends)
        for e in ends[1:]:
            union(ends[0], e)
    return find, junctions, label_groups

def check():
    find, junctions, _lg = build_connectivity()
    intended = defaultdict(set)
    for (lib, ref, value, x, y, nets) in PARTS:
        for num, net in nets.items():
            if net:
                intended[net].add((ref, num))
    errors = []
    comp_of_pin = {}
    for net, pins in intended.items():
        roots = set()
        for (ref, num) in pins:
            px, py, _s = PINPOS[ref][num]
            r = find((round(px, 2), round(py, 2)))
            roots.add(r); comp_of_pin[(ref, num)] = r
        if len(roots) != 1:
            errors.append(f"net {net} split into {len(roots)} components")
    by_root = defaultdict(set)
    for pin, r in comp_of_pin.items():
        by_root[r].add(pin)
    pin_net = {}
    for net, pins in intended.items():
        for p in pins:
            pin_net[p] = net
    for r, pins in by_root.items():
        ns = {pin_net[p] for p in pins}
        if len(ns) > 1:
            errors.append(f"SHORT: nets {sorted(ns)} joined (pins {sorted(pins)})")
    return errors, junctions

def fpname(lib, ref, value):
    """Stock KiCad footprint names where they exist; WHAT_local for the
    two custom packages (both are embedded in the generated PCB)."""
    if lib == "R_Generic":
        return "Resistor_SMD:R_1206_3216Metric"
    if lib == "C_Generic":
        if value == "100nF":
            return "Capacitor_SMD:C_1206_3216Metric"
        if value == "47uF":
            return "Capacitor_SMD:CP_Elec_6.3x5.4"
        return "Capacitor_SMD:CP_Elec_5x5.3"
    if lib == "D_Schottky":
        return "Diode_SMD:D_SMA"
    if lib == "REG_5V":
        return "WHAT_local:OKI-78SR_SIP3"
    if lib == "AP2112K":
        return "Package_TO_SOT_SMD:SOT-23-5"
    if lib == "LM61":
        return "Package_TO_SOT_SMD:SOT-23"
    if lib == "AHCT245":
        return "Package_SO:SOIC-20W_7.5x12.8mm_P1.27mm"
    if lib == "WS2812B":
        return "LED_SMD:LED_WS2812B_PLCC4_5.0x5.0mm_P3.2mm"
    if lib == "Q_NMOS_TO220":
        return "Package_TO_SOT_THT:TO-220-3_Vertical"
    if lib == "Conn_01x02":
        return "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2_1x02_P5.00mm_Horizontal"
    if lib == "Conn_01x03":
        return "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical"
    if lib == "Conn_01x04":
        return "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical"
    if lib == "USB_C":
        return "Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12_16P_TopMnt_Horizontal"
    if lib == "SW_Push":
        return "Button_Switch_SMD:SW_SPST_TL3342"
    if lib in ("Q_PMOS_TO220","TRIAC"):
        return "Package_TO_SOT_THT:TO-220-3_Vertical"
    if lib == "Q_NMOS_SOT23":
        return "Package_TO_SOT_SMD:SOT-23"
    if lib == "OPTO_TRIAC":
        return "Package_DIP:DIP-6_W7.62mm"
    if lib == "HLK_PM01":
        return "WHAT_local:HLK-PM01"
    if lib == "C6_SUPERMINI_SOCKET":
        return "Connector_PinSocket_2.54mm:PinSocket_2x11_P2.54mm_Vertical"
    if lib == "ESP32-C6-WROOM-1":
        return "RF_Module:ESP32-C6-WROOM-1"
    return ""

# ---------------------------------------------------------------- emit
def emit():
    errors, junctions = check()
    if errors:
        for e in errors:
            print("CONNECTIVITY ERROR:", e)
        raise SystemExit(1)
    print(f"Connectivity self-check PASSED ({len(PARTS)} parts, {len(SEGS)} wire segments, {len(junctions)} junctions)")
    out = []
    out.append('(kicad_sch (version 20231120) (generator "eeschema") (generator_version "8.0")')
    out.append(f'  (uuid "{U()}")')
    out.append('  (paper "A3")')
    out.append(f'  (title_block (title "{TITLE}") (rev "0.1") (date "2026-12-26")'
               ' (company "WHAT - Gary E.") (comment 1 "Modular C6 socket application board"))')
    out.append('  (lib_symbols')
    for name, (text, _tips, _ref, _hh) in SYMS.items():
        out.append("    " + text.replace("\n", "\n    "))
    out.append('  )')
    sheet_uuid = U()
    stub_of = {}
    for (lib, ref, value, x, y, nets) in PARTS:
        for num, net in nets.items():
            if net is None or (ref, num) in WIRED:
                continue
            px, py, side = PINPOS[ref][num]
            ex = px - 3.81 if side == 'L' else px + 3.81
            stub_of[(ref, num)] = (round(ex, 2), round(py, 2), side)
    for (lib, ref, value, x, y, nets) in PARTS:
        _text, _tips, _rp, half_h = SYMS[lib]
        inst = U()
        out.append(f'  (symbol (lib_id "{esc(lib)}") (at {x} {y} 0) (unit 1) (exclude_from_sim no)'
                   f' (in_bom yes) (on_board yes) (dnp no) (uuid "{inst}")')
        out.append(f'    (property "Reference" "{ref}" (at {x} {y - half_h - 2.2:.2f} 0) {FONT})')
        out.append(f'    (property "Value" "{esc(value)}" (at {x} {y + half_h + 2.2:.2f} 0) {FONT})')
        out.append(f'    (property "Footprint" "{esc(fpname(lib, ref, value))}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
        out.append('    (property "Datasheet" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
        for num in PINPOS[ref]:
            out.append(f'    (pin "{num}" (uuid "{U()}"))')
        out.append(f'    (instances (project "{PROJ}" (path "/{sheet_uuid}" (reference "{ref}") (unit 1))))')
        out.append('  )')
        for num, net in nets.items():
            px, py, side = PINPOS[ref][num]
            px, py = round(px, 2), round(py, 2)
            if net is None:
                out.append(f'  (no_connect (at {px:.2f} {py:.2f}) (uuid "{U()}"))')
            elif (ref, num) in stub_of:
                ex, ey, _s = stub_of[(ref, num)]
                rot = 180 if side == 'L' else 0
                justify = "right" if rot == 180 else "left"
                out.append(f'  (wire (pts (xy {px:.2f} {py:.2f}) (xy {ex:.2f} {ey:.2f}))'
                           f' (stroke (width 0) (type default)) (uuid "{U()}"))')
                out.append(f'  (global_label "{esc(net)}" (shape bidirectional) (at {ex:.2f} {ey:.2f} {rot})'
                           f' (effects (font (size 1.27 1.27)) (justify {justify})) (uuid "{U()}")'
                           f' (property "Intersheet References" "1" (at 0 0 0) (effects (font (size 1.27 1.27)) hide)))')
    for (x1, y1, x2, y2) in SEGS:
        out.append(f'  (wire (pts (xy {x1:.2f} {y1:.2f}) (xy {x2:.2f} {y2:.2f}))'
                   f' (stroke (width 0) (type default)) (uuid "{U()}"))')
    for (jx, jy) in sorted(junctions):
        out.append(f'  (junction (at {jx:.2f} {jy:.2f}) (diameter 0) (color 0 0 0 0) (uuid "{U()}"))')
    for (tx, ty, net, rot) in TAGS:
        justify = "right" if rot == 180 else "left"
        out.append(f'  (global_label "{esc(net)}" (shape bidirectional) (at {tx:.2f} {ty:.2f} {rot})'
                   f' (effects (font (size 1.27 1.27)) (justify {justify})) (uuid "{U()}")'
                   f' (property "Intersheet References" "1" (at 0 0 0) (effects (font (size 1.27 1.27)) hide)))')
    for i, s in enumerate(NOTES1):
        out.append(f'  (text "{esc(s)}" (at 15 {13 + i * 4.6:.1f} 0) (effects (font (size 1.8 1.8))) (uuid "{U()}"))')
    for i, s in enumerate(NOTES2):
        out.append(f'  (text "{esc(s)}" (at 15 {274 + i * 4.4:.1f} 0) (effects (font (size 1.6 1.6))) (uuid "{U()}"))')
    out.append('  (sheet_instances (path "/" (page "1")))')
    out.append(')')
    with open(SCH, "w") as f:
        f.write("\n".join(out) + "\n")
    pro = {"board": {"design_settings": {"defaults": {}}},
           "meta": {"filename": f"{PROJ}.kicad_pro", "version": 1},
           "net_settings": {}, "schematic": {"design_settings": {}},
           "sheets": [[sheet_uuid, "Root"]], "text_variables": {}}
    with open(PRO, "w") as f:
        json.dump(pro, f, indent=2)
    print(f"Wrote {SCH}")

if __name__ == "__main__":
    emit()
