/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_mcan_samc21.h
 * \brief SAMC21 Bosch M_CAN (CAN0/CAN1) byte-stream transport for the bootloader.
 *
 * The M_CAN controller is message-oriented, but the Transport Abstraction Layer
 * (\ref transport.h) is byte-oriented. This driver bridges the two with a simple,
 * documented convention (see byte<->frame mapping below) so the protocol library
 * (layer B) and personalities (layer C) stay transport-agnostic.
 *
 * The same driver serves two build variants (the register block is identical,
 * only config bits + element data sizing differ): classic CAN (\c TRANSPORT=can)
 * and CAN-FD (\c TRANSPORT=canfd, \c -DBL_TRANSPORT_CANFD — FDOE+BRSE, DBTP data
 * timing, 64-byte frames, FDF/BRS header flags, FD DLC table). One \ref
 * transport_drv_t symbol \ref mcan_samc21_can is exported either way; its \c name
 * field reports "can" or "canfd" to match the active build.
 *
 * --- byte <-> CAN frame convention (bootloader-minimal) ---
 *  - Classic build: CAN 2.0, 11-bit standard identifiers, nominal bit timing only
 *    (no bit-rate switching), 8 data bytes per frame.
 *  - FD build: FD frame format with bit-rate switching, up to 64 data bytes per
 *    frame; 11-bit standard identifiers; nominal + data-phase bit timing.
 *  - TX: each transport putc() that the caller emits is buffered; a frame is sent
 *    when the 8-byte payload fills up or flush() is called. The TX identifier is
 *    cfg->address (the "device" CAN id, default \ref BL_CAN_TX_ID).
 *  - RX: incoming frames are accepted into RX FIFO0 (no hardware filtering: the
 *    Global Filter Configuration routes non-matching frames to FIFO0). Their data
 *    bytes are drained one at a time by getc()/data_ready(), DLC-many bytes per
 *    frame. The RX identifier the host should use is \ref BL_CAN_RX_ID; it is not
 *    enforced in this minimal build (accept-all), matching the bootloader's "any
 *    host on the bus" posture; documented as a HW-validation TODO.
 *
 * This keeps the wire framing trivial (1..8 useful data bytes per frame) and lets
 * the existing octet-stream protocol run unmodified over CAN.
 *
 * Message RAM (TX buffer + RX FIFO0 + minimal standard-filter) lives in a static
 * SRAM buffer owned by this driver; only one CAN instance is active at a time.
 *
 * \note Toolchain-verified build only. Bit timing numbers assume the 8 MHz core
 *       clock fed to the CAN GCLK channel (see driver_clock_samc21). On-target
 *       validation (real bus, transceiver, exact sample point) is a separate TODO.
 */
#ifndef DRIVER_MCAN_SAMC21_H
#define DRIVER_MCAN_SAMC21_H

#include "transport.h"

/** Standard M_CAN byte-stream transport. cfg->instance selects CAN0 (0) or CAN1 (1). */
extern const transport_drv_t mcan_samc21_can;

#endif /* DRIVER_MCAN_SAMC21_H */
