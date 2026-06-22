# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# atmega2561 — classic-AVR TQFP/QFN-64-3 pin-compatible group. Reuses the atmega328p/2560
# drivers; see config/targets/avr-classic64-common.mk.
CLASSIC_PART := atmega2561
CLASSIC_BOOT := 0x3E000
CLASSIC_FAR  := 1
include config/targets/avr-classic64-common.mk
