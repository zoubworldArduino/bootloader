/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file stk500_app.c
 * \brief STK500v2 personality: speaks the AVR068 message protocol over the
 *        configured transport, so `avrdude -c stk500v2 -P <port>` can flash this
 *        target. Wires the transport to the stk500 engine and owns bl_main()'s
 *        begin/run. Transport- and MCU-agnostic above the hal/transport contracts.
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "app_transport.h"
#include "stk500.h"

static uint8_t    s_page[512];
static bl_image_t s_img;
static stk500_t   s_eng;

static bl_status_t emit(uint8_t c) { return transport_putc(c); }

static void stk500_begin(void)
{
    bl_setup_transport();
    bl_image_begin(&s_img, s_page);
    stk500_init(&s_eng, STK500_V2, emit, &s_img);
    hal_led(true);
}

static void stk500_run(void)
{
    for (;;) {
        int c = transport_getc();
        if (c >= 0) stk500_feed(&s_eng, (uint8_t)c);
    }
}

static const bl_app_t k_app_stk500 = {
    .name = "stk500", .begin = stk500_begin, .run = stk500_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_stk500; }
