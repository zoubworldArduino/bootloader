#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
"""
One CSV per alternate-function category, under docs/mcu/altfunc/<category>.csv,
for the CPNs of the selected 64-pin power-position groups (same WANT list as
gen_supply_csv.py). Each CSV is broche (1..64) x CPN; a cell holds the alt-function
signal(s) of that category at that pin for that CPN (";"-joined if several), blank
otherwise. Source: docs/mcu/pinout/<CPN>.md (alt columns only, i.e. cells after the
pad name).
"""
import os, re, glob, csv, collections

HERE = os.path.dirname(__file__)
PIN = os.path.join(HERE, "..", "docs", "mcu", "pinout")
OUTDIR = os.path.join(HERE, "..", "docs", "mcu", "altfunc")
POWER = re.compile(r"VSS|VDD|VCC|GND", re.I)
ROW = re.compile(r"^\|\s*(\d+)\s*\|(.*)\|\s*$")
WANT = [22, 2, 3, 1, 20, 9]

CATS = [
 ("ADC", r"^(AN[0-9]|AIN|AD(C)?TRG|ADTRG)"),
 ("Comparator", r"^(C[0-9](IN[0-9]?[A-D]?|OUT|N[A-D]|P[A-D])|CMP|C[0-9]$)"),
 ("DAC-opamp", r"^(DAC|OA[0-9]|VOUT|CDAC|CVREF)"),
 ("Vref", r"^(VREF|AVREF|BGO)"),
 ("UART", r"^(U[0-9]?(TX|RX|RTS|CTS|DTR|DSR|DT|CK)|TX[0-9]?$|RX[0-9]?$|CK[0-9]$|DT[0-9]$|[RT]XD)"),
 ("SPI", r"^(SDI|SDO|SCK|SS[0-9]?$|SCK[0-9]|SDI[0-9]|SDO[0-9])"),
 ("I2C", r"^(SDA|SCL|ASDA|ASCL)"),
 ("CAN", r"^(C[0-9]?(TX|RX)|CAN)"),
 ("OC-CCP-PWM", r"^(OC[0-9]|CCP[0-9]|ECCP|P[0-9][A-D]$|PWM|OCFA|OCFB|PTGO|FLT[0-9])"),
 ("InputCapture", r"^(IC[0-9])"),
 ("Timer", r"^(T[0-9]+CK|TCKI|TMR|T[0-9]G|T[0-9]OUT|T1OS)"),
 ("Interrupt-CN", r"^(INT[0-9]|CN[0-9]|KBI[0-9])"),
 ("RTCC", r"^(RTCC|RTCO)"),
 ("PMP-PSP-EPMP", r"^(PM[A-Z]|EPMP|PSP[0-9]|WR$|RD$|CS$)"),
 ("USB", r"^(D\+|D-|USBID|VBUS|VBUSON|USBOEN|USB|DP$|DM$)"),
 ("LCD", r"^(SEG[0-9]|COM[0-9]|LCDBIAS|VLCD)"),
 ("Graphics-DA", r"^(G[ABD][0-9]|GVDD|GVSS|GPWR|GCLK|GHSYNC|VSYNC|HSYNC|DISP)"),
 ("CTMU", r"^(CTED|CTMU|CTPLS)"),
 ("RemappableRP", r"^(RPI?[0-9]+)$"),
 ("Clock-OSC", r"^(OSC[12]|CLK[IO]|REFCLK|REFO|SOSC|OSCI|OSCO|EC[12]?|SCLKI)"),
 ("JTAG-ICSP-debug", r"^(TMS|TCK|TDI|TDO|TRST|PGE?[CD][0-9]?|PGC|PGD|ICSP|TRCLK|TRD[0-9]|VPP)"),
 ("LVD", r"^(LVDIN|HLVDIN)"),
]


def pick64(path):
    pkg, cur, out = None, [], None
    for L in open(path, encoding="utf-8"):
        if L.startswith("# "):
            if cur and max(n for n, _ in cur) == 64 and len(cur) == 64:
                out = out or {n: c for n, c in cur}
            pkg, cur = L, []
        else:
            m = ROW.match(L)
            if m and m.group(1).isdigit():
                cur.append((int(m.group(1)), [x.strip() for x in m.group(2).split("|")]))
    if cur and max(n for n, _ in cur) == 64 and len(cur) == 64:
        out = out or {n: c for n, c in cur}
    return out


dev = {}
for p in glob.glob(os.path.join(PIN, "*.md")):
    c = os.path.splitext(os.path.basename(p))[0]
    if c == "README":
        continue
    m = pick64(p)
    if m:
        dev[c] = m


def rail(p):
    u = p.upper()
    return "VSS" if ("VSS" in u or "GND" in u) else "VDD"


groups = collections.defaultdict(list)
for c, m in dev.items():
    sig = tuple(sorted((n, rail(cells[0])) for n, cells in m.items()
                       if cells and POWER.search(cells[0])))
    groups[sig].append(c)
ordered = sorted(groups.items(), key=lambda kv: (-len(kv[1]), kv[1][0]))
cpns = []
for gi in WANT:
    cpns += sorted(ordered[gi - 1][1])

os.makedirs(OUTDIR, exist_ok=True)
for name, rx in CATS:
    rxc = re.compile(rx, re.I)
    with open(os.path.join(OUTDIR, name + ".csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["broche"] + cpns)
        for pin in range(1, 65):
            row = [pin]
            for c in cpns:
                cells = dev[c].get(pin, [])
                hits = [t for t in cells[1:] if t and t != "—" and rxc.match(t)]
                row.append(";".join(hits))
            w.writerow(row)
print(f"wrote {len(CATS)} category CSVs to {OUTDIR} ({len(cpns)} CPN cols, groups {WANT})")
