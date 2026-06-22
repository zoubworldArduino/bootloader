# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# ATxmega64A3U — 64 KB, BOOT @ 0x10000, flash page 256 B, FAR. USB part. Group 64-1.
XMEGA_PART := atxmega64a3u
XMEGA_BOOT := 0x10000
include config/targets/atxmega-common.mk
