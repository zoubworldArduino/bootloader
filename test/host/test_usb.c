/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_usb.c
 * \brief Host unit tests for the USB device enumeration core (usb_device.c) against
 *        the mock controller. No hardware.
 */
#include "usb_device.h"
#include <stdio.h>
#include <string.h>

extern uint8_t  mock_ep0_in[]; extern uint16_t mock_ep0_in_len;
extern uint8_t  mock_address;  extern int mock_stalled, mock_open_n;
void mock_usbd_reset_capture(void);
void mock_usbd_set_setup(const uint8_t *s8);
void mock_usbd_push(usbd_event_kind_t k, uint8_t ep);

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if(!(c)){g_fails++; printf("  FAIL %s:%d %s\n",__FILE__,__LINE__,#c);} } while(0)

/* A tiny test class: an 18-byte device descriptor + a 1-string. */
static const uint8_t dev_desc[18] = {
    18, USB_DESC_DEVICE, 0x00,0x02, 0,0,0, 64,
    0xEB,0x03, 0x01,0x00, 0,0, 0,0,0, 1
};
static int configured_cfg = -1;
static const uint8_t *t_get_desc(uint8_t type, uint8_t idx, uint16_t *len)
{ (void)idx; if (type == USB_DESC_DEVICE){ *len = sizeof dev_desc; return dev_desc;} *len=0; return 0; }
static void t_configured(uint8_t cfg) { configured_cfg = cfg; }
static const usbd_class_t t_class = { t_get_desc, 0, t_configured, 0 };

static void feed(usbd_dev_t *d, uint8_t bmRT, uint8_t bReq, uint16_t val, uint16_t idx, uint16_t len)
{
    usb_setup_t s = { bmRT, bReq, val, idx, len };
    mock_ep0_in_len = 0; mock_stalled = 0;
    usbd_device_on_setup(d, &s);
}

int main(void)
{
    usbd_dev_t d;
    usbd_device_init(&d, &t_class);

    /* U1: GET_DESCRIPTOR(DEVICE) returns the 18-byte descriptor on EP0 IN. */
    feed(&d, 0x80, USB_REQ_GET_DESCRIPTOR, (USB_DESC_DEVICE << 8), 0, 18);
    CHECK(mock_ep0_in_len == 18);
    CHECK(memcmp(mock_ep0_in, dev_desc, 18) == 0);

    /* U2: GET_DESCRIPTOR truncates to wLength (host asks for only 8). */
    feed(&d, 0x80, USB_REQ_GET_DESCRIPTOR, (USB_DESC_DEVICE << 8), 0, 8);
    CHECK(mock_ep0_in_len == 8);

    /* U3: SET_ADDRESS defers until the status stage (IN-done). */
    feed(&d, 0x00, USB_REQ_SET_ADDRESS, 0x12, 0, 0);
    CHECK(mock_address == 0);                 /* not applied yet */
    CHECK(d.set_addr_pending);
    mock_usbd_push(USBD_EV_IN_DONE, USBD_EP_DIR_IN | USBD_EP_CTRL);
    usbd_device_task(&d);
    CHECK(mock_address == 0x12);              /* applied after status */
    CHECK(!d.set_addr_pending);

    /* U4: SET_CONFIGURATION calls the class hook. */
    feed(&d, 0x00, USB_REQ_SET_CONFIGURATION, 1, 0, 0);
    CHECK(configured_cfg == 1);
    CHECK(d.config == 1);

    /* U5: unknown standard descriptor stalls EP0. */
    feed(&d, 0x80, USB_REQ_GET_DESCRIPTOR, (0x22 << 8), 0, 64);
    CHECK(mock_stalled > 0);

    /* U6: bus reset re-opens EP0 and clears address/config. */
    mock_open_n = 0;
    mock_usbd_push(USBD_EV_RESET, 0);
    usbd_device_task(&d);
    CHECK(mock_open_n == 1);
    CHECK(d.address == 0 && d.config == 0);

    if (g_fails == 0) printf("ALL TESTS PASSED: %d checks, 0 failures\n", g_tests);
    else { printf("FAILED: %d/%d\n", g_fails, g_tests); return 1; }
    return 0;
}
