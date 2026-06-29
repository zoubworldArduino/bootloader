/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file pic18_regs.h
 * \brief PIC18 register-header dispatcher. The src/pic18 drivers include THIS name;
 *        it routes to the classic-engine header (PIC18F45/46K50: table + EECON) or
 *        to the modern NVM-controller families (K40/K42/Q10/Q43) by the -D__PIC18F..__
 *        part define the build passes. This keeps one driver source set serving every
 *        PIC18 part while each family's SFRs/engine come from the right header.
 */
#ifndef PIC18_REGS_H
#define PIC18_REGS_H

#if defined(__PIC18F46K50__) || defined(__PIC18F45K50__) || \
    defined(_18F46K50) || defined(_18F45K50)
#  include "pic18f46k50_regs.h"   /* classic: TBLPTR latches + EECON1/EECON2 */
#else
#  include "pic18_modern_regs.h"  /* K40 / K42 / Q10 / Q43: NVMCON controller(s) */
#endif

#endif /* PIC18_REGS_H */
