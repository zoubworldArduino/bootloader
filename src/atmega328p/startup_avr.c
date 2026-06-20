/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file startup_avr.c
 * \brief AVR entry. avr-libc's crt provides vectors + stack + .data/.bss init and
 *        calls main(); we just hand off to the shared bl_main().
 */
#include "bl_app.h"

int main(void)
{
    bl_main();
    for (;;) { }
}
