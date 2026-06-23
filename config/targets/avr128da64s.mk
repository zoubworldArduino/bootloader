# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# AVR128DA64S — secure variant of AVR128DA64 (same IP). avr-gcc ships no -mmcu for the
# "S" die, so build with -mmcu=avr128da64. NVMCTRL dx (FLMAP window). 64p-7 pin group.
# See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := avr128da64s
AVRX_MMCU  := avr128da64
AVRX_FLASH := dx
include config/targets/avrxmega3-48p1-common.mk
