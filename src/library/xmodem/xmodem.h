/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file xmodem.h
 * \brief XMODEM / YMODEM / ZMODEM receive (protocol library).
 *
 * Receiver side used by personalities that accept a raw image over a byte
 * transport. One module, three selectable variants. Decoded payload is streamed
 * to the image manager (\ref bl_protocol.h). XMODEM-CRC uses CRC-16/CCITT;
 * YMODEM adds the filename/size header block; ZMODEM is the streaming variant.
 */
#ifndef LIB_XMODEM_H
#define LIB_XMODEM_H

#include "bl_types.h"
#include "bl_protocol.h"

/* Control bytes. */
#define XM_SOH 0x01   /**< 128-byte block start  */
#define XM_STX 0x02   /**< 1024-byte block start */
#define XM_EOT 0x04
#define XM_ACK 0x06
#define XM_NAK 0x15
#define XM_CAN 0x18
#define XM_C   0x43   /**< 'C' = request CRC mode */

typedef enum { XMODEM, YMODEM, ZMODEM } xmodem_variant_t;

/** Byte sink for ACK/NAK/'C' back to the host. */
typedef bl_status_t (*xmodem_emit_fn)(uint8_t byte);

typedef struct {
    xmodem_variant_t variant;
    xmodem_emit_fn   emit;
    bl_image_t      *img;
    uint8_t          block_no;   /**< Expected block number.          */
    uint16_t         state;      /**< Receive FSM state.              */
    uint16_t         idx;        /**< Bytes received in current block.*/
    uint8_t          blk[1024];  /**< Current block buffer.           */
} xmodem_t;

void        xmodem_init(xmodem_t *x, xmodem_variant_t variant,
                        xmodem_emit_fn emit, bl_image_t *img);
/** Start the transfer (sends 'C' to request CRC mode). */
bl_status_t xmodem_start(xmodem_t *x);
/** Feed one received byte; returns BL_OK at EOT, BL_ERR_BUSY mid-transfer. */
bl_status_t xmodem_feed(xmodem_t *x, uint8_t byte);

#endif /* LIB_XMODEM_H */
