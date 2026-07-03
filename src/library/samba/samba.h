/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file samba.h
 * \brief SAM-BA monitor protocol (protocol library).
 *
 * Implements the Microchip/Atmel SAM-BA boot monitor command set used by
 * `bossac` and Arduino's SAMD upload. Commands are single letters over a byte
 * transport (UART or USB-CDC), terminated by '#':
 *   N  set normal/terminal mode      V  read version string
 *   O/o write/read   byte  (8-bit)   H/h write/read half (16-bit)
 *   W/w write/read   word (32-bit)   S  send file (XMODEM)   R  receive file
 *   G  go / jump to address          Y  finalize/flash applet (extended)
 * The application personality (src/app/samba) feeds bytes in; flash work is
 * delegated to the image manager (\ref bl_protocol.h).
 */
#ifndef LIB_SAMBA_H
#define LIB_SAMBA_H

#include "bl_types.h"
#include "bl_protocol.h"

/** Byte sink for emitting monitor responses to the host transport. */
typedef bl_status_t (*samba_emit_fn)(uint8_t byte);

/** Monitor context. */
typedef struct {
    samba_emit_fn emit;       /**< Output sink (to transport).              */
    bl_image_t   *img;        /**< Image-programming session.               */
    bool          binary_mode;/**< true after 'N' (binary), false=terminal. */
    bl_addr_t     addr;       /**< Current address argument / bulk cursor.  */
    uint32_t      arg;        /**< Parsed numeric argument.                 */
    uint16_t      state;      /**< Command-line parse state.                */
    char          line[32];   /**< Command accumulation buffer.             */
    uint8_t       pos;
    uint32_t      xfer;       /**< Bytes still expected in an 'S' bulk recv.*/
    bool          xfer_flash; /**< 'S' target is the flash image (vs RAM).  */
} samba_t;

void        samba_init(samba_t *s, samba_emit_fn emit, bl_image_t *img);
/** Feed one received byte; complete commands ('#'-terminated) are executed. */
bl_status_t samba_feed(samba_t *s, uint8_t byte);

#endif /* LIB_SAMBA_H */
