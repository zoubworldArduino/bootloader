/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file mock_usbd.c
 * \brief Host mock of the USB device controller (usbd.h) for enumeration tests.
 *        Captures EP0 IN data, the set address, stalls, and configured endpoints;
 *        lets a test inject SETUP packets and bus events.
 */
#include "usbd.h"
#include <string.h>

uint8_t  mock_ep0_in[512];   uint16_t mock_ep0_in_len;
uint8_t  mock_address;       int      mock_connected;
int      mock_stalled;       uint8_t  mock_open_eps[16]; int mock_open_n;
uint8_t  mock_bulk_in[512];  uint16_t mock_bulk_in_len;        /* device->host */
uint8_t  mock_bulk_out[512]; uint16_t mock_bulk_out_len, mock_bulk_out_pos;  /* host->device */
static uint8_t  setup_buf[8];
static usbd_event_t pending;

void mock_usbd_reset_capture(void)
{
    mock_ep0_in_len = 0; mock_address = 0; mock_stalled = 0; mock_open_n = 0;
    mock_bulk_in_len = 0; mock_bulk_out_len = 0; mock_bulk_out_pos = 0;
    pending.kind = USBD_EV_NONE; pending.ep = 0;
}
void mock_usbd_set_bulk_out(const uint8_t *d, uint16_t n)
{ memcpy(mock_bulk_out, d, n); mock_bulk_out_len = n; mock_bulk_out_pos = 0; }
void mock_usbd_set_setup(const uint8_t *s8) { memcpy(setup_buf, s8, 8); }
void mock_usbd_push(usbd_event_kind_t k, uint8_t ep) { pending.kind = k; pending.ep = ep; }

void usbd_init(void) {}
void usbd_connect(bool on) { mock_connected = on; }
void usbd_ep_open(uint8_t ep, usbd_ep_type_t t, uint16_t mtu)
{ (void)t; (void)mtu; if (mock_open_n < 16) mock_open_eps[mock_open_n++] = ep; }
void usbd_set_address(uint8_t a) { mock_address = a; }
uint16_t usbd_ep_write(uint8_t ep, const uint8_t *d, uint16_t len)
{
    if ((ep & 0x7F) == USBD_EP_CTRL && (ep & USBD_EP_DIR_IN)) {
        if (mock_ep0_in_len + len <= sizeof mock_ep0_in) {
            memcpy(mock_ep0_in + mock_ep0_in_len, d, len);
            mock_ep0_in_len += len;
        }
    } else if (ep & USBD_EP_DIR_IN) {           /* bulk/int IN (device->host) */
        if (mock_bulk_in_len + len <= sizeof mock_bulk_in) {
            memcpy(mock_bulk_in + mock_bulk_in_len, d, len);
            mock_bulk_in_len += len;
        }
    }
    return len;
}
uint16_t usbd_ep_read(uint8_t ep, uint8_t *d, uint16_t max)
{                                                /* bulk OUT (host->device) */
    (void)ep;
    uint16_t n = mock_bulk_out_len - mock_bulk_out_pos;
    if (n > max) n = max;
    memcpy(d, mock_bulk_out + mock_bulk_out_pos, n);
    mock_bulk_out_pos += n;
    return n;
}
void usbd_ep_read_setup(uint8_t *s8) { memcpy(s8, setup_buf, 8); }
void usbd_ep_stall(uint8_t ep, bool s) { (void)ep; if (s) mock_stalled++; }
usbd_event_t usbd_poll(void) { usbd_event_t e = pending; pending.kind = USBD_EV_NONE; return e; }
