/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file same53j20a.h
 * \brief ATSAME53J20A device header (Cortex-M4F, 1 MB flash, 256 KB RAM).
 *
 * Register-identical to the SAME51J20A for every block the bootloader uses
 * (SERCOM0..5, NVMCTRL U2409, PORT, GCLK, MCLK, OSCCTRL — same base addresses,
 * same bit layouts, same 1 MB flash). The only family differences are the
 * CAN0/CAN1 (SAME51) vs GMAC/SDHC1 (SAME53) peripherals, which are never touched
 * by the bootloader. We therefore reuse the SAME51 vendored CMSIS verbatim.
 */
#ifndef _SAME53J20A_H_
#define _SAME53J20A_H_

#include "same51j20a.h"   /* via -Isrc/same51/cmsis */

#endif /* _SAME53J20A_H_ */
