/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file uf2.h
 * \brief UF2 firmware-block parsing + the USB Mass-Storage (MSC) class that exposes
 *        the bootloader as a tiny removable drive. The host drag-and-drops a `.uf2`
 *        file; each 512-byte WRITE10 sector that is a valid UF2 block has its 256-byte
 *        payload programmed at the block's target address via the image manager. No
 *        host tooling — it looks like a USB stick. (Microsoft/Adafruit UF2 format.)
 */
#ifndef LIB_UF2_H
#define LIB_UF2_H

#include "bl_types.h"
#include "usb_device.h"
#include "bl_protocol.h"

#define UF2_MAGIC_START0  0x0A324655u   /* "UF2\n"            */
#define UF2_MAGIC_START1  0x9E5D5157u
#define UF2_MAGIC_END     0x0AB16F30u
#define UF2_BLOCK_SIZE    512u
#define UF2_FLAG_NOFLASH  0x00000001u   /* block carries no flash data (skip) */

/** A parsed UF2 block. */
typedef struct {
    uint32_t flags, target_addr, payload_size, block_no, num_blocks;
    const uint8_t *data;            /* payload (payload_size bytes)            */
} uf2_block_t;

/** Parse a 512-byte sector as a UF2 block. \return true if it is a valid block. */
bool        uf2_parse(const uint8_t *sector, uf2_block_t *out);

/** Bind the image session UF2 payloads are programmed into. */
void        uf2_init(bl_image_t *img);
/** Program one UF2 block's payload at its target address. \return BL_OK / error. */
bl_status_t uf2_program(const uf2_block_t *b);
/** True once all numBlocks have been received (ready to jump to the app). */
bool        uf2_complete(void);

/** MSC class object to register with usbd_device_init(). */
extern const usbd_class_t uf2_msc_class;
/** Feed a received bulk-OUT sector / drive the MSC bulk-only transport. */
void        uf2_msc_task(void);
/** Called by the MCU port on a bulk-IN completion (data-in streaming). */
void        uf2_msc_on_in(void);

#endif /* LIB_UF2_H */
