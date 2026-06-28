#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# build_riscv.sh — build the blhex bootloader for every 'riscv' MCU target.
# Thin wrapper over scripts/build_core.sh (see it for toolchain handling).
exec bash "$(dirname "$0")/build_core.sh" riscv
