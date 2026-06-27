/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_hid.c
 * \brief Host tests for the USB HID bootloader class: descriptors (config + HID
 *        report), the HID class control requests, that a SET_REPORT DATA payload
 *        reaches the mock flash via the image manager, that GO marks complete, and
 *        that malformed/unknown requests are rejected cleanly (stall / BL_ERR).
 */
#include "hid.h"
#include "hal.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_flash[];
extern uint8_t mock_ep0_in[]; extern uint16_t mock_ep0_in_len;
extern int     mock_stalled;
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
    usbd_device_init(&d, &hid_class);
    hid_init(&img);

    /* U1: config descriptor exposes one HID interface (class 0x03) + HID desc. */
    mock_usbd_reset_capture();
    usb_setup_t gc = { 0x80, USB_REQ_GET_DESCRIPTOR, (USB_DESC_CONFIG<<8), 0, 64 };
    usbd_device_on_setup(&d, &gc);
    CHECK(mock_ep0_in_len == 34);
    CHECK(mock_ep0_in[14] == 0x03);           /* bInterfaceClass = HID         */
    CHECK(mock_ep0_in[19] == 0x21);           /* HID functional descriptor     */
    CHECK(mock_ep0_in[29] == 0x81);           /* interrupt IN endpoint address */

    /* U2: GET_DESCRIPTOR(Report, 0x22) on the interface returns the report desc. */
    mock_usbd_reset_capture();
    usb_setup_t gr = { 0x81, USB_REQ_GET_DESCRIPTOR, (0x22<<8), 0, 64 };
    usbd_device_on_setup(&d, &gr);
    CHECK(mock_ep0_in_len >= 9);
    CHECK(mock_ep0_in[0] == 0x06);            /* Usage Page (Vendor-Defined)   */

    /* U3: GET_REPORT returns the 2-byte status report; idle = OK, not complete. */
    mock_usbd_reset_capture();
    usb_setup_t grp = { 0xA1, 0x01 /*GET_REPORT*/, 0x0300, 0, 2 };
    usbd_device_on_setup(&d, &grp);
    CHECK(mock_ep0_in_len == 2);
    CHECK(mock_ep0_in[0] == HID_STATUS_OK);   /* status OK     */
    CHECK(mock_ep0_in[1] == 0);               /* not complete  */

    /* U4: SET_IDLE and SET_PROTOCOL are accepted (no stall). */
    mock_usbd_reset_capture();
    usb_setup_t si = { 0x21, 0x0A /*SET_IDLE*/, 0, 0, 0 };
    usbd_device_on_setup(&d, &si);
    usb_setup_t sp = { 0x21, 0x0B /*SET_PROTOCOL*/, 0, 0, 0 };
    usbd_device_on_setup(&d, &sp);
    CHECK(mock_stalled == 0);

    /* U5: SET_REPORT (firmware channel) is acknowledged on EP0, then the port
     * hands the Output Report payload to hid_set_report(); a DATA report writes
     * its payload at the given absolute address via the image manager. */
    mock_usbd_reset_capture();
    usb_setup_t srep = { 0x21, 0x09 /*SET_REPORT*/, 0x0200, 0, HID_REPORT_SIZE };
    usbd_device_on_setup(&d, &srep);
    CHECK(mock_stalled == 0);

    bl_addr_t base = hal_memmap()->app_base;
    uint8_t rep[HID_REPORT_SIZE];
    memset(rep, 0, sizeof rep);
    rep[0] = HID_CMD_DATA;
    rep[1] = (uint8_t)(base);                 /* address (little-endian) */
    rep[2] = (uint8_t)(base >> 8);
    rep[3] = (uint8_t)(base >> 16);
    rep[4] = (uint8_t)(base >> 24);
    const uint16_t n = HID_REPORT_SIZE - HID_HDR_LEN;   /* 58-byte payload */
    rep[5] = (uint8_t)n;
    for (uint16_t i = 0; i < n; i++) rep[HID_HDR_LEN + i] = (uint8_t)(i * 3u + 1u);
    CHECK(hid_set_report(rep, HID_REPORT_SIZE) == BL_OK);

    /* U6: a GO report flushes the image and marks complete → jump to app. */
    CHECK(!hid_complete());
    uint8_t go[HID_REPORT_SIZE]; memset(go, 0, sizeof go); go[0] = HID_CMD_GO;
    CHECK(hid_set_report(go, HID_REPORT_SIZE) == BL_OK);
    CHECK(hid_complete());

    /* Payload landed in flash at app_base. */
    for (uint16_t i = 0; i < n; i++)
        CHECK(mock_flash[base + i] == (uint8_t)(i * 3u + 1u));

    /* U7: GET_REPORT now reports complete = 1. */
    mock_usbd_reset_capture();
    usbd_device_on_setup(&d, &grp);
    CHECK(mock_ep0_in[1] == 1);

    /* U8: malformed / unknown reports are rejected without writing. */
    uint8_t bad[HID_REPORT_SIZE]; memset(bad, 0, sizeof bad); bad[0] = 0xFF;
    CHECK(hid_set_report(bad, HID_REPORT_SIZE) != BL_OK);   /* unknown command  */
    CHECK(hid_set_report(rep, 0) != BL_OK);                 /* empty report     */
    uint8_t shortd[3] = { HID_CMD_DATA, 0, 0 };
    CHECK(hid_set_report(shortd, sizeof shortd) != BL_OK);  /* truncated header */

    /* U9: an unknown HID class request stalls EP0. */
    mock_usbd_reset_capture();
    usb_setup_t bogus = { 0x21, 0x77 /*unknown*/, 0, 0, 0 };
    usbd_device_on_setup(&d, &bogus);
    CHECK(mock_stalled > 0);

    if (g_fails == 0) printf("ALL TESTS PASSED: %d checks, 0 failures\n", g_tests);
    else { printf("FAILED: %d/%d\n", g_fails, g_tests); return 1; }
    return 0;
}
