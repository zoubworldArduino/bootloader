/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file cdc_acm.c
 * \brief USB CDC-ACM class: composite descriptors, CDC class requests, and a
 *        FIFO-backed byte transport over the bulk endpoints.
 */
#include "cdc_acm.h"
#include <string.h>

/* --- Descriptors (full-speed CDC-ACM, VID/PID 0x1209/0xBL00 placeholder) --- */
static const uint8_t dev_desc[18] = {
    18, USB_DESC_DEVICE, 0x00,0x02,        /* USB 2.0            */
    0x02, 0x00, 0x00,                       /* class = CDC at device */
    USBD_EP0_MTU,
    0x09,0x12, 0x01,0xB0,                   /* VID 0x1209, PID 0xB001 (pid.codes) */
    0x00,0x01, 1,2,0, 1
};

#define CFG_TOTAL 75
static const uint8_t cfg_desc[CFG_TOTAL] = {
    /* configuration */
    9, USB_DESC_CONFIG, (uint8_t)CFG_TOTAL,0x00, 2, 1, 0, 0x80, 50,
    /* IAD (associate the two interfaces) */
    8, 11, 0, 2, 0x02, 0x02, 0x01, 0,
    /* comm interface 0 (CDC) */
    9, 4, 0, 0, 1, 0x02, 0x02, 0x01, 0,
    /* CDC header */
    5, 0x24, 0x00, 0x10,0x01,
    /* CDC call-management */
    5, 0x24, 0x01, 0x00, 1,
    /* CDC ACM */
    4, 0x24, 0x02, 0x02,
    /* CDC union */
    5, 0x24, 0x06, 0, 1,
    /* notify endpoint (INT IN) */
    7, 5, CDC_EP_NOTIFY, 0x03, 8,0, 16,
    /* data interface 1 */
    9, 4, 1, 0, 2, 0x0A, 0x00, 0x00, 0,
    /* bulk OUT */
    7, 5, CDC_EP_BULK_OUT, 0x02, CDC_BULK_MTU,0, 0,
    /* bulk IN */
    7, 5, CDC_EP_BULK_IN, 0x02, CDC_BULK_MTU,0, 0,
};

/* String descriptors: 0=langid, 1=mfr, 2=product. */
static const uint8_t str0[4]  = { 4, USB_DESC_STRING, 0x09,0x04 };
static const uint8_t str_mfr[] = { 12, USB_DESC_STRING, 'z',0,'o',0,'u',0,'b',0,'a',0 };
static const uint8_t str_prod[]= { 16, USB_DESC_STRING, 'b',0,'l',0,'-',0,'c',0,'d',0,'c',0,' ',0 };

static const uint8_t *cdc_get_descriptor(uint8_t type, uint8_t index, uint16_t *len)
{
    switch (type) {
    case USB_DESC_DEVICE: *len = sizeof dev_desc; return dev_desc;
    case USB_DESC_CONFIG: *len = sizeof cfg_desc; return cfg_desc;
    case USB_DESC_STRING:
        if (index == 0) { *len = sizeof str0;   return str0; }
        if (index == 1) { *len = sizeof str_mfr; return str_mfr; }
        if (index == 2) { *len = sizeof str_prod; return str_prod; }
        break;
    }
    *len = 0; return 0;
}

/* CDC line coding (baud/stop/parity/data) — stored, not enforced on USB. */
static uint8_t line_coding[7] = { 0x00,0xC2,0x01,0x00, 0,0,8 };  /* 115200 8N1 */

static bl_status_t cdc_setup(const usb_setup_t *s, const uint8_t **data, uint16_t *len)
{
    if ((s->bmRequestType & USB_REQ_TYPE_MASK) != USB_REQ_TYPE_CLASS) return BL_ERR;
    switch (s->bRequest) {
    case 0x20: /* SET_LINE_CODING (OUT data follows; accepted, ignored) */
        return BL_OK;
    case 0x21: /* GET_LINE_CODING */
        *data = line_coding; *len = sizeof line_coding; return BL_OK;
    case 0x22: /* SET_CONTROL_LINE_STATE (DTR/RTS) */
        return BL_OK;
    default:
        return BL_ERR;
    }
}

/* --- FIFO-backed transport over the bulk endpoints ------------------------ */
#define FIFO_SZ 256u
static struct { uint8_t buf[FIFO_SZ]; volatile uint16_t head, tail; } rx, tx;
static int  fifo_empty(volatile uint16_t *h, volatile uint16_t *t){ return *h==*t; }
static void fifo_put(uint8_t *b, volatile uint16_t *h, volatile uint16_t *t, uint8_t c)
{ uint16_t n=(uint16_t)((*h+1)%FIFO_SZ); if(n!=*t){ b[*h]=c; *h=n; } }
static int  fifo_get(uint8_t *b, volatile uint16_t *h, volatile uint16_t *t)
{ if(*h==*t) return -1; uint8_t c=b[*t]; *t=(uint16_t)((*t+1)%FIFO_SZ); return c; }

static void cdc_configured(uint8_t cfg)
{
    if (!cfg) return;
    usbd_ep_open(CDC_EP_NOTIFY,   USBD_EP_INT,  8);
    usbd_ep_open(CDC_EP_BULK_IN,  USBD_EP_BULK, CDC_BULK_MTU);
    usbd_ep_open(CDC_EP_BULK_OUT, USBD_EP_BULK, CDC_BULK_MTU);
}

const usbd_class_t cdc_acm_class = { cdc_get_descriptor, cdc_setup, cdc_configured, 0 };

/* Move bytes between the bulk endpoints and the FIFOs. */
void cdc_acm_task(void)
{
    uint8_t b[CDC_BULK_MTU];
    uint16_t n = usbd_ep_read(CDC_EP_BULK_OUT, b, CDC_BULK_MTU);
    for (uint16_t i = 0; i < n; i++) fifo_put(rx.buf, &rx.head, &rx.tail, b[i]);
    if (!fifo_empty(&tx.head, &tx.tail)) {
        uint16_t k = 0;
        while (k < CDC_BULK_MTU && !fifo_empty(&tx.head, &tx.tail))
            b[k++] = (uint8_t)fifo_get(tx.buf, &tx.head, &tx.tail);
        usbd_ep_write(CDC_EP_BULK_IN, b, k);
    }
}

static bl_status_t cdc_init(const transport_cfg_t *cfg) { (void)cfg; return BL_OK; }
static bool cdc_data_ready(void) { return !fifo_empty(&rx.head, &rx.tail); }
static int  cdc_getc(void) { return fifo_get(rx.buf, &rx.head, &rx.tail); }
static bl_status_t cdc_putc(uint8_t c) { fifo_put(tx.buf, &tx.head, &tx.tail, c); return BL_OK; }
static void cdc_flush(void) { cdc_acm_task(); }

const transport_drv_t cdc_acm_transport = {
    .name = "usb-cdc", .init = cdc_init, .getc = cdc_getc, .putc = cdc_putc,
    .data_ready = cdc_data_ready, .flush = cdc_flush, .probe = 0,
};
