# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# atmega649a — classic-AVR LCD family, pin-compatible group TQFP/QFN-64-2. Reuses the
# atmega328p drivers (no FAR, <=64 KB). See config/targets/avr-classic64-common.mk.
CLASSIC_PART := atmega649a
CLASSIC_BOOT := 0xE000
CLASSIC_FAR  := 0
CLASSIC_FCPU := 8000000UL
include config/targets/avr-classic64-common.mk
