/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_can_at90can.h
 * \brief AT90CAN (Atmel AVR CAN module) byte-stream transport for the bootloader.
 *
 * AT90CAN32/64/128 embed Atmel's own CAN controller (CANGCON/CANGSTA/CANPAGE/
 * CANCDMOB/CANSTMOB/CANMSG MOb register set) — NOT the Bosch M_CAN found on the
 * SAMC21. This driver bridges that message-object controller onto the byte-
 * oriented Transport Abstraction Layer (\ref transport.h), mirroring the
 * convention used by driver_mcan_samc21.h so the protocol library (layer B) and
 * personalities (layer C) stay transport-agnostic.
 *
 * --- byte <-> CAN frame convention (bootloader-minimal) ---
 *  - Classic CAN 2.0, 11-bit standard identifiers, polled (no interrupts), one
 *    fixed nominal bit timing (default 500 kbit/s @ F_CPU = 16 MHz).
 *  - One transmit message object (MOb0) and one receive message object (MOb1).
 *  - TX: each putc() byte is coalesced; a frame is emitted when the 8-byte payload
 *    fills or flush() is called. The TX identifier is cfg->address (default
 *    \ref BL_CAN_TX_ID).
 *  - RX: MOb1 is armed accept-all (identifier mask = 0). getc()/data_ready()
 *    drain a received frame's DLC-many data bytes one at a time, then re-arm.
 *    The host's expected id is \ref BL_CAN_RX_ID; it is not enforced in this
 *    accept-all build, matching the bootloader's "any host on the bus" posture.
 *
 * \note Toolchain-verified build. The CANBT1..3 timing constants come from the
 *       Atmel AT90CAN datasheet table for a 16 MHz CAN clock; on-target bus /
 *       transceiver / sample-point validation is a separate TODO.
 */
#ifndef DRIVER_CAN_AT90CAN_H
#define DRIVER_CAN_AT90CAN_H

#include "transport.h"

/** Atmel AVR CAN byte-stream transport (classic CAN 2.0, 11-bit, polled). */
extern const transport_drv_t at90can_can;

#endif /* DRIVER_CAN_AT90CAN_H */
