# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# atmega128a — classic-AVR TQFP/QFN-64-3 pin-compatible group. Reuses the atmega328p/2560
# drivers; see config/targets/avr-classic64-common.mk.
CLASSIC_PART := atmega128a
CLASSIC_BOOT := 0x1E000
CLASSIC_FAR  := 1
include config/targets/avr-classic64-common.mk
