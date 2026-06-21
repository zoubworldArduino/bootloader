/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file startup_dspic33ch.c \brief dsPIC33CH master-core entry. The XC16 crt0 sets
 *  SPLIM/stack and the data/PSV pages, then calls main(); we hand off to bl_main().
 *  The reset GOTO at PC=0 (IVT base) points at the crt0 (UNVERIFIED — no XC16 here). */
#include "bl_app.h"
int main(void) { bl_main(); for (;;) { } }
