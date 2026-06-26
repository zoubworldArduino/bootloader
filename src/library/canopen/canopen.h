/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file canopen.h
 * \brief CANopen SDO-server bootloader personality (CiA 302 firmware download).
 *
 * Minimal, transport-agnostic SDO download server: a host (SDO client) pushes the
 * application image into the device by writing the "Program Data" object
 * (0x1F50 sub 1) via expedited or segmented SDO download. An optional write of the
 * "Program Control" object (0x1F51 sub 1 = start) triggers the jump to the app.
 *
 * Frame-oriented: the engine consumes one received CAN frame (11-bit id + 1..8
 * data bytes) and may produce one response frame. It is built on the image manager
 * (bl_protocol.h) for sequential flash programming — it never touches flash
 * directly. The personality (src/app/canopen) bridges this to the byte-stream CAN
 * transport and owns the jump policy. Mirrors the blhex.h library style.
 *
 * Supported SDO subset (client command specifier = ccs):
 *  - ccs=1  Initiate Domain Download (expedited 0x2x and segmented 0x21),
 *  - ccs=0  Download Domain Segment (toggle bit + last-segment flag),
 *  - server replies: 0x60 initiate ack, 0x20|t<<4 segment ack, 0x80 abort.
 */
#ifndef LIB_CANOPEN_H
#define LIB_CANOPEN_H

#include "bl_types.h"
#include "bl_protocol.h"

/** Default CANopen node-id (configurable at build time). */
#ifndef CANOPEN_NODE_ID
#define CANOPEN_NODE_ID   0x7Fu
#endif

/** SDO COB-ID bases (CiA 301): rx = request (client->server), tx = response. */
#define CANOPEN_SDO_RX(id)   (0x600u + (id))   /**< server receives requests here */
#define CANOPEN_SDO_TX(id)   (0x580u + (id))   /**< server sends responses here    */

/** Object dictionary entries used for firmware download (CiA 302). */
#define CANOPEN_IDX_PROGRAM_DATA      0x1F50u  /**< Download Program Data         */
#define CANOPEN_IDX_PROGRAM_CONTROL   0x1F51u  /**< Program Control (start/stop)  */
#define CANOPEN_SUB_PROGRAM           0x01u    /**< sub-index 1 = the program     */
#define CANOPEN_PROGRAM_START         0x01u    /**< Program Control value = start */

/** A classic CAN 2.0 frame (11-bit id, up to 8 data bytes). */
typedef struct {
    uint16_t id;          /**< 11-bit standard identifier.        */
    uint8_t  len;         /**< Data length (DLC), 0..8.           */
    uint8_t  data[8];     /**< Payload bytes.                     */
} canopen_frame_t;

/** SDO download server context. */
typedef struct {
    bl_image_t *img;          /**< Image-manager session (flash sink).      */
    uint8_t     node_id;      /**< This node's CANopen id.                  */
    bool        in_download;  /**< Segmented download in progress.          */
    bool        toggle;       /**< Expected toggle bit for the next segment.*/
    uint32_t    expect_size;  /**< Declared total size (0 if not indicated).*/
    uint32_t    recv_size;    /**< Bytes written so far.                    */
    bool        jump;         /**< "Program Control = start" was requested. */
    bool        done;         /**< Download finished / jump requested.      */
} canopen_t;

/** Bind the engine to an image session and a node-id (0 → CANOPEN_NODE_ID). */
void canopen_init(canopen_t *co, bl_image_t *img, uint8_t node_id);

/**
 * Feed one received CAN frame and advance the SDO state machine.
 * \param co   engine context.
 * \param req  received frame (id + data + len).
 * \param resp filled with the response frame to transmit (when returning true).
 * \return true if \p resp must be sent on the bus, false if the frame is ignored.
 */
bool canopen_feed(canopen_t *co, const canopen_frame_t *req, canopen_frame_t *resp);

/** \return true once the image is fully downloaded / a start was requested. */
bool canopen_complete(const canopen_t *co);

#endif /* LIB_CANOPEN_H */
