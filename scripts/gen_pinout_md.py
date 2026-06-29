#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
"""
Generate per-product (CPN) pinout tables from the Microchip MPLAB X DFP packs.

Output: docs/mcu/pinout/<CPN>.md, one file per device, with ONE section per
package the device offers, each section a table:

    # <Package>
    | broche | pin | alt 1 | alt 2 | ... |
    |--------|-----|-------|-------|-----|
    | 1      | PA00| EXTINT0 | SERCOM1/PAD0 | ... |
    | ...    | ... | ...   | ...   | ... |

  - "broche" = pin position number in that package
  - "pin"    = pad / pad-name (PA00, RC6, VDD, ...)
  - alt N    = the peripheral / alternate functions multiplexed on that pad
  - power / ground pads (VDD, VSS, GND, ...) carry no alt functions.

Two Microchip data sources are read (Microchip parts are the only ones in the
repo that ship a pin database):

  * ATDF  (SAM / PIC32-ARM: SAMC/D/E/L, SAMV71, PIC32CM/CK/CZ/CX, dsPIC33AK).
           <pinout name="PKG"><pin position= pad=>  -> packages + positions
           <instance name="SERCOMx"><signals><signal group= index= pad=>
                                                    -> instance-qualified alt funcs
  * EDC .PIC (PIC16/PIC18/dsPIC33C/PIC32-MIPS MX/MZ/MK). A single representative
           <edc:PinList> per file; <edc:Pin> blocks in pin-position order, each a
           list of <edc:VirtualPin> (first = pad name, rest = alt functions).
           EDC carries only one package's pinout (Microchip does not enumerate
           the package set there); the section heading uses the PinList desc when
           present, else "<N>-pin".

Scope (driven by the project's build targets):
  * FULL family expansion (every device in the pack) for the SAM, PIC32-ARM,
    PIC32-MIPS and dsPIC33 families our targets touch.
  * The specific AVR 8-bit and 8-bit-PIC CPNs that are build targets (these
    families are huge and already covered pack-wide under docs/mcu/pinmux/).

Idempotent: rewrites docs/mcu/pinout/ from scratch on every run.

Usage: python3 scripts/gen_pinout_md.py [PACKS_DIR] [OUT_DIR]
"""
import os
import re
import sys
import glob
import xml.etree.ElementTree as ET
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
PACKS = sys.argv[1] if len(sys.argv) > 1 else \
    "/opt/microchip/mplabx/v6.30/packs/Microchip"
OUT = sys.argv[2] if len(sys.argv) > 2 else \
    os.path.join(REPO, "docs", "mcu", "pinout")

EDC_NS = "{http://crownking/edc}"

# ---- scope -----------------------------------------------------------------
# Packs whose every device gets a per-CPN pinout file (full family expansion).
EXPAND_PACKS = [
    "SAMC21_DFP", "SAMD20_DFP", "SAMD21_DFP",
    "SAME51_DFP", "SAME53_DFP", "SAME54_DFP",
    "SAML11_DFP", "SAML21_DFP", "SAML22_DFP", "SAMV71_DFP",
    "PIC32CK-SG_DFP", "PIC32CM-LE_DFP", "PIC32CM-MC_DFP",
    "PIC32CM-LS_DFP", "PIC32CM-PL_DFP",
    "PIC32CX-SG61_DFP", "PIC32CZ-CA80_DFP",
    "dsPIC33AK-MC_DFP", "dsPIC33CH-MP_DFP",
    "PIC32MX_DFP", "PIC32MZ-EF_DFP", "PIC32MK-MC_DFP",
    # 8-bit PIC + PIC24 — FULL family expansion (every device in the pack), per
    # Pierre 2026-06-29 ("toutes les pinout des pic12/16/18/24").
    "PIC10-12Fxxx_DFP", "PIC12-16Cxxx_DFP", "PIC12-16F1xxx_DFP",
    "PIC16F1xxxx_DFP", "PIC16Fxxx_DFP",
    "PIC18Cxxx_DFP", "PIC18F-J_DFP", "PIC18F-K_DFP", "PIC18F-Q_DFP", "PIC18Fxxxx_DFP",
    "PIC24F-DA-GB_DFP", "PIC24F-GA-GB_DFP", "PIC24F-GC_DFP", "PIC24F-GL-GU_DFP",
    "PIC24F-GP-GU_DFP", "PIC24F-KA-KL-KM_DFP", "PIC24F-MC_DFP",
]

# Individual CPNs built by the dedicated XC8/XC16 build scripts (8-bit PIC are
# NOT family-expanded — only the parts we build).
XC_BUILT = [
    "PIC16F13145", "PIC16F15244", "PIC16F17146", "PIC16F18176", "PIC16F18446",
    "PIC18F45K50", "PIC18F46K50",
    "DSPIC33CH512MP508", "DSPIC33AK512MC206",
    "PIC32MX795F512L", "PIC32MZ2048EFH100", "PIC32MK1024MCF064",
]

# Non-Microchip build targets: no pinout database exists in the repo for these.
NON_MICROCHIP = {
    "stm32f103c8": "STMicroelectronics STM32F1",
    "stm32f405rg": "STMicroelectronics STM32F4",
    "stm32g431": "STMicroelectronics STM32G4",
    "mk64fn1m0vll12": "NXP Kinetis MK64",
    "mk66fn2m0vmd18": "NXP Kinetis MK66",
    "nrf52840": "Nordic nRF52840",
    "tm4c123": "TI TM4C123",
    "ra4m1": "Renesas RA4M1",
    "ch32v307": "WCH CH32V307",
    "gd32vf103": "GigaDevice GD32VF103",
    "esp32": "Espressif ESP32",
    "esp32s3": "Espressif ESP32-S3",
    "esp32c3": "Espressif ESP32-C3",
    "rp2040": "Raspberry Pi RP2040",
    "efm32gg990": "Silicon Labs EFM32GG",
}

# Generic family-alias .mk names (not a single CPN); the real parts are emitted
# via family expansion of their pack, so don't flag these as "no data".
TARGET_ALIASES = {
    "dspic33ak": "dsPIC33AK-MC family (see DSPIC33AK*.md)",
    "dspic33ch": "dsPIC33CH-MP family (see DSPIC33CH*.md)",
}

POWER_RE = re.compile(
    r"^(V?(DD|SS|CC|EE|BAT|REF|CAP|CORE|DDIO|DDANA|DDCORE|DDIN|DDOUT|DDPLL|"
    r"DDA|SSA|DDIOA|DDIOB|USB|BUS|REFP|REFN|REFH|REFL|RTC)"
    r"|GND|GNDANA|AVDD|AVSS|DVDD|DVSS|U?VDD|U?VSS|VPP|NC|XOUT|XIN|"
    r"XOUT32|XIN32)", re.I)


# ---- ATDF ------------------------------------------------------------------
def parse_atdf(path):
    """Return (name, [(pkg, [(pos, pad)])], {pad: [alt,...]}) or None (no pinout)."""
    try:
        root = ET.parse(path).getroot()
    except ET.ParseError:
        return None
    dev = root.find(".//device")
    name = dev.get("name") if dev is not None else \
        os.path.splitext(os.path.basename(path))[0]

    packages = []
    for po in root.iter("pinout"):
        pins = [(p.get("position") or "", p.get("pad"))
                for p in po.findall("pin") if p.get("pad")]
        if pins:
            packages.append((po.get("name") or name, pins))
    if not packages:
        return None

    funcs = defaultdict(list)
    for inst in root.iter("instance"):
        iname = inst.get("name") or ""
        for sig in inst.iter("signal"):
            pad = sig.get("pad")
            if not pad:
                continue
            grp = sig.get("group") or ""
            idx = sig.get("index")
            core = grp + (idx if idx not in (None, "") else "")
            if not core:
                core = sig.get("function") or iname
            if not core:
                continue
            label = (iname + "/" + core) if re.search(r"\d", iname) else core
            if label not in funcs[pad]:
                funcs[pad].append(label)
    return name, packages, dict(funcs)


# ---- EDC -------------------------------------------------------------------
def parse_edc(path):
    """Return (name, [(pkg, [(pos, pad)])], {pad: [alt,...]}) or None."""
    try:
        root = ET.parse(path).getroot()
    except ET.ParseError:
        return None
    name = root.get(EDC_NS + "name") or \
        os.path.splitext(os.path.basename(path))[0]

    pinlist = root.find(".//" + EDC_NS + "PinList")
    if pinlist is None:
        return None
    pins = pinlist.findall(EDC_NS + "Pin")
    if not pins:
        return None

    funcs = {}
    rows = []
    for pos, pin in enumerate(pins, 1):
        vps = [vp.get(EDC_NS + "name")
               for vp in pin.findall(EDC_NS + "VirtualPin")
               if vp.get(EDC_NS + "name")]
        if not vps:
            continue
        pad = vps[0]
        rows.append((str(pos), pad))
        alts = vps[1:]
        funcs.setdefault(pad, [])
        for a in alts:
            if a not in funcs[pad]:
                funcs[pad].append(a)

    desc = pinlist.get(EDC_NS + "desc") or ""
    desc = re.sub(r"\.\s+", " ", desc).replace(name, "").strip(" .")
    desc = re.sub(r"\s+", " ", desc) or f"{len(rows)}-pin"
    return name, [(desc, rows)], funcs


def edc_all_pins(path):
    """List of per-pin [VirtualPin names] from the EDC PinList."""
    try:
        root = ET.parse(path).getroot()
    except ET.ParseError:
        return []
    pinlist = root.find(".//" + EDC_NS + "PinList")
    if pinlist is None:
        return []
    return [[vp.get(EDC_NS + "name")
             for vp in pin.findall(EDC_NS + "VirtualPin")
             if vp.get(EDC_NS + "name")]
            for pin in pinlist.findall(EDC_NS + "Pin")]


# ---- markdown --------------------------------------------------------------
def is_power(pad):
    return bool(POWER_RE.match(pad)) and pad.upper() not in ()


def device_md(name, packages, funcs):
    # Per spec the only `#` headings are packages; the CPN is the file name.
    out = [f"<!-- generated by scripts/gen_pinout_md.py -->",
           f"**{name}** — pinout (one section per package)", ""]
    for pkg, pins in packages:
        # alt column count for this package
        ncol = max((len(funcs.get(pad, [])) for _, pad in pins), default=0)
        out.append(f"# {pkg}")
        out.append("")
        hdr = ["broche", "pin"] + [f"alt {i + 1}" for i in range(ncol)]
        out.append("| " + " | ".join(hdr) + " |")
        out.append("|" + "|".join(["---"] * len(hdr)) + "|")
        for pos, pad in pins:
            alts = funcs.get(pad, [])
            if is_power(pad) and not alts:
                cells = ["—"] * ncol
            else:
                cells = list(alts) + [""] * (ncol - len(alts))
            out.append("| " + " | ".join([pos, pad] + cells) + " |")
        out.append("")
    return "\n".join(out)


# ---- device index ----------------------------------------------------------
def build_index():
    """upper(CPN) -> {'atdf': path, 'edc': path, 'pack': pack}."""
    idx = {}
    for kind, pat in (("atdf", "atdf/*.atdf"), ("edc", "edc/*.PIC")):
        for p in glob.glob(os.path.join(PACKS, "*_DFP", "**", pat),
                           recursive=True):
            key = os.path.splitext(os.path.basename(p))[0].upper()
            rel = os.path.relpath(p, PACKS)
            pack = rel.split(os.sep)[0]
            d = idx.setdefault(key, {"pack": pack})
            d.setdefault(kind, p)
            d["pack"] = pack
    return idx


def resolve(idx, cpn):
    """Match a build-target name (any case, maybe missing AT prefix)."""
    u = cpn.upper()
    for cand in (u, "AT" + u):
        if cand in idx:
            return cand
    return None


def parse_device(entry):
    """Prefer ATDF-with-pinout, else EDC. Return parse tuple or None + reason."""
    if "atdf" in entry:
        r = parse_atdf(entry["atdf"])
        if r:
            name, packages, funcs = r
            # Some ATDF (e.g. dsPIC33AK) give packages/positions but carry no
            # <signal> alt data — backfill alt functions from the EDC PinList.
            # Match by name (the port pad name is one of the EDC VirtualPins),
            # which is robust to pin-count / ordering differences between the two.
            if not any(funcs.values()) and "edc" in entry:
                atdf_pads = {pad for _pkg, pins in packages for _pos, pad in pins}
                filled = False
                for vps in edc_all_pins(entry["edc"]):
                    here = [v for v in vps if v in atdf_pads]
                    alts = [v for v in vps if v not in here]
                    for pad in here:
                        lst = funcs.setdefault(pad, [])
                        for a in alts:
                            if a not in lst:
                                lst.append(a)
                                filled = True
                if filled:
                    return (name, packages, funcs), "ATDF+EDC"
            return r, "ATDF"
    if "edc" in entry:
        r = parse_edc(entry["edc"])
        if r:
            return r, "EDC"
    return None, "no-pinout"


# ---- main ------------------------------------------------------------------
def main():
    idx = build_index()

    # Collect the set of canonical CPN keys to emit.
    selected = {}                 # key -> entry
    for key, entry in idx.items():
        if entry.get("pack") in EXPAND_PACKS:
            selected[key] = entry
    for cpn in XC_BUILT:
        k = resolve(idx, cpn)
        if k:
            selected[k] = idx[k]

    # config/targets seeds (so every Microchip .mk target gets a file, incl. AVR)
    target_dir = os.path.join(REPO, "config", "targets")
    seed_unresolved = []
    for mk in sorted(glob.glob(os.path.join(target_dir, "*.mk"))):
        cpn = os.path.splitext(os.path.basename(mk))[0]
        if cpn.endswith("-common"):
            continue
        if cpn in NON_MICROCHIP or cpn in TARGET_ALIASES:
            continue
        k = resolve(idx, cpn)
        if k:
            selected[k] = idx[k]
        else:
            seed_unresolved.append(cpn)

    os.makedirs(OUT, exist_ok=True)
    # wipe stale generated md (keep README handled below)
    for old in glob.glob(os.path.join(OUT, "*.md")):
        if os.path.basename(old) != "README.md":
            os.remove(old)

    by_pack = defaultdict(list)   # pack -> [(name, source)]
    skipped = []                  # (key, pack, reason)
    pads_only = []                # (name, pack): file written but no alt data
    n_atdf = n_edc = 0
    for key in sorted(selected):
        entry = selected[key]
        parsed, src = parse_device(entry)
        if not parsed:
            skipped.append((key, entry.get("pack", "?"), src))
            continue
        name, packages, funcs = parsed
        with open(os.path.join(OUT, name + ".md"), "w") as f:
            f.write(device_md(name, packages, funcs) + "\n")
        if not any(funcs.values()):
            pads_only.append((name, entry.get("pack", "?")))
        by_pack[entry["pack"]].append((name, src))
        if src.startswith("ATDF"):
            n_atdf += 1
        else:
            n_edc += 1

    write_index(by_pack, skipped, seed_unresolved, pads_only, n_atdf, n_edc)
    print(f"wrote {n_atdf + n_edc} CPN files (ATDF={n_atdf}, EDC={n_edc}) "
          f"to {OUT}; {len(skipped)} skipped (no pinout), "
          f"{len(pads_only)} pads-only (no alt data).")


def write_index(by_pack, skipped, seed_unresolved, pads_only, n_atdf, n_edc):
    total = n_atdf + n_edc
    lines = [
        "# Per-product pinout tables", "",
        "Auto-generated by `scripts/gen_pinout_md.py` from the Microchip MPLAB X",
        f"DFP packs (`{PACKS}`). One file per CPN, one `#` section per package, each",
        "a table `| broche | pin | alt 1 | ... |` (pin position, pad name, muxed",
        "peripheral / alternate functions). Power and ground pads carry no alt set.",
        "",
        f"**{total} CPN files** — {n_atdf} from ATDF (`<pinout>`/`<signal>`), "
        f"{n_edc} from EDC `.PIC` (`<edc:PinList>`).", "",
        "## Devices by family", "",
    ]
    for pack in sorted(by_pack):
        devs = sorted(by_pack[pack])
        srcs = {s for _, s in devs}
        tag = "/".join(sorted(srcs))
        lines.append(f"### {pack} ({len(devs)} devices, {tag})")
        lines.append("")
        lines.append(", ".join(f"[{n}]({n}.md)" for n, _ in devs))
        lines.append("")

    lines += ["## No vendor pinout data available "
              "(needs external datasheet/pack)", "",
              "These build targets have no pin database in the repo "
              "(non-Microchip silicon, or no DFP pack installed):", ""]
    for cpn, vendor in sorted(NON_MICROCHIP.items()):
        lines.append(f"- `{cpn}` — {vendor}")
    for cpn in sorted(seed_unresolved):
        lines.append(f"- `{cpn}` — Microchip part, no matching DFP pack installed")
    lines.append("")
    lines += ["### Generic family-alias targets (covered by expansion above)", ""]
    for cpn, note in sorted(TARGET_ALIASES.items()):
        lines.append(f"- `{cpn}` — {note}")
    lines.append("")

    if pads_only:
        lines += ["## Pads only — no alt-function data in the pack", "",
                  "Files were written with pin position and pad name, but the pack "
                  "carries no muxable-function data (no ATDF `<signal>` and no EDC "
                  "alternate VirtualPins):", ""]
        for name, pack in sorted(pads_only):
            lines.append(f"- `{name}` ({pack})")
        lines.append("")

    if skipped:
        lines += ["## Selected devices skipped (no usable pinout in pack)", ""]
        for key, pack, reason in sorted(skipped):
            lines.append(f"- `{key}` ({pack}) — {reason}")
        lines.append("")

    with open(os.path.join(OUT, "README.md"), "w") as f:
        f.write("\n".join(lines))


if __name__ == "__main__":
    main()
