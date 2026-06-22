# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# ATmega1609 — megaAVR-0, 16 KB flash, 48p-1 pin group. NVMCTRL mega0 variant.
# See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := atmega1609
AVRX_FLASH := mega0
include config/targets/avrxmega3-48p1-common.mk
