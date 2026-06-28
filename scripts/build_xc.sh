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
for p in PIC16F18446 PIC16F13145 PIC16F17146 PIC16F18176 PIC16F15244 PIC16F19176 PIC16F1459 PIC16LF19176; do
  run "$p (XC8)"                 bash scripts/build_xc_pic16.sh blhex "$p"
done
run "dsPIC33CH512MP508 (XC16)"   bash scripts/build_xc_dspic.sh blhex
for d in 33AK512MC206 33AK256MC206 33AK512MC205 33AK128MC106 33AK64MC106 33AK32MC106; do
  run "dsPIC$d (XC-DSC)"         bash scripts/build_xc_dspic33ak.sh blhex "$d"
done
run "PIC32MX795F512L (XC32)"     bash scripts/build_xc_pic32.sh blhex
run "PIC32MZ2048EFH100 (XC32)"   bash scripts/build_xc_pic32mz.sh blhex
run "PIC32MK1024MCF064 (XC32)"   bash scripts/build_xc_pic32mk.sh blhex

echo "  -- XC free-mode: $fail failed"
exit "$fail"
