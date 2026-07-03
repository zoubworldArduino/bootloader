#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# build_xc.sh — build every Microchip free-mode (XC) bootloader port. These use a
# GCC-incompatible CLI, so they live outside the gcc `make` sweep and each has a
# dedicated builder. Covers: PIC18 (XC8), dsPIC33CH (XC16), dsPIC33AK (XC-DSC) and
# PIC32-MIPS (XC32). Prints PASS/FAIL per port; exit status = number of failures.
# Mirrors the XC section of scripts/gen_supported_mcus.sh.
set -u
cd "$(dirname "$0")/.."

fail=0
run() { # <label> <cmd...>
  local label=$1; shift
  if "$@" >/dev/null 2>&1; then printf '  PASS  %s\n' "$label"
  else printf '  FAIL  %s\n' "$label"; fail=$((fail+1)); fi
}

run "PIC18F45K50 (XC8)"          bash scripts/build_xc_pic18.sh blhex
for p in PIC16F18446 PIC16F13145 PIC16F17146 PIC16F18176 PIC16F15244 PIC16F19176 \
         PIC16F1459 PIC16LF19176 PIC16F1619 PIC16F1719; do
  run "$p (XC8)"                 bash scripts/build_xc_pic16.sh blhex "$p"
done
# PIC12LF1840 is wired (EECON engine) + compiles, but blhex overflows its 256 B-class
# RAM at link (XC8 1358) — deliberately NOT in the green sweep.
for d in 33CH512MP505 33CH128MP506 33CH128MP508; do
  run "dsPIC$d (XC16)"           bash scripts/build_xc_dspic.sh blhex "$d"
done
run "dsPIC33CH512MP508 (XC16)"   bash scripts/build_xc_dspic.sh blhex
for d in 33AK512MC206 33AK256MC206 33AK512MC205 33AK128MC106 33AK64MC106 33AK32MC106; do
  run "dsPIC$d (XC-DSC)"         bash scripts/build_xc_dspic33ak.sh blhex "$d"
done
run "PIC32MX795F512L (XC32)"     bash scripts/build_xc_pic32.sh blhex
run "PIC32MZ2048EFH100 (XC32)"   bash scripts/build_xc_pic32mz.sh blhex
run "PIC32MZ2064DAH169 (XC32)"   bash scripts/build_xc_pic32mz.sh blhex 32MZ2064DAH169
run "PIC32MK1024MCF064 (XC32)"   bash scripts/build_xc_pic32mk.sh blhex
run "PIC32MK1024GPK064 (XC32)"   bash scripts/build_xc_pic32mk.sh blhex 32MK1024GPK064
run "PIC32MM0256GPM064 (XC32)"   bash scripts/build_xc_pic32mm.sh blhex 32MM0256GPM064
run "PIC32MM0064GPL036 (XC32)"   bash scripts/build_xc_pic32mm.sh blhex 32MM0064GPL036
# PIC24F/H/E + dsPIC33F/E/CK (XC16) — one representative per SFR-map family.
run "PIC24FJ128GA006 (XC16)"     bash scripts/build_xc_pic24.sh blhex 24FJ128GA006
run "PIC24HJ128GP206 (XC16)"     bash scripts/build_xc_pic24.sh blhex 24HJ128GP206
run "PIC24EP256GP206 (XC16)"     bash scripts/build_xc_pic24.sh blhex 24EP256GP206
run "dsPIC33FJ128GP706 (XC16)"   bash scripts/build_xc_dspic33f.sh blhex 33FJ128GP706
run "dsPIC33EP512GP806 (XC16)"   bash scripts/build_xc_dspic33e.sh blhex 33EP512GP806
run "dsPIC33CK64MP105 (XC16)"    bash scripts/build_xc_dspic33ck.sh blhex 33CK64MP105

echo "  -- XC free-mode: $fail failed"
exit "$fail"
