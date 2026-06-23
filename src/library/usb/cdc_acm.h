/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file cdc_acm.h
 * \brief USB CDC-ACM (virtual serial) class for the device stack. Supplies the
 *        composite descriptors (CDC comm + data interfaces, a notification INT
 *        endpoint and bulk IN/OUT) and handles the CDC class requests
 *        (SET/GET_LINE_CODING, SET_CONTROL_LINE_STATE). The bulk endpoints back a
 *        byte FIFO exposed as a standard \ref transport_drv_t, so every existing
 *        personality (samba, stk500, blhex) runs unchanged over USB-CDC.
 */
#ifndef LIB_CDC_ACM_H
#define LIB_CDC_ACM_H

#include "bl_types.h"
#include "usb_device.h"
#include "transport.h"

/* Bulk endpoint addresses used by the CDC data interface (board-independent). */
#define CDC_EP_NOTIFY     0x81u    /* INT IN  (notifications, unused but required) */
#define CDC_EP_BULK_IN    0x82u    /* bulk IN  (device -> host)                    */
#define CDC_EP_BULK_OUT   0x03u    /* bulk OUT (host -> device)                    */
#define CDC_BULK_MTU      64u

/** The class object to register with usbd_device_init(). */
extern const usbd_class_t cdc_acm_class;

/** The byte transport over USB-CDC (bind with transport_select()). */
extern const transport_drv_t cdc_acm_transport;

/** Pump the bulk endpoints (call from the bootloader main loop, after usbd task). */
void cdc_acm_task(void);

#endif /* LIB_CDC_ACM_H */
