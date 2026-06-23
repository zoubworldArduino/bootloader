/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_dfu.c
 * \brief Host tests for the USB DFU class: descriptors, the download state machine,
 *        and that DNLOAD blocks reach the mock flash via the image manager.
 */
#include "dfu.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];
extern uint8_t mock_ep0_in[]; extern uint16_t mock_ep0_in_len;
void mock_usbd_reset_capture(void);

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if(!(c)){g_fails++; printf("  FAIL %s:%d %s\n",__FILE__,__LINE__,#c);} } while(0)

static uint8_t page[64];

int main(void)
{
    bl_image_t img;
    bl_app_erase(hal_memmap());
    bl_image_begin(&img, page);

    usbd_dev_t d;
    usbd_device_init(&d, &dfu_class);
    dfu_init(&img);

    /* U1: config descriptor exposes the DFU interface (class 0xFE). */
    mock_usbd_reset_capture();
    usb_setup_t gc = { 0x80, USB_REQ_GET_DESCRIPTOR, (USB_DESC_CONFIG<<8), 0, 64 };
    usbd_device_on_setup(&d, &gc);
    CHECK(mock_ep0_in_len == 27);
    CHECK(mock_ep0_in[14] == 0xFE);           /* bInterfaceClass = DFU */
    CHECK(mock_ep0_in[19] == 0x21);           /* DFU functional descriptor */

    /* U2: GETSTATUS in idle returns 6 bytes, status OK, state dfuIDLE(2). */
    mock_usbd_reset_capture();
    usb_setup_t gs = { 0xA1, 3 /*GETSTATUS*/, 0, 0, 6 };
    usbd_device_on_setup(&d, &gs);
    CHECK(mock_ep0_in_len == 6);
    CHECK(mock_ep0_in[0] == 0x00);            /* bStatus OK */
    CHECK(mock_ep0_in[4] == 2);               /* bState dfuIDLE */

    /* U3: download two 64-byte blocks → they land in flash at app_base. */
    uint8_t blk0[64], blk1[64];
    for (int i = 0; i < 64; i++) { blk0[i] = (uint8_t)(i+1); blk1[i] = (uint8_t)(0x80+i); }
    usb_setup_t dn = { 0x21, 1 /*DNLOAD*/, 0, 0, 64 };  /* wValue=block 0 */
    usbd_device_on_setup(&d, &dn);
    CHECK(dfu_write(0, blk0, 64) == BL_OK);
    dn.wValue = 1;
    usbd_device_on_setup(&d, &dn);
    CHECK(dfu_write(1, blk1, 64) == BL_OK);

    /* U4: zero-length DNLOAD ends the transfer (manifest); image flushed. */
    usb_setup_t dn0 = { 0x21, 1, 2, 0, 0 };
    usbd_device_on_setup(&d, &dn0);
    CHECK(dfu_complete());

    bl_addr_t base = hal_memmap()->app_base;
    CHECK(memcmp(&mock_flash[base], blk0, 64) == 0);       /* block 0 written */
    CHECK(memcmp(&mock_flash[base + 64], blk1, 64) == 0);  /* block 1 written */

    /* U5: GETSTATUS after end advances toward manifest state. */
    mock_usbd_reset_capture();
    usbd_device_on_setup(&d, &gs);
    CHECK(mock_ep0_in[4] == 7 || mock_ep0_in[4] == 6);     /* dfuMANIFEST(-SYNC) */

    if (g_fails == 0) printf("ALL TESTS PASSED: %d checks, 0 failures\n", g_tests);
    else { printf("FAILED: %d/%d\n", g_fails, g_tests); return 1; }
    return 0;
}
