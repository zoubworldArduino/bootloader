/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file usb_device.h
 * \brief USB device enumeration core (protocol layer B) — handles the standard
 *        chapter-9 control requests (GET_DESCRIPTOR, SET_ADDRESS, SET/GET_
 *        CONFIGURATION, GET_STATUS) on EP0, MCU- and class-agnostically. A class
 *        (CDC-ACM, DFU, ...) plugs in via \ref usbd_class_t: it supplies the
 *        descriptors and handles class/vendor SETUP requests. Drives \ref usbd.h.
 */
#ifndef LIB_USB_DEVICE_H
#define LIB_USB_DEVICE_H

#include "bl_types.h"
#include "usbd.h"

/* --- USB SETUP packet & request constants (chapter 9) --------------------- */
typedef struct {
    uint8_t  bmRequestType;
    uint8_t  bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
} usb_setup_t;

#define USB_REQ_DIR_IN          0x80u
#define USB_REQ_TYPE_MASK       0x60u
#define USB_REQ_TYPE_STANDARD   0x00u
#define USB_REQ_TYPE_CLASS      0x20u
#define USB_REQ_TYPE_VENDOR     0x40u

#define USB_REQ_GET_STATUS        0x00u
#define USB_REQ_CLEAR_FEATURE     0x01u
#define USB_REQ_SET_FEATURE       0x03u
#define USB_REQ_SET_ADDRESS       0x05u
#define USB_REQ_GET_DESCRIPTOR    0x06u
#define USB_REQ_GET_CONFIGURATION 0x08u
#define USB_REQ_SET_CONFIGURATION 0x09u

#define USB_DESC_DEVICE           1u
#define USB_DESC_CONFIG           2u
#define USB_DESC_STRING           3u

/**
 * A USB class/function pluggable into the enumeration core.
 *
 * \p get_descriptor returns a pointer+len to a descriptor for (type,index), or
 * length 0 if unknown. \p setup handles a class/vendor SETUP (after the core has
 * passed standard ones); it returns BL_OK if handled (filling the data/len out-params
 * for an IN data stage, or consuming OUT data), BL_ERR to stall. \p configured runs
 * on SET_CONFIGURATION so the class can open its endpoints.
 */
typedef struct usbd_class {
    const uint8_t *(*get_descriptor)(uint8_t type, uint8_t index, uint16_t *len);
    bl_status_t    (*setup)(const usb_setup_t *s, const uint8_t **data, uint16_t *len);
    void           (*configured)(uint8_t cfg);
    void           (*sof)(void);    /**< optional, may be NULL */
} usbd_class_t;

/** USB device context. */
typedef struct {
    const usbd_class_t *cls;
    uint8_t  address;          /**< pending address (applied after status stage) */
    uint8_t  config;           /**< current configuration value                  */
    const uint8_t *in_data;    /**< EP0 IN data remaining                        */
    uint16_t in_len;
    bool     set_addr_pending;
} usbd_dev_t;

/** Bind the class and reset device state (does not touch the controller). */
void        usbd_device_init(usbd_dev_t *d, const usbd_class_t *cls);
/** Process one EP0 SETUP packet (8 bytes); emits the response via usbd.h. */
void        usbd_device_on_setup(usbd_dev_t *d, const usb_setup_t *s);
/** Pump the controller: handle reset/setup/in-done; call from the BL main loop. */
void        usbd_device_task(usbd_dev_t *d);

#endif /* LIB_USB_DEVICE_H */
