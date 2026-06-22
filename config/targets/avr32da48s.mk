# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
# AVR32DA48S — secure variant of AVR32DA48 (same IP). avr-gcc ships no -mmcu for the
# "S" die, so build with -mmcu=avr32da48. NVMCTRL dx. 48p-1 pin group.
# See config/targets/avrxmega3-48p1-common.mk.
AVRX_PART  := avr32da48s
AVRX_MMCU  := avr32da48
AVRX_FLASH := dx
include config/targets/avrxmega3-48p1-common.mk
