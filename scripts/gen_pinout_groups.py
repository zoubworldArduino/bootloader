#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
"""
Group Microchip/Atmel devices that share an (almost) identical power/ground/reset
pin map in the 64-pin and 32-pin QFP/QFN packages — i.e. parts that are pin-compatible
for VDD/GND/RESET and therefore drop-in on the same PCB power+reset layout.

For every device .atdf, for each target package, the GND/VDD(+VCC/AVDD...)/RESET pads
are classified and reduced to a signature {position -> class}. Devices with an
identical signature are grouped. Output: docs/mcu/pinmux/pinout.md.

Usage: python3 scripts/gen_pinout_groups.py [PACKS_DIR] [OUT_FILE]
"""
import os, sys, glob, xml.etree.ElementTree as ET
from collections import defaultdict

PACKS = sys.argv[1] if len(sys.argv) > 1 else \
    "/opt/microchip/mplabx/v6.30/packs/Microchip"
OUT = sys.argv[2] if len(sys.argv) > 2 else \
    os.path.join(os.path.dirname(__file__), "..", "docs", "mcu", "pinmux", "pinout.md")

# Target package families (the user asked for TQFP64 + TQFP32; include their QFP/QFN
# siblings that share the same physical pin grid).
PKG64 = ("TQFP64", "QFP64", "QFP_QFN_64", "TQFPQFN64", "QFN64", "VQFN64")
PKG32 = ("TQFP32", "QFP32", "QFP_QFN_32", "TQFPQFN32", "QFN32", "VQFN32", "QFN_32")


def classify(pad):
    """Map a pad name to a power/ground/reset class, or None if it's a signal pin."""
    u = pad.upper()
    if u.startswith("GND") or u.startswith("VSS") or u.startswith("AVSS") \
            or u.startswith("GNDANA") or u.startswith("GNDIO"):
        return "GND"
    if u.startswith(("VDD", "VCC", "AVDD", "VDDANA", "VDDIO", "VDDCORE", "VBAT", "VDDA")):
        return "PWR"
    if "RESET" in u or u in ("MCLR", "NMCLR", "MCLRN"):
        return "RST"
    return None


def device_sig(path):
    """Return (device, [(pkg, pincount, signature)]) over every pinout of the part.

    pincount = the real number of <pin> entries (SAM packages are named by pin-variant
    letter — E=32, G=48, J=64, N=100, P=128 — not 'TQFP64', so we bucket by the actual
    count). signature = frozenset((position, class)) over power/ground/reset pins only.
    """
    try:
        root = ET.parse(path).getroot()
    except ET.ParseError:
        return None, []
    dev = root.find(".//device")
    name = dev.get("name") if dev is not None else \
        os.path.splitext(os.path.basename(path))[0]
    outs = []
    for pinout in root.iter("pinout"):
        pkg = pinout.get("name")
        pins = pinout.findall("pin")
        if not pins:
            continue
        items = [(p.get("position"), classify(p.get("pad") or "")) for p in pins]
        sig = frozenset((pos, cls) for pos, cls in items if cls)
        if sig:
            outs.append((pkg, len(pins), sig))
    return name, outs


def sig_human(sig):
    """Readable 'pos:CLASS' list sorted by numeric position."""
    def k(t):
        try:
            return int(t[0])
        except (TypeError, ValueError):
            return 0
    return ", ".join(f"{p}:{c}" for p, c in sorted(sig, key=k))


def collect():
    """bucket(pincount) -> { signature -> [(device, pkg)] }, over every atdf pinout."""
    buckets = defaultdict(lambda: defaultdict(list))
    for path in glob.glob(os.path.join(PACKS, "*_DFP", "*", "atdf", "*.atdf")):
        name, outs = device_sig(path)
        if not name:
            continue
        for pkg, npins, sig in outs:
            buckets[npins][sig].append((name, pkg))
    return buckets


def _pos_list(sig, cls):
    """Sorted position numbers of a given class in a signature."""
    def k(p):
        try:
            return int(p)
        except (TypeError, ValueError):
            return 0
    return sorted((p for p, c in sig if c == cls), key=k)


def emit_bucket(npins, groups, lines):
    multi = {s: sorted(set(v)) for s, v in groups.items() if len(set(v)) >= 2}
    if not multi:
        return 0
    ordered = sorted(multi.items(), key=lambda kv: -len(set(kv[1])))
    lines.append(f"## {npins}-pin packages")
    lines.append("")
    lines.append(f"{len(groups)} distinct power/ground/reset signatures; "
                 f"**{len(multi)} shared by ≥2 devices**.")
    lines.append("")
    # --- per-package summary table: one row per group, compare at a glance -----
    lines.append("| Group | #dev | RESET@ | VDD/PWR @ | GND @ | Example device |")
    lines.append("|---|---|---|---|---|---|")
    for gi, (sig, members) in enumerate(ordered, 1):
        devs = sorted({d for d, _ in members})
        rst = ",".join(_pos_list(sig, "RST")) or "—"
        pwr = ",".join(_pos_list(sig, "PWR")) or "—"
        gnd = ",".join(_pos_list(sig, "GND")) or "—"
        lines.append(f"| {npins}p-{gi} | {len(devs)} | {rst} | {pwr} | {gnd} | {devs[0]} |")
    lines.append("")
    # --- detailed group listings ---------------------------------------------
    for gi, (sig, members) in enumerate(ordered, 1):
        devs = sorted({d for d, _ in members})
        pkgs = sorted({p for _, p in members})
        lines.append(f"### Group {npins}p-{gi} — {len(devs)} devices "
                     f"({len(sig)} power/reset pins)")
        lines.append("")
        lines.append(f"- **Package id(s):** {', '.join(pkgs)}")
        lines.append(f"- **VDD/GND/RESET map:** {sig_human(sig)}")
        lines.append(f"- **Devices:** {', '.join(devs)}")
        lines.append("")
    return len(multi)


def main():
    lines = ["# Pin-compatible device groups (VDD / GND / RESET aligned)", "",
             "Auto-generated by `scripts/gen_pinout_groups.py` from the Microchip MPLAB X",
             "DFP `.atdf` pinouts. Devices are grouped when, **within the same package",
             "(same pin count)**, their power (VDD/VCC/AVDD...), ground (GND/VSS) and reset",
             "(RESET/MCLR) pins fall on the **exact same physical pin positions** — i.e.",
             "they are drop-in pin-compatible for the board power+reset layout (signal pins",
             "are ignored). Useful to pick one reference board per group.", "",
             "Buckets are by **actual pin count**, not package-name string — SAM parts name",
             "their pinout by pin-variant letter (E=32, G=48, J=64, N=100, P=128), so they",
             "are grouped here alongside the TQFP/QFN-named AVR/PIC parts. All families whose",
             "`.atdf` carries a `<pinout>` are covered (AVR + the full SAM line + PIC32C);",
             "classic PIC/PIC32 keep pin data in EDC `.PIC` files (no positions), absent here.",
             ""]
    buckets = collect()
    total = 0
    for npins in sorted(buckets):
        total += emit_bucket(npins, buckets[npins], lines)
    lines.insert(13, f"\n**{total} pin-compatible groups across "
                     f"{len(buckets)} pin-count buckets.**\n")
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("\n".join(lines) + "\n")
    print("wrote", OUT, "—", total, "groups,", len(buckets), "buckets")


if __name__ == "__main__":
    main()
