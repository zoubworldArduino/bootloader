/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file startup_pic32mk.c \brief PIC32MK1024MCF064 (MIPS32 microAptiv/M-class)
 *  entry. XC32 supplies the crt0 + the MIPS reset vector at boot flash 0xBFC00000
 *  (sets SP/GP, copies .data, clears .bss, then calls main); we hand off to
 *  bl_main(). Like the AVR/MX/MZ ports we let the toolchain own startup for a
 *  toolchain-verified build. */
#include "bl_app.h"
int main(void) { bl_main(); for (;;) { } }
