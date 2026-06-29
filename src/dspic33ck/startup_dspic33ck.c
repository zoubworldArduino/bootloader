/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file startup_dspic33ck.c \brief dsPIC33CK entry. The XC16 crt0 sets SPLIM/stack and
 *  the data/PSV pages from the reset GOTO at PC=0, then calls main(); we hand off to
 *  bl_main(). Single-core (no master/slave). */
#include "bl_app.h"
int main(void) { bl_main(); for (;;) { } }
