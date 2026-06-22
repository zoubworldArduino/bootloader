# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# AVR128DA48 — AVR Dx, 128 KB flash (avrxmega4), 48p-1 pin group. NVMCTRL dx variant
# (FLMAP window). See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := avr128da48
AVRX_FLASH := dx
include config/targets/avrxmega3-48p1-common.mk
