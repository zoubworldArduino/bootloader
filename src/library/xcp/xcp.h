/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file xcp.h
 * \brief XCP (ASAM MCD-1 XCP) slave — flash-programming sequence as a bootloader
 *        personality engine. Transport-agnostic, MCU-agnostic (layer B).
 *
 * A host (XCP master, e.g. an MCD tool) drives the standard PGM sequence to push
 * an application image into the device:
 *
 *   CONNECT -> PROGRAM_START -> PROGRAM_CLEAR -> SET_MTA -> PROGRAM[/PROGRAM_NEXT]*
 *           -> PROGRAM_RESET
 *
 * Frame-oriented: the engine consumes one received XCP command packet (CTO, the
 * Command Transfer Object whose first byte is the command PID in data[0]) and
 * produces one response packet (positive response 0xFF, or error 0xFE + code).
 * It is built on the image manager (bl_protocol.h) for sequential flash
 * programming — it never touches flash directly. The personality (src/app/xcp)
 * bridges this to a byte-stream transport and owns the jump policy. Mirrors the
 * canopen.h library style (init / feed(req->resp) / complete).
 *
 * Supported command PID subset (data[0]):
 *  - 0xFF CONNECT        announce resources (PGM supported), comm mode, versions,
 *  - 0xFE DISCONNECT     clear the connection,
 *  - 0xFD GET_STATUS     minimal session/protection status,
 *  - 0xF6 SET_MTA        latch the 32-bit Memory Transfer Address (data[4..7]),
 *  - 0xD2 PROGRAM_START  return the PGM parameters (MAX_CTO/BS/ST...),
 *  - 0xD1 PROGRAM_CLEAR  erase the application region (via the image manager),
 *  - 0xD0 PROGRAM        write N elements (data[1]=N) at the MTA, MTA auto-incr,
 *  - 0xDA PROGRAM_NEXT   continuation of a programming block (same as PROGRAM),
 *  - 0xCF PROGRAM_RESET  end of programming -> flush + mark complete (-> jump).
 */
#ifndef LIB_XCP_H
#define LIB_XCP_H

#include "bl_types.h"
#include "bl_protocol.h"

/* --- XCP command PIDs (request, in data[0]) -------------------------------- */
#define XCP_CMD_CONNECT         0xFFu
#define XCP_CMD_DISCONNECT      0xFEu
#define XCP_CMD_GET_STATUS      0xFDu
#define XCP_CMD_SYNCH           0xFCu
#define XCP_CMD_SET_MTA         0xF6u
#define XCP_CMD_PROGRAM_START   0xD2u
#define XCP_CMD_PROGRAM_CLEAR   0xD1u
#define XCP_CMD_PROGRAM         0xD0u
#define XCP_CMD_PROGRAM_NEXT    0xDAu
#define XCP_CMD_PROGRAM_RESET   0xCFu

/* --- XCP response packet identifiers (response, in data[0]) ---------------- */
#define XCP_PID_RES             0xFFu   /**< positive response               */
#define XCP_PID_ERR             0xFEu   /**< error response (+ error code)   */

/* --- XCP error codes (response data[1]) ------------------------------------ */
#define XCP_ERR_CMD_SYNCH       0x00u
#define XCP_ERR_CMD_BUSY        0x10u
#define XCP_ERR_CMD_UNKNOWN     0x20u   /**< unknown / unsupported command   */
#define XCP_ERR_CMD_SYNTAX      0x21u   /**< packet syntax invalid           */
#define XCP_ERR_OUT_OF_RANGE    0x22u   /**< parameter out of range          */
#define XCP_ERR_WRITE_PROTECTED 0x23u
#define XCP_ERR_ACCESS_DENIED   0x24u
#define XCP_ERR_PGM_ACTIVE      0x28u
#define XCP_ERR_SEQUENCE        0x29u   /**< sequence error (wrong state)    */
#define XCP_ERR_MEMORY_OVERFLOW 0x30u
#define XCP_ERR_GENERIC         0x31u

/* --- CONNECT resource bits (response data[1]) ------------------------------ */
#define XCP_RESOURCE_CAL_PAG    0x01u   /**< calibration / paging            */
#define XCP_RESOURCE_DAQ        0x04u   /**< data acquisition                */
#define XCP_RESOURCE_STIM       0x08u   /**< stimulation                     */
#define XCP_RESOURCE_PGM        0x10u   /**< programming (flash) supported   */

/** Maximum CTO/DTO size we negotiate (8 bytes — a single CAN/USART frame). */
#define XCP_MAX_CTO             8u
#define XCP_MAX_DTO             8u

/** XCP slave (flash-programming) engine context. */
typedef struct {
    bl_image_t *img;        /**< Image-manager session (flash sink).         */
    uint32_t    mta;        /**< Current Memory Transfer Address.            */
    uint8_t     mta_ext;    /**< MTA address extension (unused, echoed).     */
    bool        connected;  /**< CONNECT received.                           */
    bool        pgm_active; /**< PROGRAM_START received (programming open).  */
    bool        done;       /**< PROGRAM_RESET received -> ready to jump.    */
} xcp_t;

/** Bind the engine to an image session (resets the state machine). */
void xcp_init(xcp_t *x, bl_image_t *img);

/**
 * Feed one received XCP command packet and advance the slave state machine.
 * \param x        engine context.
 * \param req      received command packet (req[0] = command PID).
 * \param reqlen   number of valid bytes in \p req.
 * \param resp     filled with the response packet to transmit.
 * \param resplen  set to the number of response bytes produced.
 * \return true if \p resp (\p *resplen bytes) must be sent, false if nothing is
 *         emitted (empty request).
 */
bool xcp_feed(xcp_t *x, const uint8_t *req, uint8_t reqlen,
              uint8_t *resp, uint8_t *resplen);

/** \return true once PROGRAM_RESET has ended the programming sequence. */
bool xcp_complete(const xcp_t *x);

#endif /* LIB_XCP_H */
