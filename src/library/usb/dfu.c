/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file dfu.c
 * \brief USB DFU 1.1 class state machine (DFU mode), programming download blocks
 *        into the image manager.
 */
#include "dfu.h"
#include <string.h>

/* DFU class requests (bRequest). */
#define DFU_DETACH      0
#define DFU_DNLOAD      1
#define DFU_UPLOAD      2
#define DFU_GETSTATUS   3
#define DFU_CLRSTATUS   4
#define DFU_GETSTATE    5
#define DFU_ABORT       6

/* DFU states / statuses (subset, values per the DFU 1.1 spec, table). */
#define ST_dfuIDLE          2
#define ST_dfuDNLOAD_IDLE   5
#define ST_dfuMANIFEST      7
#define ST_dfuUPLOAD_IDLE   9
#define ST_dfuERROR         10
#define STATUS_OK           0x00
#define STATUS_errWRITE     0x03
#define STATUS_errFILE      0x04

static bl_image_t *s_img;
static uint8_t  s_state  = ST_dfuIDLE;
static uint8_t  s_status = STATUS_OK;
static bool     s_done;

void dfu_init(bl_image_t *img)
{
    s_img = img; s_state = ST_dfuIDLE; s_status = STATUS_OK; s_done = false;
}
bool dfu_complete(void) { return s_done; }

/* --- Descriptors: device + config with one DFU interface + DFU functional ---- */
static const uint8_t dev_desc[18] = {
    18, USB_DESC_DEVICE, 0x00,0x02, 0,0,0, USBD_EP0_MTU,
    0x09,0x12, 0x02,0xB0,                   /* VID 0x1209 PID 0xB002 */
    0x00,0x01, 1,2,0, 1
};
#define CFG_TOTAL 27
static const uint8_t cfg_desc[CFG_TOTAL] = {
    9, USB_DESC_CONFIG, (uint8_t)CFG_TOTAL,0x00, 1, 1, 0, 0x80, 50,
    /* DFU interface (class 0xFE, subclass 1, proto 2 = DFU mode) */
    9, 4, 0, 0, 0, 0xFE, 0x01, 0x02, 0,
    /* DFU functional descriptor: attrs=0x0F = can-dnload|can-upload|
       manifestation-tolerant|will-detach, detach timeout, wTransferSize=64,
       DFU 1.1. Manifestation-tolerant => no reset needed after DNLOAD. */
    9, 0x21, 0x0F, 0xFF,0x00, (uint8_t)DFU_TRANSFER_SIZE,0x00, 0x10,0x01,
};
static const uint8_t str0[4]  = { 4, USB_DESC_STRING, 0x09,0x04 };
static const uint8_t str_mfr[] = { 12, USB_DESC_STRING, 'z',0,'o',0,'u',0,'b',0,'a',0 };
static const uint8_t str_prod[]= { 16, USB_DESC_STRING, 'b',0,'l',0,'-',0,'d',0,'f',0,'u',0,' ',0 };

static const uint8_t *dfu_get_descriptor(uint8_t type, uint8_t index, uint16_t *len)
{
    switch (type) {
    case USB_DESC_DEVICE: *len = sizeof dev_desc; return dev_desc;
    case USB_DESC_CONFIG: *len = sizeof cfg_desc; return cfg_desc;
    case USB_DESC_STRING:
        if (index == 0) { *len = sizeof str0;    return str0; }
        if (index == 1) { *len = sizeof str_mfr; return str_mfr; }
        if (index == 2) { *len = sizeof str_prod;return str_prod; }
        break;
    }
    *len = 0; return 0;
}

/* GETSTATUS payload: bStatus, bwPollTimeout[3], bState, iString. */
static uint8_t status_buf[6];
/* Staging buffer for one UPLOAD block read back from the app flash region. */
static uint8_t upload_buf[DFU_TRANSFER_SIZE];

static bl_status_t dfu_setup(const usb_setup_t *s, const uint8_t **data, uint16_t *len)
{
    if ((s->bmRequestType & USB_REQ_TYPE_MASK) != USB_REQ_TYPE_CLASS) return BL_ERR;
    switch (s->bRequest) {
    case DFU_DETACH:
        /* DFU mode: the device is already in DFU; DETACH is meaningful only in
         * run-time (application) mode to request switching into DFU mode. Accept
         * it as a no-op so a stray request does not stall the pipe; the current
         * DFU state is preserved. */
        return BL_OK;
    case DFU_DNLOAD:
        if (s->wLength == 0) {                 /* end of download → manifest */
            bl_image_end(s_img);
            s_state = ST_dfuMANIFEST; s_done = true;
        } else {
            /* The OUT data stage already landed in the control buffer; the device
             * stack hands class OUT data via a follow-up — here we program from the
             * block offset = wValue (block number) * transfer size. The actual bytes
             * are delivered by usbd_ep_read on EP0 in the port; for the host-test and
             * the typical small-MTU EP0 path the data pointer is provided by the
             * stack. We mark state DNLOAD-IDLE; bytes are written in dfu_write(). */
            s_state = ST_dfuDNLOAD_IDLE;
        }
        return BL_OK;
    case DFU_UPLOAD: {
        /* Read firmware back to the host, DFU_TRANSFER_SIZE bytes per block.
         * offset = wValue(block) * transfer size, within the app flash region.
         * A block shorter than DFU_TRANSFER_SIZE (or zero-length) tells the host
         * the upload is finished; we then drop back to dfuIDLE. */
        const hal_memmap_t *mm = s_img->mm;
        bl_addr_t off = (bl_addr_t)s->wValue * DFU_TRANSFER_SIZE;
        bl_addr_t app_size = (mm->flash_base + mm->flash_size) - mm->app_base;
        uint16_t n = DFU_TRANSFER_SIZE;
        if (off >= app_size)            n = 0;                /* past the end */
        else if (off + n > app_size)    n = (uint16_t)(app_size - off);
        if (n && hal_flash_read(mm->app_base + off, upload_buf, n) != BL_OK) {
            s_status = STATUS_errFILE; s_state = ST_dfuERROR; return BL_ERR;
        }
        s_state = (n == DFU_TRANSFER_SIZE) ? ST_dfuUPLOAD_IDLE : ST_dfuIDLE;
        *data = upload_buf; *len = n;        /* len==0 → host sees end of upload */
        return BL_OK;
    }
    case DFU_GETSTATUS:
        status_buf[0] = s_status;
        status_buf[1] = status_buf[2] = status_buf[3] = 0;   /* poll timeout 0 ms */
        status_buf[4] = s_state;
        status_buf[5] = 0;
        /* Manifestation-tolerant: after the GETSTATUS that reports dfuMANIFEST,
         * loop straight back to dfuIDLE (no bus reset required). s_done stays set
         * so the app personality performs the jump-to-app. */
        if (s_state == ST_dfuMANIFEST) s_state = ST_dfuIDLE;
        *data = status_buf; *len = sizeof status_buf;
        return BL_OK;
    case DFU_GETSTATE:
        status_buf[0] = s_state; *data = status_buf; *len = 1;
        return BL_OK;
    case DFU_CLRSTATUS:
        s_status = STATUS_OK; s_state = ST_dfuIDLE; return BL_OK;
    case DFU_ABORT:
        s_state = ST_dfuIDLE; return BL_OK;
    default:
        return BL_ERR;
    }
}

/* Program one DFU download block (called by the port once the OUT data of a
 * DFU_DNLOAD is available). block = wValue from the SETUP. */
bl_status_t dfu_write(uint16_t block, const uint8_t *data, uint16_t len)
{
    bl_addr_t off = (bl_addr_t)block * DFU_TRANSFER_SIZE;
    bl_status_t r = bl_image_seek(s_img, s_img->mm->app_base + off);
    if (r == BL_OK) r = bl_image_write(s_img, data, len);
    if (r != BL_OK) { s_status = STATUS_errWRITE; s_state = ST_dfuERROR; }
    return r;
}

const usbd_class_t dfu_class = { dfu_get_descriptor, dfu_setup, 0, 0 };
