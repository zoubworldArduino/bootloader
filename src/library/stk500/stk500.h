/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file stk500.h
 * \brief STK500v2 / STK600 message protocol (protocol library).
 *
 * Implements the AVR068/AVR069 message layer used by `avrdude -c stk500v2`
 * (and the STK600 variant) and by Arduino's serial upload on AVR. The module is
 * a byte-fed state machine: the application personality (src/app/arduino,
 * src/app/stk600) pumps received bytes in and emits responses through a sink,
 * delegating actual flash work to the image manager (\ref bl_protocol.h).
 */
#ifndef LIB_STK500_H
#define LIB_STK500_H

#include "bl_types.h"
#include "bl_protocol.h"

/* Selected STK500v2 command bytes (AVR068). */
#define STK_CMD_SIGN_ON            0x01
#define STK_CMD_GET_PARAMETER      0x03
#define STK_CMD_LOAD_ADDRESS       0x06
#define STK_CMD_ENTER_PROGMODE_ISP 0x10
#define STK_CMD_LEAVE_PROGMODE_ISP 0x11
#define STK_CMD_PROGRAM_FLASH_ISP  0x13
#define STK_CMD_READ_FLASH_ISP     0x14
#define STK_CMD_SPI_MULTI          0x1D

/* Answer status bytes. */
#define STK_STATUS_CMD_OK          0x00
#define STK_STATUS_CMD_FAILED      0xC0

/** Byte sink for emitting response bytes back to the host transport. */
typedef bl_status_t (*stk500_emit_fn)(uint8_t byte);

/** Protocol variant. */
typedef enum { STK500_V2, STK600 } stk500_variant_t;

/** Parser/engine context. */
typedef struct {
    stk500_variant_t variant;
    stk500_emit_fn   emit;       /**< Output sink (to transport).           */
    bl_image_t      *img;        /**< Image-programming session.            */
    bl_addr_t        address;    /**< Current word/byte address.            */
    uint8_t          seq;        /**< Last sequence number.                 */
    /* internal rx framing state */
    uint16_t         state;
    uint16_t         msg_len, msg_pos;
    uint8_t          checksum;
    uint8_t          body[275];  /**< Max STK500v2 message body.            */
} stk500_t;

void        stk500_init(stk500_t *s, stk500_variant_t variant,
                        stk500_emit_fn emit, bl_image_t *img);
/** Feed one received byte; a complete message is processed and answered. */
bl_status_t stk500_feed(stk500_t *s, uint8_t byte);

#endif /* LIB_STK500_H */
