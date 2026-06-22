# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# ATxmega32C3 — 32 KB, BOOT @ 0x8000, flash page 256 B, no FAR. TQFP/QFN-64-1 group.
XMEGA_PART := atxmega32c3
XMEGA_BOOT := 0x8000
include config/targets/atxmega-common.mk
