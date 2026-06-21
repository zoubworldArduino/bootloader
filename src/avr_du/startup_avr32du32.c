/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_avr32du32.c
 * \brief AVR entry. The avr-libc crt for the generic avrxmega3 architecture provides
 *        the vector table, stack and .data/.bss init and calls main(); we hand off to
 *        the shared bl_main(). Same shape as the ATmega port.
 */
#include "bl_app.h"

int main(void)
{
    bl_main();
    for (;;) { }
}
