# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# AVR64DA48S — secure variant of AVR64DA48 (same IP). avr-gcc ships no -mmcu for the
# "S" die, so build with -mmcu=avr64da48. NVMCTRL dx. 48p-1 pin group.
# See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := avr64da48s
AVRX_MMCU  := avr64da48
AVRX_FLASH := dx
include config/targets/avrxmega3-48p1-common.mk
