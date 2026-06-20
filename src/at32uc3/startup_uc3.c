/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file startup_uc3.c \brief AVR32 entry: crt0 sets EVBA/stack and calls main(). */
#include "bl_app.h"
int main(void) { bl_main(); for (;;) { } }
