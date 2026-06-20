/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file blhex_pipe.c
 * \brief Interop harness: feed blhex lines from stdin into the firmware blhex
 *        engine (mock HAL) and report the resulting flash + jump. Lets the Python
 *        uploader's output be checked against the C implementation end-to-end.
 */
#include "blhex.h"
#include "hal.h"
#include <stdio.h>

extern uint8_t  mock_flash[];
extern uint32_t mock_jump_addr;

static bl_status_t sink(uint8_t c) { (void)c; return BL_OK; }   /* drop replies */

int main(void)
{
    blhex_t b; bl_image_t img; uint8_t page[64];
    bl_image_begin(&img, page);
    blhex_init(&b, sink, &img);

    int c;
    while ((c = getchar()) != EOF) blhex_feed(&b, (uint8_t)c);

    printf("jump=0x%08X flash@2000=", mock_jump_addr);
    for (int i = 0; i < 8; i++) printf("%02X", mock_flash[0x2000 + i]);
    printf("\n");
    return 0;
}
