/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file xmodem_app.c
 * \brief xmodem personality: receive a raw image over the XMODEM protocol on a
 *        byte transport (USART by default). Wires the config-selected transport to
 *        the XMODEM engine. bl_main() (src/core) owns the trigger/jump flow and
 *        calls begin()/run().
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "app_transport.h"
#include "xmodem.h"

static uint8_t    s_page[64];
static bl_image_t s_img;
static xmodem_t   s_eng;

static bl_status_t emit(uint8_t c) { return transport_putc(c); }

static void xmodem_app_begin(void)
{
    bl_app_erase(hal_memmap());        /* clear the app region before programming */
    bl_image_begin(&s_img, s_page);
    bl_setup_transport();              /* USART or I2C, per config */
    xmodem_init(&s_eng, XMODEM, emit, &s_img);
    xmodem_start(&s_eng);              /* send 'C' to request CRC mode */
    hal_led(true);
}

static void xmodem_app_run(void)
{
    for (;;) {
        int c = transport_getc();
        if (c < 0) continue;
        if (xmodem_feed(&s_eng, (uint8_t)c) == BL_OK) {   /* BL_OK == EOT */
            hal_jump_to_app(hal_memmap()->app_base);      /* no return on hardware */
            return;
        }
    }
}

static const bl_app_t k_app_xmodem = {
    .name = "xmodem", .begin = xmodem_app_begin, .run = xmodem_app_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_xmodem; }
