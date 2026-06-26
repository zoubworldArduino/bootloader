/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file dfu.h
 * \brief USB DFU 1.1 (Device Firmware Upgrade) class in DFU mode for the device
 *        stack. Supplies the DFU descriptors and the DFU class state machine
 *        (DETACH/DNLOAD/UPLOAD/GETSTATUS/CLRSTATUS/ABORT/GETSTATE), programming
 *        each download block into the image manager (bl_protocol) and serving
 *        UPLOAD blocks read back from the app flash region. `dfu-util -D fw.bin`
 *        flashes and `dfu-util -U fw.bin` reads back the target over USB with no
 *        extra host tooling.
 */
#ifndef LIB_DFU_H
#define LIB_DFU_H

#include "bl_types.h"
#include "usb_device.h"
#include "bl_protocol.h"

#define DFU_TRANSFER_SIZE   64u    /* wTransferSize advertised + DNLOAD block size */

/** Class object to register with usbd_device_init(). */
extern const usbd_class_t dfu_class;

/** Bind the image session DFU writes into (cursor starts at the app base). */
void dfu_init(bl_image_t *img);

/** Program one DFU download block: the OUT data of a DFU_DNLOAD(block) request.
 *  Called by the MCU port once the EP0 OUT data stage of the DNLOAD has arrived. */
bl_status_t dfu_write(uint16_t block, const uint8_t *data, uint16_t len);

/** True once the host signalled end-of-download + manifest (jump to app). */
bool dfu_complete(void);

#endif /* LIB_DFU_H */
