/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file usb_hid_app.c
 * \brief USB HID personality: enumerate as a vendor HID device (no OS driver) and
 *        let a raw-HID host tool stream the application firmware through Output
 *        Reports, then jump to it. Wires the MCU-independent device stack
 *        (usb_device) + the HID class to the image manager; depends only on the
 *        usbd.h controller contract, so it builds on any target providing a USB
 *        device-controller driver (src/<cpu>/driver/usb).
 */
#include "bl_app.h"
#include "hal.h"
#include "usbd.h"
#include "usb_device.h"
#include "hid.h"

static uint8_t    s_page[256];
static bl_image_t s_img;
static usbd_dev_t s_dev;

static void usb_hid_begin(void)
{
    bl_app_erase(hal_memmap());
    bl_image_begin(&s_img, s_page);
    hid_init(&s_img);
    usbd_device_init(&s_dev, &hid_class);
    usbd_init();
    usbd_connect(true);
    hal_led(true);
}

static void usb_hid_run(void)
{
    for (;;) {
        usbd_device_task(&s_dev);          /* enumeration + HID control transfers */
        if (hid_complete()) {              /* host sent GO → run the application */
            usbd_connect(false);
            hal_jump_to_app(hal_memmap()->app_base);
        }
    }
}

static const bl_app_t k_app_usb_hid = {
    .name = "usb-hid", .begin = usb_hid_begin, .run = usb_hid_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_usb_hid; }
