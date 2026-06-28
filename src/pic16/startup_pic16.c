/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_pic16.c
 * \brief PIC16F1 entry. XC8's runtime (crt0) sets up the stack, clears RAM,
 *        initialises .data and calls main(); we just hand off to the shared
 *        bl_main(). The reset vector (0x0000) and the bootloader's flash placement
 *        are arranged by the XC8 linker via -mcpu/-mdfp; there is no Cortex-style
 *        vector relocation on this core.
 */
#include "bl_app.h"

int main(void)
{
    bl_main();
    for (;;) { }
}
