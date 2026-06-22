# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# ATxmega384C3 — 384 KB, BOOT @ 0x60000, flash page 512 B, FAR. USB. Group 64-1.
XMEGA_PART := atxmega384c3
XMEGA_BOOT := 0x60000
include config/targets/atxmega-common.mk
