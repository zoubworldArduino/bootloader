# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# AVR64DB48 — AVR Dx, 64 KB flash, 48p-1 pin group. NVMCTRL dx variant.
# See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := avr64db48
AVRX_FLASH := dx
include config/targets/avrxmega3-48p1-common.mk
