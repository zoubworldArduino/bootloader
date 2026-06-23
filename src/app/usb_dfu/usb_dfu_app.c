/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file usb_dfu_app.c
 * \brief USB DFU personality: enumerate as a DFU 1.1 device and let `dfu-util -D`
 *        flash the application, then jump to it. Wires the MCU-independent device
 *        stack (usb_device) + the DFU class to the image manager; depends only on
 *        the usbd.h controller contract, so it builds on any target that provides a
 *        USB device-controller driver (src/<cpu>/driver/usb).
 */
#include "bl_app.h"
#include "hal.h"
#include "usbd.h"
#include "usb_device.h"
#include "dfu.h"

static uint8_t    s_page[256];
static bl_image_t s_img;
static usbd_dev_t s_dev;

static void usb_dfu_begin(void)
{
    bl_app_erase(hal_memmap());
    bl_image_begin(&s_img, s_page);
    dfu_init(&s_img);
    usbd_device_init(&s_dev, &dfu_class);
    usbd_init();
    usbd_connect(true);
    hal_led(true);
}

static void usb_dfu_run(void)
{
    for (;;) {
        usbd_device_task(&s_dev);          /* enumeration + DFU control transfers */
        if (dfu_complete()) {              /* host finished the download → run app */
            usbd_connect(false);
            hal_jump_to_app(hal_memmap()->app_base);
        }
    }
}

static const bl_app_t k_app_usb_dfu = {
    .name = "usb-dfu", .begin = usb_dfu_begin, .run = usb_dfu_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_usb_dfu; }
