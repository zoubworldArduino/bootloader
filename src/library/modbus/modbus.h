/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file modbus.h
 * \brief Modbus RTU slave/server bootloader personality (firmware download).
 *
 * Minimal, transport-agnostic Modbus RTU server: a host (Modbus master) pushes the
 * application image into the device with Write Multiple Registers, and drives a
 * couple of control registers to erase and to jump. Frame-oriented in the spirit of
 * canopen.h: the engine consumes one received RTU frame and may produce one response
 * frame. It is built on the image manager (bl_protocol.h) for sequential flash
 * programming — it never touches flash directly. The personality (src/app/modbus)
 * bridges this to the byte-stream USART/RS-485 transport and owns the jump policy.
 *
 * RTU frame layout:  [addr][FC][data...][CRC16_lo][CRC16_hi]
 *   - addr is validated against MODBUS_SLAVE_ADDR (+ broadcast 0x00),
 *   - CRC is CRC-16/Modbus (poly 0xA001 reflected, init 0xFFFF), little-endian,
 *   - a frame with a bad CRC or a non-matching address is silently ignored
 *     (no response), per the Modbus standard; a broadcast is acted on but not
 *     answered.
 *
 * Supported function-code subset (enough to flash):
 *   - FC 0x10 Write Multiple Registers — FIRMWARE PAYLOAD channel. The written
 *     register bytes (big-endian on the wire) are concatenated and streamed
 *     sequentially to the image manager from app_base (internal auto-incrementing
 *     memory transfer address). The register start address is not used as a flash
 *     address. Reply echoes addr+FC+start+qty.
 *   - FC 0x06 Write Single Register — CONTROL registers (see map below). Reply
 *     echoes the request.
 *   - FC 0x03 Read Holding Registers — status/version readback (optional helper).
 *   - any other FC → exception [addr][FC|0x80][0x01 ILLEGAL FUNCTION].
 *   - unknown register on FC 0x06/0x03 → exception 0x02 ILLEGAL DATA ADDRESS.
 *
 * Control / holding register map:
 *   0x0000 CONTROL  (W, FC 0x06)  write 0x0001 = erase the application region.
 *   0x0001 GO       (W, FC 0x06)  write 0x0001 = finalize image + request jump.
 *   0x0002 STATUS   (R, FC 0x03)  current state: 0 idle, 1 erased/ready, 2 done.
 *   0x0003 VERSION  (R, FC 0x03)  personality version word.
 */
#ifndef LIB_MODBUS_H
#define LIB_MODBUS_H

#include "bl_types.h"
#include "bl_protocol.h"

/** This server's fixed unit address (configurable at build time). */
#ifndef MODBUS_SLAVE_ADDR
#define MODBUS_SLAVE_ADDR    0x01u
#endif
#define MODBUS_BROADCAST     0x00u   /**< broadcast address: act, do not reply  */

/** Largest RTU ADU (addr + 252 PDU + 2 CRC). */
#define MODBUS_RTU_MAX       256u

/** Supported function codes. */
#define MODBUS_FC_READ_HOLDING    0x03u  /**< Read Holding Registers           */
#define MODBUS_FC_WRITE_SINGLE    0x06u  /**< Write Single Register (control)  */
#define MODBUS_FC_WRITE_MULTIPLE  0x10u  /**< Write Multiple Registers (data)  */
#define MODBUS_EXC_FLAG           0x80u  /**< OR'd into FC for exception reply */

/** Exception codes. */
#define MODBUS_EX_ILLEGAL_FUNCTION   0x01u  /**< unsupported function code      */
#define MODBUS_EX_ILLEGAL_DATA_ADDR  0x02u  /**< register address out of range */
#define MODBUS_EX_ILLEGAL_DATA_VALUE 0x03u  /**< quantity/byte-count invalid   */
#define MODBUS_EX_DEVICE_FAILURE     0x04u  /**< flash erase/write failed       */

/** Register map (see file header). */
#define MODBUS_REG_CONTROL   0x0000u
#define MODBUS_REG_GO        0x0001u
#define MODBUS_REG_STATUS    0x0002u
#define MODBUS_REG_VERSION   0x0003u

#define MODBUS_CMD_ERASE     0x0001u  /**< CONTROL value that triggers erase     */
#define MODBUS_GO_RUN        0x0001u  /**< GO value that finalizes + jumps       */
#define MODBUS_VERSION       0x0100u  /**< reported VERSION word                  */

/** STATUS register values. */
#define MODBUS_STATUS_IDLE   0x0000u
#define MODBUS_STATUS_READY  0x0001u  /**< app region erased, ready to program   */
#define MODBUS_STATUS_DONE   0x0002u  /**< image finalized, jump requested       */

/** Modbus RTU server context. */
typedef struct {
    bl_image_t *img;      /**< Image-manager session (flash sink).           */
    uint8_t     addr;     /**< This server's unit address.                   */
    uint16_t    status;   /**< STATUS register value (MODBUS_STATUS_*).      */
    bool        erased;   /**< CONTROL erase has been performed.             */
    bool        go;       /**< GO = run was requested.                       */
    bool        done;     /**< Image finalized / jump requested.            */
} modbus_t;

/** Bind the engine to an image session and a unit address (0 → broadcast-only,
 *  so pass MODBUS_SLAVE_ADDR). */
void modbus_init(modbus_t *m, bl_image_t *img, uint8_t addr);

/**
 * Feed one received RTU frame and advance the server.
 * \param m        engine context.
 * \param req      received frame bytes [addr][FC][data...][CRC_lo][CRC_hi].
 * \param reqlen   number of bytes in \p req (CRC included).
 * \param resp     filled with the response ADU to transmit (when returning true).
 * \param resplen  set to the number of response bytes (0 when returning false).
 * \return true if \p resp (\p resplen bytes) must be sent, false if the frame is
 *         ignored (bad CRC, address mismatch) or was a broadcast (no reply).
 */
bool modbus_feed(modbus_t *m, const uint8_t *req, uint16_t reqlen,
                 uint8_t *resp, uint16_t *resplen);

/** \return true once GO was written (image finalized, ready to jump). */
bool modbus_complete(const modbus_t *m);

#endif /* LIB_MODBUS_H */
