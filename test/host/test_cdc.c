/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file test_cdc.c
 * \brief Host tests for the USB CDC-ACM class: descriptors, class requests, and the
 *        FIFO-backed transport round-trip through the mock controller.
 */
#include "cdc_acm.h"
#include <stdio.h>
#include <string.h>

extern uint8_t mock_ep0_in[]; extern uint16_t mock_ep0_in_len;
extern uint8_t mock_bulk_in[]; extern uint16_t mock_bulk_in_len;
void mock_usbd_reset_capture(void);
void mock_usbd_set_bulk_out(const uint8_t *d, uint16_t n);

static int g_tests, g_fails;
#define CHECK(c) do { g_tests++; if(!(c)){g_fails++; printf("  FAIL %s:%d %s\n",__FILE__,__LINE__,#c);} } while(0)

int main(void)
{
    usbd_dev_t d;
    usbd_device_init(&d, &cdc_acm_class);

    /* U1: device descriptor advertises the CDC device class (0x02). */
    mock_usbd_reset_capture();
    usb_setup_t gd = { 0x80, USB_REQ_GET_DESCRIPTOR, (USB_DESC_DEVICE<<8), 0, 18 };
    usbd_device_on_setup(&d, &gd);
    CHECK(mock_ep0_in_len == 18);
    CHECK(mock_ep0_in[4] == 0x02);            /* bDeviceClass = CDC */

    /* U2: config descriptor total length is self-consistent. */
    mock_usbd_reset_capture();
    usb_setup_t gc = { 0x80, USB_REQ_GET_DESCRIPTOR, (USB_DESC_CONFIG<<8), 0, 64 };
    usbd_device_on_setup(&d, &gc);
    CHECK(mock_ep0_in_len == 64);             /* truncated to wLength */
    CHECK(mock_ep0_in[2] == 75);              /* wTotalLength low byte */

    /* U3: SET_CONFIGURATION opens the 3 CDC endpoints. */
    extern int mock_open_n;
    mock_usbd_reset_capture();
    usb_setup_t sc = { 0x00, USB_REQ_SET_CONFIGURATION, 1, 0, 0 };
    usbd_device_on_setup(&d, &sc);
    CHECK(mock_open_n == 3);                   /* notify + bulk in + bulk out */

    /* U4: GET_LINE_CODING returns 7 bytes. */
    mock_usbd_reset_capture();
    usb_setup_t lc = { 0xA1, 0x21, 0, 0, 7 };  /* class IN, GET_LINE_CODING */
    usbd_device_on_setup(&d, &lc);
    CHECK(mock_ep0_in_len == 7);

    /* U5: host->device bulk OUT feeds the transport's getc(). */
    mock_usbd_reset_capture();
    const uint8_t hello[5] = { 'H','e','l','l','o' };
    mock_usbd_set_bulk_out(hello, 5);
    cdc_acm_task();                            /* drains bulk OUT into rx FIFO */
    CHECK(cdc_acm_transport.data_ready());
    char got[6]; int gi = 0, c;
    while ((c = cdc_acm_transport.getc()) >= 0 && gi < 5) got[gi++] = (char)c;
    got[gi] = 0;
    CHECK(gi == 5 && memcmp(got, "Hello", 5) == 0);

    /* U6: putc() then task() pushes bytes to the bulk IN endpoint. */
    mock_usbd_reset_capture();
    cdc_acm_transport.putc('A'); cdc_acm_transport.putc('B'); cdc_acm_transport.putc('C');
    cdc_acm_task();
    CHECK(mock_bulk_in_len == 3);
    CHECK(mock_bulk_in[0]=='A' && mock_bulk_in[2]=='C');

    if (g_fails == 0) printf("ALL TESTS PASSED: %d checks, 0 failures\n", g_tests);
    else { printf("FAILED: %d/%d\n", g_fails, g_tests); return 1; }
    return 0;
}
