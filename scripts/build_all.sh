#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# build_all.sh — chain every per-core build (scripts/build_core.sh / build_<core>.sh),
# then the Microchip free-mode XC ports (scripts/build_xc.sh), then the host unit
# tests (`make test`). One line per target with PASS/FAIL + .text size. Exit status
# is the total number of failing groups, so CI can gate on it.
set -u
cd "$(dirname "$0")/.."

CORES="cortex-m0plus cortex-m23 cortex-m3 cortex-m4 cortex-m7 cortex-m33 avr avrxt avr32 riscv xtensa"

groups_failed=0
for c in $CORES; do
  echo "==== core: $c ===================================================="
  bash scripts/build_core.sh "$c" || groups_failed=$((groups_failed+1))
done

echo "==== Microchip free-mode (XC) ports ============================="
bash scripts/build_xc.sh || groups_failed=$((groups_failed+1))

echo "==== host unit tests (make test) ================================"
make test >/dev/null 2>&1 && echo "  PASS  host unit tests" \
  || { echo "  FAIL  host unit tests"; groups_failed=$((groups_failed+1)); }

echo
echo "================================================================="
echo "build_all: $groups_failed failing group(s)"
exit "$groups_failed"
