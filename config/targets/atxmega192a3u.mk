# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# ATxmega192A3U — 192 KB, BOOT @ 0x30000, flash page 512 B, FAR. USB. Group 64-1.
XMEGA_PART := atxmega192a3u
XMEGA_BOOT := 0x30000
include config/targets/atxmega-common.mk
