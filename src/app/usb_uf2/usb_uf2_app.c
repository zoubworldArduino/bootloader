/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file usb_uf2_app.c
 * \brief UF2 personality: enumerate as a USB mass-storage drive; the host drag-and-
 *        drops a `.uf2` file and each block is flashed via the image manager, then
 *        jump to the app. Wires the MCU-independent device stack + UF2 MSC class to
 *        the image manager; depends only on the usbd.h controller contract.
 */
#include "bl_app.h"
#include "hal.h"
#include "usbd.h"
#include "usb_device.h"
#include "uf2.h"

static uint8_t    s_page[256];
static bl_image_t s_img;
static usbd_dev_t s_dev;

static void usb_uf2_begin(void)
{
    bl_app_erase(hal_memmap());
    bl_image_begin(&s_img, s_page);
    uf2_init(&s_img);
    usbd_device_init(&s_dev, &uf2_msc_class);
    usbd_init();
    usbd_connect(true);
    hal_led(true);
}

static void usb_uf2_run(void)
{
    for (;;) {
        usbd_device_task(&s_dev);          /* enumeration / EP0 control */
        uf2_msc_task();                    /* MSC bulk-only transport (SCSI/UF2) */
        uf2_msc_on_in();                   /* data-in streaming (READ10) */
        if (uf2_complete()) {              /* whole .uf2 received → run the app */
            usbd_connect(false);
            hal_jump_to_app(hal_memmap()->app_base);
        }
    }
}

static const bl_app_t k_app_usb_uf2 = {
    .name = "usb-uf2", .begin = usb_uf2_begin, .run = usb_uf2_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_usb_uf2; }
