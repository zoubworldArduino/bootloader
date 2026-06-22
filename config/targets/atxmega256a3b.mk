# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# ATxmega256A3B — 256 KB, BOOT @ 0x40000, flash page 512 B, FAR. Group 64-1.
XMEGA_PART := atxmega256a3b
XMEGA_BOOT := 0x40000
include config/targets/atxmega-common.mk
