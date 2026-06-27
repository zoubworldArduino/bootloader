/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_can_at90can.c
 * \brief AT90CAN Atmel AVR CAN module, byte-stream transport (classic CAN 2.0).
 *
 * Minimal bootloader subset of the Atmel CAN controller:
 *   - software reset, fixed nominal bit timing (CANBT1..3), polled operation;
 *   - MOb0 = transmit object, MOb1 = receive object (accept-all, mask = 0);
 *   - 11-bit standard identifiers only; 1..8 data bytes per frame.
 *
 * Byte<->frame convention: see driver_can_at90can.h. TX bytes are coalesced into
 * 8-byte frames flushed on fill or flush(); a received frame's payload is drained
 * byte by byte. This bridges the octet-oriented Transport Abstraction Layer onto
 * the message-object CAN controller.
 *
 * Register access uses the CANPAGE window: CANPAGE selects the active MOb (and a
 * data index that auto-increments while AINC = 0), after which CANCDMOB/CANSTMOB/
 * CANIDTn/CANIDMn/CANMSG address that object. Toolchain-verified build; on-target
 * bit-timing / transceiver validation is a separate TODO.
 */
#include "mcu.h"                 /* <avr/io.h> */
#include "driver_can_at90can.h"
#include "config.h"

#ifndef BL_CAN_TX_ID
#define BL_CAN_TX_ID  0x7AAu
#endif

/* Nominal bit timing for a 16 MHz CAN clock. The values below give 500 kbit/s
 * (16 Tq/bit) and come from the Atmel AT90CAN datasheet / CAN software-library
 * timing table. Re-tuning per cfg->bitrate is a HW-validation TODO. */
#ifndef BL_CAN_BT1
#define BL_CAN_BT1  0x06u
#endif
#ifndef BL_CAN_BT2
#define BL_CAN_BT2  0x04u
#endif
#ifndef BL_CAN_BT3
#define BL_CAN_BT3  0x13u
#endif

#define CAN_MOB_TX  0u
#define CAN_MOB_RX  1u

/* CANCDMOB CONMOB[7:6]: 00 disabled, 01 TX-enable, 10 RX-enable. */
#define CONMOB_DISABLE  (0u)
#define CONMOB_TX       (1u << CONMOB0)
#define CONMOB_RX       (1u << CONMOB1)

static uint16_t s_tx_id;        /* standard id used for outbound frames        */

/* RX drain state: bytes left in the current received frame being consumed.     */
static uint8_t  s_rx_buf[8];
static uint8_t  s_rx_len;
static uint8_t  s_rx_pos;

/* TX coalescing buffer (filled by putc, emitted on full / flush).              */
static uint8_t  s_tx_buf[8];
static uint8_t  s_tx_len;

static bool     s_open;

/* ------------------------------------------------------------------------- */

/** Select a message object (and reset the data index, auto-increment enabled). */
static inline void mob_select(uint8_t mob)
{
    CANPAGE = (uint8_t)(mob << 4);   /* MOBNB = mob, AINC = 0 (incr), INDX = 0  */
}

/** Arm MOb1 for reception, accept-all (identifier mask = 0). */
static void rx_arm(void)
{
    mob_select(CAN_MOB_RX);
    CANSTMOB = 0;
    CANIDT1 = CANIDT2 = CANIDT3 = CANIDT4 = 0;
    CANIDM1 = CANIDM2 = CANIDM3 = CANIDM4 = 0;   /* don't-care: accept any id    */
    CANCDMOB = (uint8_t)(CONMOB_RX | (8u << DLC0));
}

/* ------------------------------------------------------------------------- */

static void can_send_frame(void)
{
    if (s_tx_len == 0u) return;

    mob_select(CAN_MOB_TX);
    CANSTMOB = 0;
    CANIDT1 = (uint8_t)(s_tx_id >> 3);            /* ID[10:3]                    */
    CANIDT2 = (uint8_t)((s_tx_id << 5) & 0xE0u);  /* ID[2:0] in bits 7:5         */
    CANIDT3 = 0;
    CANIDT4 = 0;

    mob_select(CAN_MOB_TX);                       /* reset data index            */
    for (uint8_t i = 0; i < s_tx_len; i++)
        CANMSG = s_tx_buf[i];                     /* AINC: index auto-increments */

    CANCDMOB = (uint8_t)(CONMOB_TX | (s_tx_len << DLC0));   /* IDE = 0 (std)     */
    while (!(CANSTMOB & (1u << TXOK))) { }        /* wait for transmit complete  */
    CANSTMOB = 0;
    CANCDMOB = CONMOB_DISABLE;
    s_tx_len = 0;
}

static bool can_pull_rx(void)
{
    mob_select(CAN_MOB_RX);
    if (!(CANSTMOB & (1u << RXOK))) return false;

    uint8_t dlc = (uint8_t)(CANCDMOB & 0x0Fu);
    if (dlc > 8u) dlc = 8u;

    mob_select(CAN_MOB_RX);                       /* reset data index            */
    for (uint8_t i = 0; i < dlc; i++)
        s_rx_buf[i] = CANMSG;                     /* AINC: index auto-increments */
    s_rx_len = dlc;
    s_rx_pos = 0;

    rx_arm();                                     /* re-arm for the next frame   */
    return s_rx_len > 0u;
}

/* ------------------------------------------------------------------------- */

static bl_status_t can_init(const transport_cfg_t *cfg)
{
    s_tx_id  = (cfg && cfg->address) ? cfg->address : (uint16_t)BL_CAN_TX_ID;
    s_rx_len = s_rx_pos = 0;
    s_tx_len = 0;

    /* Software reset, then disable every message object. */
    CANGCON = (1u << SWRES);
    for (uint8_t m = 0; m < 15u; m++) {
        CANPAGE  = (uint8_t)(m << 4);
        CANSTMOB = 0;
        CANCDMOB = CONMOB_DISABLE;
    }

    /* Nominal bit timing (default 500 kbit/s @ 16 MHz CAN clock). */
    CANBT1 = BL_CAN_BT1;
    CANBT2 = BL_CAN_BT2;
    CANBT3 = BL_CAN_BT3;

    rx_arm();                                     /* MOb1 listens accept-all     */

    /* Enable the controller (request enable, leave standby) and wait on-bus. */
    CANGCON = (1u << ENASTB);
    while (!(CANGSTA & (1u << ENFG))) { }
    s_open = true;
    return BL_OK;
}

static bool can_data_ready(void)
{
    if (!s_open) return false;
    if (s_rx_pos < s_rx_len) return true;
    return can_pull_rx();
}

static int can_getc(void)
{
    if (!s_open) return -1;
    if (s_rx_pos >= s_rx_len) {
        if (!can_pull_rx()) return -1;
    }
    return (int)s_rx_buf[s_rx_pos++];
}

static bl_status_t can_putc(uint8_t ch)
{
    if (!s_open) return BL_ERR;
    s_tx_buf[s_tx_len++] = ch;
    if (s_tx_len >= sizeof(s_tx_buf))
        can_send_frame();
    return BL_OK;
}

static void can_flush(void)
{
    if (s_open) can_send_frame();
}

const transport_drv_t at90can_can = {
    .name = "can", .init = can_init, .getc = can_getc, .putc = can_putc,
    .data_ready = can_data_ready, .flush = can_flush, .probe = 0,
};
