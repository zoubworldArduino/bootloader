# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# AVR64DB64 — AVR Dx, 64 KB flash, 64p-7 pin group. NVMCTRL dx variant.
# Same avr_mega0 family port as the 48p-1 group, reused verbatim.
# See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := avr64db64
AVRX_FLASH := dx
include config/targets/avrxmega3-48p1-common.mk
