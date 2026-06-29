/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file startup_pic24.c \brief PIC24F/H/E entry. The XC16 crt0 sets SPLIM/stack and
 *  the data/PSV pages, then calls main(); we hand off to bl_main(). The reset GOTO at
 *  PC=0 points at the crt0. Single-core (unlike the dual-core dsPIC33CH). */
#include "bl_app.h"
int main(void) { bl_main(); for (;;) { } }
