# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# ATmega3209 — megaAVR-0, 32 KB flash, 48p-1 pin group. NVMCTRL mega0 variant.
# See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := atmega3209
AVRX_FLASH := mega0
include config/targets/avrxmega3-48p1-common.mk
