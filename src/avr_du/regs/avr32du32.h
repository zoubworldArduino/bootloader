/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file avr32du32.h
 * \brief Device-header shim for the AVR32DU32 (modern AVR "Dx" core, AVRxt, with USB).
 *
 * avr-libc 7.3.0 (the toolchain present here) predates this part, so <avr/io.h> does
 * not know it and would #error. We pull in the low-level SFR helpers, then bypass the
 * io-header guard and include the vendored device header directly. Build the target
 * with the generic architecture (-mmcu=avrxmega3) plus -D__AVR32DU32__.
 */
#ifndef AVR32DU32_SHIM_H
#define AVR32DU32_SHIM_H

#include <avr/sfr_defs.h>
#ifndef _AVR_IO_H_
#  define _AVR_IO_H_ 1      /* bypass ioavr32du32.h's "include <avr/io.h>" guard */
#endif
#include "ioavr32du32.h"

/* Flash is mapped into the high half of the data space on modern AVR (LD/ST reach it).
 * For the 32 KB AVR32DU32 the whole flash is visible from MAPPED_PROGMEM_START. */
#ifndef MAPPED_PROGMEM_START
#  define MAPPED_PROGMEM_START 0x8000u
#endif
#ifndef PROGMEM_PAGE_SIZE
#  define PROGMEM_PAGE_SIZE 512u
#endif

#endif /* AVR32DU32_SHIM_H */
