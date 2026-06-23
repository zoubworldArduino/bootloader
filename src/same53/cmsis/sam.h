/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file sam.h
 * \brief Top-level CMSIS device selector for the ATSAME53 J-package parts.
 *
 * The SAME53 is the exact sibling of the SAME51 for everything the bootloader
 * touches: identical Cortex-M4F core, identical SERCOM0..5 base addresses,
 * identical NVMCTRL U2409 flash IP, identical GCLK PCHCTRL / MCLK clocking and
 * the same 48 MHz DFLL reset clock. The two families differ only in peripherals
 * the bootloader never uses (SAME51 carries CAN0/CAN1; SAME53 swaps them for an
 * Ethernet GMAC + a second SDHC). We therefore reuse the SAME51 vendored CMSIS
 * register definitions verbatim and only carry per-flash-size device headers
 * here, selecting them by the same flash size as the matching SAME51 part:
 *   SAME53J18A = 256 KB  (= SAME51J18A header)
 *   SAME53J19A = 512 KB  (= SAME51J19A header)
 *   SAME53J20A = 1 MB    (= SAME51J20A header)
 */
#ifndef _SAM_
#define _SAM_

#if   defined(__SAME53J20A__) || defined(__ATSAME53J20A__)
  #include "same53j20a.h"
#elif defined(__SAME53J19A__) || defined(__ATSAME53J19A__)
  #include "same53j19a.h"
#elif defined(__SAME53J18A__) || defined(__ATSAME53J18A__)
  #include "same53j18a.h"
#else
  #error Library does not support the specified device
#endif

#endif /* _SAM_ */
