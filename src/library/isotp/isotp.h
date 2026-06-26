/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file isotp.h
 * \brief ISO-TP (ISO 15765-2) segmentation/reassembly over classic CAN (8 bytes).
 *
 * Transport-agnostic, frame-oriented helper (layer B) used by the UDS bootloader
 * personality to move PDUs larger than a single 7-byte CAN payload. Mirrors the
 * canopen.h style: it consumes/produces one classic CAN frame (11-bit id + up to
 * 8 data bytes) at a time and never touches the bus or flash directly. No malloc:
 * the reassembly buffer is supplied by the caller at init().
 *
 * Reception (RX): Single Frame (SF, PCI 0x0n, <=7 bytes) yields a PDU at once;
 * First Frame (FF, 0x1n + 12-bit length) is buffered and answered with a Flow
 * Control (FC, 0x30 CTS, BS=0, STmin=0); Consecutive Frames (CF, 0x2n, 4-bit
 * sequence number with 15->0 rollover) append until the declared length is met.
 *
 * Transmission (TX): a PDU <=7 bytes is sent as a single SF; otherwise an FF is
 * emitted, the peer's FC (CTS) is awaited, then all CFs are streamed back-to-back
 * (BS/STmin from the peer are ignored — "simple" burst mode per the spec note).
 */
#ifndef LIB_ISOTP_H
#define LIB_ISOTP_H

#include "bl_types.h"

/** Default diagnostic CAN ids (ISO 15765-4 OBD: ECU rx 0x7E0, tx 0x7E8). */
#ifndef ISOTP_RX_ID
#define ISOTP_RX_ID   0x7E0u   /**< id the server receives requests on.  */
#endif
#ifndef ISOTP_TX_ID
#define ISOTP_TX_ID   0x7E8u   /**< id the server sends responses on.    */
#endif

/** ISO-TP protocol control information (high nibble of byte 0). */
#define ISOTP_PCI_SF   0x0u    /**< Single Frame.       */
#define ISOTP_PCI_FF   0x1u    /**< First Frame.        */
#define ISOTP_PCI_CF   0x2u    /**< Consecutive Frame.  */
#define ISOTP_PCI_FC   0x3u    /**< Flow Control.       */

/** Flow Control flow-status values (low nibble of an FC byte 0). */
#define ISOTP_FS_CTS   0x0u    /**< Clear To Send.      */
#define ISOTP_FS_WAIT  0x1u    /**< Wait.               */
#define ISOTP_FS_OVFLW 0x2u    /**< Buffer overflow.    */

/** A classic CAN 2.0 frame (11-bit id, up to 8 data bytes). */
typedef struct {
    uint16_t id;          /**< 11-bit standard identifier.  */
    uint8_t  len;         /**< Data length (DLC), 0..8.     */
    uint8_t  data[8];     /**< Payload bytes.               */
} isotp_frame_t;

/** Result of feeding one received CAN frame to the RX state machine. */
typedef enum {
    ISOTP_RX_NONE = 0,    /**< Frame consumed, no PDU and nothing to emit.   */
    ISOTP_RX_FC,          /**< Emit the Flow Control frame returned in *out. */
    ISOTP_RX_DONE,        /**< A full PDU is ready (isotp_rx_data/size).     */
    ISOTP_RX_IGNORE,      /**< Frame not for us / malformed; ignored.        */
} isotp_rx_t;

/** State of the TX segmentation iterator. */
typedef enum {
    ISOTP_TX_FRAME = 0,   /**< *out holds the next frame to send.            */
    ISOTP_TX_WAIT_FC,     /**< Awaiting peer Flow Control (call isotp_tx_fc).*/
    ISOTP_TX_DONE,        /**< Whole PDU sent.                               */
} isotp_tx_t;

/** ISO-TP endpoint context (one RX reassembly + one TX segmentation at a time). */
typedef struct {
    uint16_t  rx_id, tx_id;     /**< CAN ids for incoming / outgoing frames.   */
    uint8_t  *rx_buf;           /**< Caller-owned reassembly buffer.           */
    uint16_t  rx_cap;           /**< Capacity of \ref rx_buf (bytes).          */
    uint16_t  rx_len;           /**< Declared total PDU length.                */
    uint16_t  rx_idx;           /**< Bytes reassembled so far.                 */
    uint8_t   rx_sn;            /**< Expected next CF sequence number.         */
    bool      rx_active;        /**< Multi-frame reception in progress.        */

    const uint8_t *tx_data;     /**< PDU being segmented (caller-owned).       */
    uint16_t  tx_len;           /**< PDU length.                               */
    uint16_t  tx_idx;           /**< Bytes already emitted.                    */
    uint8_t   tx_sn;            /**< Next CF sequence number to emit.          */
    uint8_t   tx_state;         /**< Internal TX FSM (see isotp.c).            */
} isotp_t;

/** Bind an endpoint to its CAN ids and a caller-owned reassembly buffer. */
void isotp_init(isotp_t *t, uint16_t rx_id, uint16_t tx_id,
                uint8_t *rx_buf, uint16_t rx_cap);

/**
 * Feed one received CAN frame to the reassembly engine.
 * \param in   received frame.
 * \param out  filled with a Flow Control frame when returning ISOTP_RX_FC.
 * \return see \ref isotp_rx_t.
 */
isotp_rx_t isotp_rx_frame(isotp_t *t, const isotp_frame_t *in, isotp_frame_t *out);

/** \return pointer to the last fully reassembled PDU (valid after ISOTP_RX_DONE). */
const uint8_t *isotp_rx_data(const isotp_t *t);
/** \return length of the last fully reassembled PDU. */
uint16_t       isotp_rx_size(const isotp_t *t);

/** Begin segmenting a PDU for transmission (data is borrowed, not copied). */
void       isotp_tx_begin(isotp_t *t, const uint8_t *data, uint16_t len);
/** Produce the next outgoing frame; see \ref isotp_tx_t for the control flow. */
isotp_tx_t isotp_tx_next(isotp_t *t, isotp_frame_t *out);
/** Apply a received Flow Control while in ISOTP_TX_WAIT_FC (CTS resumes CFs). */
bl_status_t isotp_tx_fc(isotp_t *t, const isotp_frame_t *fc);

#endif /* LIB_ISOTP_H */
