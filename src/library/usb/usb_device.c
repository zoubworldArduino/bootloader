/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file usb_device.c
 * \brief USB device enumeration core: standard chapter-9 control transfers on EP0.
 */
#include "usb_device.h"

void usbd_device_init(usbd_dev_t *d, const usbd_class_t *cls)
{
    d->cls = cls;
    d->address = 0;
    d->config = 0;
    d->in_data = 0;
    d->in_len = 0;
    d->set_addr_pending = false;
}

/* Send up to wLength bytes of EP0 IN data (descriptor/status), MTU-chunked by the
 * controller; the remainder is finished on each IN-done event. */
static void ep0_start_in(usbd_dev_t *d, const uint8_t *data, uint16_t len, uint16_t wLength)
{
    if (len > wLength) len = wLength;          /* never send more than asked */
    d->in_data = data;
    d->in_len = len;
    uint16_t chunk = (len < USBD_EP0_MTU) ? len : USBD_EP0_MTU;
    usbd_ep_write(USBD_EP_DIR_IN | USBD_EP_CTRL, data, chunk);
    d->in_data += chunk;
    d->in_len  -= chunk;
}

static void ep0_status_in(void)            /* zero-length IN = status stage */
{
    usbd_ep_write(USBD_EP_DIR_IN | USBD_EP_CTRL, 0, 0);
}

static bl_status_t standard_request(usbd_dev_t *d, const usb_setup_t *s)
{
    switch (s->bRequest) {
    case USB_REQ_GET_DESCRIPTOR: {
        uint8_t type = (uint8_t)(s->wValue >> 8), index = (uint8_t)(s->wValue & 0xFF);
        uint16_t len = 0;
        const uint8_t *desc = d->cls->get_descriptor(type, index, &len);
        if (!desc || !len) return BL_ERR;
        ep0_start_in(d, desc, len, s->wLength);
        return BL_OK;
    }
    case USB_REQ_SET_ADDRESS:
        d->address = (uint8_t)(s->wValue & 0x7F);
        d->set_addr_pending = true;            /* applied after status stage */
        ep0_status_in();
        return BL_OK;
    case USB_REQ_SET_CONFIGURATION:
        d->config = (uint8_t)(s->wValue & 0xFF);
        if (d->cls->configured) d->cls->configured(d->config);
        ep0_status_in();
        return BL_OK;
    case USB_REQ_GET_CONFIGURATION:
        ep0_start_in(d, &d->config, 1, s->wLength);
        return BL_OK;
    case USB_REQ_GET_STATUS: {
        static const uint8_t st[2] = { 0, 0 };
        ep0_start_in(d, st, 2, s->wLength);
        return BL_OK;
    }
    case USB_REQ_CLEAR_FEATURE:
    case USB_REQ_SET_FEATURE:
        ep0_status_in();
        return BL_OK;
    default:
        return BL_ERR;
    }
}

void usbd_device_on_setup(usbd_dev_t *d, const usb_setup_t *s)
{
    bl_status_t r;
    if ((s->bmRequestType & USB_REQ_TYPE_MASK) == USB_REQ_TYPE_STANDARD) {
        r = standard_request(d, s);
    } else {
        const uint8_t *data = 0; uint16_t len = 0;
        r = d->cls->setup ? d->cls->setup(s, &data, &len) : BL_ERR;
        if (r == BL_OK && (s->bmRequestType & USB_REQ_DIR_IN)) {
            if (data && len) ep0_start_in(d, data, len, s->wLength);
            else ep0_status_in();
        } else if (r == BL_OK) {
            ep0_status_in();               /* class OUT/no-data: ack */
        }
    }
    if (r != BL_OK) {
        usbd_ep_stall(USBD_EP_DIR_IN | USBD_EP_CTRL, true);
        usbd_ep_stall(USBD_EP_CTRL, true);
    }
}

void usbd_device_task(usbd_dev_t *d)
{
    usbd_event_t ev = usbd_poll();
    switch (ev.kind) {
    case USBD_EV_RESET:
        d->address = 0; d->config = 0; d->set_addr_pending = false;
        usbd_ep_open(USBD_EP_CTRL, USBD_EP_CONTROL, USBD_EP0_MTU);
        break;
    case USBD_EV_SETUP: {
        uint8_t raw[8];
        usbd_ep_read_setup(raw);
        usb_setup_t s = { raw[0], raw[1],
                          (uint16_t)(raw[2] | (raw[3] << 8)),
                          (uint16_t)(raw[4] | (raw[5] << 8)),
                          (uint16_t)(raw[6] | (raw[7] << 8)) };
        usbd_device_on_setup(d, &s);
        break;
    }
    case USBD_EV_IN_DONE:
        if (ev.ep == (USBD_EP_DIR_IN | USBD_EP_CTRL)) {
            if (d->in_len) {                       /* continue a long IN */
                uint16_t chunk = (d->in_len < USBD_EP0_MTU) ? d->in_len : USBD_EP0_MTU;
                usbd_ep_write(USBD_EP_DIR_IN | USBD_EP_CTRL, d->in_data, chunk);
                d->in_data += chunk; d->in_len -= chunk;
            } else if (d->set_addr_pending) {      /* apply address post-status */
                usbd_set_address(d->address);
                d->set_addr_pending = false;
            }
        }
        break;
    default:
        break;
    }
    if (d->cls->sof && ev.kind == USBD_EV_NONE) { /* no-op hook placeholder */ }
}
