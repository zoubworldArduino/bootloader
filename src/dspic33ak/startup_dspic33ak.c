/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file startup_dspic33ak.c \brief dsPIC33AK (dsPIC33A core) entry. The XC-DSC crt0
 *  provides the reset vector + IVT, sets SPLIM/W15 and the data pages, then calls
 *  main(); we hand off to bl_main(). */
#include "bl_app.h"
int main(void) { bl_main(); for (;;) { } }
