#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
"""
Emit docs/mcu/supply.csv: for the selected 64-pin power-position groups, a column
per CPN and a row per pin (1..64); each cell is the power-pin name (anything
matching VSS/VDD/VCC/GND — so GND/VDD/VCC/VSS/AVDD/AVSS/SVDD/VDDCORE/...) at that
position for that CPN, blank if the pin is not a supply/ground pin. Source:
docs/mcu/pinout/<CPN>.md. Groups Gi are numbered by size (same as pinout64.md).
"""
import os, re, glob, csv, collections

HERE = os.path.dirname(__file__)
PIN = os.path.join(HERE, "..", "docs", "mcu", "pinout")
OUT = os.path.join(HERE, "..", "docs", "mcu", "supply.csv")
POWER = re.compile(r"VSS|VDD|VCC|GND", re.I)
ROW = re.compile(r"^\|\s*(\d+)\s*\|\s*([^|]*?)\s*\|")
WANT = [22, 2, 3, 1, 20, 9]            # groups to include, in this column order


def pick64(path):
    pkg, pins = None, {}
    out = None
    for L in open(path, encoding="utf-8"):
        if L.startswith("# "):
            if pkg and pins and max(pins) == 64 and len(pins) == 64:
                out = out or dict(pins)
            pkg, pins = L[2:], {}
        else:
            m = ROW.match(L)
            if m:
                pins[int(m.group(1))] = m.group(2).strip() or ""
    if pkg and pins and max(pins) == 64 and len(pins) == 64:
        out = out or dict(pins)
    return out


def rail(p):
    u = p.upper()
    return "VSS" if ("VSS" in u or "GND" in u) else "VDD"


dev = {}
for p in glob.glob(os.path.join(PIN, "*.md")):
    c = os.path.splitext(os.path.basename(p))[0]
    if c == "README":
        continue
    pn = pick64(p)
    if pn:
        dev[c] = pn

groups = collections.defaultdict(list)
for c, pn in dev.items():
    sig = tuple(sorted((n, rail(pad)) for n, pad in pn.items() if POWER.search(pad)))
    groups[sig].append(c)
ordered = sorted(groups.items(), key=lambda kv: (-len(kv[1]), kv[1][0]))   # Gi by size

cols = []                                  # [(cpn, Gi)]
for gi in WANT:
    sig, cpns = ordered[gi - 1]
    for c in sorted(cpns):
        cols.append(c)

with open(OUT, "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["broche"] + cols)
    for pin in range(1, 65):
        rowcells = []
        for c in cols:
            pad = dev[c].get(pin, "")
            rowcells.append(pad if (pad and POWER.search(pad)) else "")
        w.writerow([pin] + rowcells)

print(f"wrote {OUT}: {len(cols)} CPN columns x 64 pins (groups {WANT})")
