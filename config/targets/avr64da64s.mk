# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# AVR64DA64S — secure variant of AVR64DA64 (same IP). avr-gcc ships no -mmcu for the
# "S" die, so build with -mmcu=avr64da64. NVMCTRL dx variant. 64p-7 pin group.
# See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := avr64da64s
AVRX_MMCU  := avr64da64
AVRX_FLASH := dx
include config/targets/avrxmega3-48p1-common.mk
