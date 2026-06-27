/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hid.c
 * \brief USB HID bootloader class: vendor HID descriptors + the HID class control
 *        requests (SET_REPORT firmware channel, GET_REPORT status, SET_IDLE,
 *        SET_PROTOCOL), programming each Output Report's page into the image manager.
 */
#include "hid.h"
#include "usbd.h"
#include <string.h>

/* HID class requests (bRequest) — HID 1.11 §7.2. */
#define HID_GET_REPORT      0x01
#define HID_GET_IDLE        0x02
#define HID_GET_PROTOCOL    0x03
#define HID_SET_REPORT      0x09
#define HID_SET_IDLE        0x0A
#define HID_SET_PROTOCOL    0x0B

/* HID class descriptor types (wValue high byte of a standard GET_DESCRIPTOR). */
#define HID_DESC_HID        0x21
#define HID_DESC_REPORT     0x22

#define HID_EP_IN           0x81u    /* interrupt IN (status/notifications) */

static bl_image_t *s_img;
static uint8_t     s_status = HID_STATUS_OK;
static bool        s_done;

void hid_init(bl_image_t *img)
{
    s_img = img; s_status = HID_STATUS_OK; s_done = false;
}
bool hid_complete(void) { return s_done; }

/* --- Report descriptor: one vendor app collection with a 64-byte Output report
 *     (firmware channel) and a matching 64-byte Input report (status). -------- */
static const uint8_t report_desc[] = {
    0x06, 0x00, 0xFF,        /* Usage Page (Vendor-Defined 0xFF00) */
    0x09, 0x01,              /* Usage (0x01)                       */
    0xA1, 0x01,              /*   Collection (Application)         */
    0x15, 0x00,              /*     Logical Minimum (0)            */
    0x26, 0xFF, 0x00,        /*     Logical Maximum (255)          */
    0x75, 0x08,              /*     Report Size (8 bits)           */
    0x95, HID_REPORT_SIZE,   /*     Report Count (64)              */
    0x09, 0x01,              /*     Usage (0x01)                   */
    0x81, 0x02,              /*     Input  (Data,Var,Abs)          */
    0x95, HID_REPORT_SIZE,   /*     Report Count (64)              */
    0x09, 0x01,              /*     Usage (0x01)                   */
    0x91, 0x02,              /*     Output (Data,Var,Abs)          */
    0xC0                     /*   End Collection                   */
};
#define REPORT_DESC_LEN ((uint8_t)sizeof report_desc)

/* --- Device + config (one HID interface, HID functional desc, interrupt IN) -- */
static const uint8_t dev_desc[18] = {
    18, USB_DESC_DEVICE, 0x00,0x02, 0,0,0, USBD_EP0_MTU,
    0x09,0x12, 0x04,0xB0,                   /* VID 0x1209 PID 0xB004 */
    0x00,0x01, 1,2,0, 1
};
#define CFG_TOTAL 34
static const uint8_t cfg_desc[CFG_TOTAL] = {
    9, USB_DESC_CONFIG, (uint8_t)CFG_TOTAL,0x00, 1, 1, 0, 0x80, 50,
    /* HID interface: class 0x03, subclass 0 (no boot), protocol 0, 1 endpoint */
    9, 4, 0, 0, 1, 0x03, 0x00, 0x00, 0,
    /* HID functional descriptor: bcdHID 1.11, 1 class descriptor (report) */
    9, HID_DESC_HID, 0x11,0x01, 0x00, 1, HID_DESC_REPORT, REPORT_DESC_LEN,0x00,
    /* interrupt IN endpoint, 64-byte packets, 1 ms interval */
    7, 5, HID_EP_IN, 0x03, (uint8_t)HID_REPORT_SIZE,0, 1,
};
static const uint8_t str0[4]   = { 4, USB_DESC_STRING, 0x09,0x04 };
static const uint8_t str_mfr[] = { 12, USB_DESC_STRING, 'z',0,'o',0,'u',0,'b',0,'a',0 };
static const uint8_t str_prod[]= { 16, USB_DESC_STRING, 'b',0,'l',0,'-',0,'h',0,'i',0,'d',0,' ',0 };

static const uint8_t *hid_get_descriptor(uint8_t type, uint8_t index, uint16_t *len)
{
    switch (type) {
    case USB_DESC_DEVICE: *len = sizeof dev_desc; return dev_desc;
    case USB_DESC_CONFIG: *len = sizeof cfg_desc; return cfg_desc;
    case USB_DESC_STRING:
        if (index == 0) { *len = sizeof str0;    return str0; }
        if (index == 1) { *len = sizeof str_mfr; return str_mfr; }
        if (index == 2) { *len = sizeof str_prod;return str_prod; }
        break;
    case HID_DESC_REPORT:                    /* GET_DESCRIPTOR(Report) on iface */
        *len = REPORT_DESC_LEN; return report_desc;
    case HID_DESC_HID:                        /* HID functional desc (offset 18) */
        *len = 9; return cfg_desc + 18;
    }
    *len = 0; return 0;
}

/* GET_REPORT status payload: { last status, complete flag }. */
static uint8_t status_buf[2];

static bl_status_t hid_setup(const usb_setup_t *s, const uint8_t **data, uint16_t *len)
{
    if ((s->bmRequestType & USB_REQ_TYPE_MASK) != USB_REQ_TYPE_CLASS) return BL_ERR;
    switch (s->bRequest) {
    case HID_GET_REPORT:                       /* host polls the status report */
        status_buf[0] = s_status;
        status_buf[1] = s_done ? 1 : 0;
        *data = status_buf; *len = sizeof status_buf;
        return BL_OK;
    case HID_SET_REPORT:
        /* Firmware channel: the 64-byte Output Report rides the EP0 OUT data
         * stage; the port delivers those bytes to hid_set_report() once received.
         * Here we just accept the request so the control transfer completes. */
        return BL_OK;
    case HID_SET_IDLE:                          /* accept: no idle reporting */
    case HID_SET_PROTOCOL:                       /* accept: report protocol only */
        return BL_OK;
    case HID_GET_IDLE:
        status_buf[0] = 0; *data = status_buf; *len = 1; return BL_OK;
    case HID_GET_PROTOCOL:
        status_buf[0] = 1; *data = status_buf; *len = 1; return BL_OK;   /* report */
    default:
        return BL_ERR;
    }
}

static void hid_configured(uint8_t cfg)
{
    if (!cfg) return;
    usbd_ep_open(HID_EP_IN, USBD_EP_INT, HID_REPORT_SIZE);
}

const usbd_class_t hid_class = { hid_get_descriptor, hid_setup, hid_configured, 0 };

/* Process one received Output Report (the OUT data of a SET_REPORT). */
bl_status_t hid_set_report(const uint8_t *data, uint16_t len)
{
    if (len < 1) { s_status = HID_STATUS_ERR; return BL_ERR; }
    switch (data[0]) {
    case HID_CMD_DATA: {
        if (len < HID_HDR_LEN) { s_status = HID_STATUS_ERR; return BL_ERR; }
        bl_addr_t addr = (bl_addr_t)data[1] | ((bl_addr_t)data[2] << 8)
                       | ((bl_addr_t)data[3] << 16) | ((bl_addr_t)data[4] << 24);
        uint16_t n = data[5];
        if (n > (uint16_t)(len - HID_HDR_LEN)) n = (uint16_t)(len - HID_HDR_LEN);
        bl_status_t r = bl_image_seek(s_img, addr);
        if (r == BL_OK) r = bl_image_write(s_img, data + HID_HDR_LEN, n);
        if (r != BL_OK) s_status = HID_STATUS_ERR;
        return r;
    }
    case HID_CMD_GO: {
        bl_status_t r = bl_image_end(s_img);
        if (r != BL_OK) { s_status = HID_STATUS_ERR; return r; }
        s_done = true;
        return BL_OK;
    }
    default:
        s_status = HID_STATUS_ERR;
        return BL_ERR;
    }
}
