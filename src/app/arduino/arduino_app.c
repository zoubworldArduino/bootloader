/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file arduino_app.c
 * \brief Arduino-like personality: SAM-BA monitor over USART (bossac-compatible
 *        family). Wires the SERCOM USART transport to the samba protocol and owns
 *        the top-level bl_main() flow.
 */
#include "bl_app.h"
#include "hal.h"
#include "transport.h"
#include "bl_protocol.h"
#include "app_transport.h"
#include "samba.h"

static uint8_t    s_page[64];
static bl_image_t s_img;
static samba_t    s_mon;

static bl_status_t emit(uint8_t c) { return transport_putc(c); }

static void arduino_begin(void)
{
    bl_setup_transport();          /* USART or I2C, per config */
    bl_image_begin(&s_img, s_page);
    samba_init(&s_mon, emit, &s_img);
    hal_led(true);
}

static void arduino_run(void)
{
    for (;;) {
        int c = transport_getc();
        if (c >= 0) samba_feed(&s_mon, (uint8_t)c);
    }
}

static const bl_app_t k_app_arduino = {
    .name = "arduino", .begin = arduino_begin, .run = arduino_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_arduino; }
/* bl_main() lives in src/core/bl_main.c (shared by all personalities). */
