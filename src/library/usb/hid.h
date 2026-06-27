/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hid.h
 * \brief USB HID bootloader class (Teensy/QMK/LUFA-style) for the device stack.
 *        Enumerates as a vendor HID device — no OS class driver, plug-and-play —
 *        and receives the firmware through HID Output Reports carried on EP0
 *        SET_REPORT control transfers. Each 64-byte Output Report is one command;
 *        DATA reports stream firmware pages into the image manager (bl_protocol),
 *        a GO report finalizes the image and triggers the jump to the application.
 *        A `hid-flash`-style host tool (or any raw HID writer) flashes the target
 *        over USB with no extra OS tooling.
 *
 *  Output Report wire format (host -> device, fixed \ref HID_REPORT_SIZE bytes):
 *
 *    byte 0      command:  HID_CMD_DATA (0x01) | HID_CMD_GO (0x02)
 *    DATA report:
 *      bytes 1..4  32-bit absolute flash address (little-endian)
 *      byte 5      payload length n (0 .. HID_REPORT_SIZE-6)
 *      bytes 6..   n payload bytes -> written at the given address
 *    GO report:
 *      byte 0 only -> flush the image (bl_image_end) and mark complete
 *
 *  Input Report (device -> host, GET_REPORT): 2 status bytes
 *    byte 0  last status (HID_STATUS_OK = 0, non-zero on a write/parse error)
 *    byte 1  complete flag (1 once a GO report has been processed)
 */
#ifndef LIB_HID_H
#define LIB_HID_H

#include "bl_types.h"
#include "usb_device.h"
#include "bl_protocol.h"

#define HID_REPORT_SIZE   64u   /**< fixed Output/Input report size (bytes) */
#define HID_HDR_LEN        6u   /**< DATA report header: cmd + addr[4] + len */

#define HID_CMD_DATA    0x01u   /**< report[0]: firmware page payload         */
#define HID_CMD_GO      0x02u   /**< report[0]: finalize image + jump to app  */

#define HID_STATUS_OK   0x00u   /**< status byte: last operation succeeded    */
#define HID_STATUS_ERR  0x01u   /**< status byte: last operation failed       */

/** Class object to register with usbd_device_init(). */
extern const usbd_class_t hid_class;

/** Bind the image session HID writes into (cursor starts at the app base). */
void hid_init(bl_image_t *img);

/** Process one received Output Report (a SET_REPORT OUT data stage). Called by
 *  the MCU port once the EP0 OUT data of a SET_REPORT request has arrived. */
bl_status_t hid_set_report(const uint8_t *data, uint16_t len);

/** True once a GO report has been processed (jump to the application). */
bool hid_complete(void);

#endif /* LIB_HID_H */
