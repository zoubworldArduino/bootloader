/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file usbd.h
 * \brief USB device-controller contract (layer A) — the MCU-independent USB
 *        peripheral API. Each MCU port (src/<cpu>/driver/usb/...) implements these;
 *        the device stack (src/library/usb) drives enumeration and classes on top,
 *        transport- and MCU-agnostically. Full-speed, control + a few bulk/interrupt
 *        endpoints, polled (no IRQs needed for a bootloader).
 */
#ifndef USBD_H
#define USBD_H

#include "bl_types.h"

#define USBD_EP_CTRL      0x00u     /**< control endpoint 0                       */
#define USBD_EP_DIR_IN    0x80u     /**< OR into an endpoint addr for IN          */
#define USBD_EP0_MTU      64u       /**< control endpoint max packet (FS)         */

/** Endpoint transfer types (matches the bmAttributes encoding). */
typedef enum { USBD_EP_CONTROL = 0, USBD_EP_ISO = 1, USBD_EP_BULK = 2,
               USBD_EP_INT = 3 } usbd_ep_type_t;

/** Events surfaced by usbd_poll(). */
typedef enum {
    USBD_EV_NONE = 0,
    USBD_EV_RESET,          /**< bus reset — re-init endpoint 0                   */
    USBD_EV_SETUP,          /**< 8-byte SETUP packet available on EP0             */
    USBD_EV_OUT,            /**< OUT data available on \ref usbd_event_t::ep      */
    USBD_EV_IN_DONE,        /**< last IN transfer on \ref usbd_event_t::ep done   */
} usbd_event_kind_t;

typedef struct { usbd_event_kind_t kind; uint8_t ep; } usbd_event_t;

/* --- Controller API implemented by each MCU port ------------------------- */
/** Bring up the USB peripheral (clock, pads) but stay disconnected. */
void        usbd_init(void);
/** Pull D+ (enable the pull-up) so the host enumerates us. */
void        usbd_connect(bool on);
/** Configure an endpoint (addr incl. dir bit, type, max packet size). */
void        usbd_ep_open(uint8_t ep, usbd_ep_type_t type, uint16_t mtu);
/** Set the device address (after the status stage of SET_ADDRESS). */
void        usbd_set_address(uint8_t addr);
/** Queue \p len bytes to send on an IN endpoint. \return bytes accepted. */
uint16_t    usbd_ep_write(uint8_t ep, const uint8_t *data, uint16_t len);
/** Read up to \p max bytes received on an OUT endpoint. \return bytes read. */
uint16_t    usbd_ep_read(uint8_t ep, uint8_t *data, uint16_t max);
/** Read the 8-byte SETUP packet (after USBD_EV_SETUP). */
void        usbd_ep_read_setup(uint8_t *setup8);
/** Stall (protocol error) or clear-stall an endpoint. */
void        usbd_ep_stall(uint8_t ep, bool stall);
/** Poll the controller; returns the next pending event (USBD_EV_NONE if idle). */
usbd_event_t usbd_poll(void);

#endif /* USBD_H */
