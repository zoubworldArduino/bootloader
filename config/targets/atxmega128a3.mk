# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# ATxmega128A3 — 128 KB, BOOT @ 0x20000, flash page 512 B, FAR. Group 64-1.
XMEGA_PART := atxmega128a3
XMEGA_BOOT := 0x20000
include config/targets/atxmega-common.mk
