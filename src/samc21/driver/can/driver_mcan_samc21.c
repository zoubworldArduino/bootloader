/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_mcan_samc21.c
 * \brief SAMC21 Bosch M_CAN byte-stream transport (classic CAN 2.0, 11-bit IDs).
 *
 * Minimal bootloader subset of the M_CAN controller:
 *   - clocking: AHB peripheral clock via MCLK->AHBMASK, host/core clock via the
 *     CANx GCLK channel (sourced from GCLK0 = 8 MHz, see driver_clock_samc21);
 *   - nominal bit timing only (no FD, no bit-rate switching);
 *   - one dedicated TX buffer, one RX FIFO0 (depth 4), accept-all into FIFO0;
 *   - 8-byte data sections; no interrupts (polled getc/putc).
 *
 * Byte<->frame convention: see driver_mcan_samc21.h. TX bytes are coalesced into
 * 8-byte frames flushed on fill or flush(); RX frame payloads are drained byte by
 * byte. This bridges the octet-oriented Transport Abstraction Layer onto CAN.
 *
 * The Message RAM is a static, 4-byte-aligned SRAM buffer owned here; the M_CAN
 * addresses it through MRCFG/xxxC start-address registers. Toolchain-verified
 * build; on-target bit timing / transceiver validation is a separate TODO.
 */
#include "mcu.h"
#include "driver_mcan_samc21.h"
#include "driver_clock_samc21.h"
#include "config.h"

/* --- M_CAN message RAM element layout (Bosch M_CAN, classic frame). --------
 * Defined locally as plain 32-bit words so the layout is explicit and does not
 * depend on optional CMSIS bitfield unions. Each element: 2 header words + data. */
typedef struct {
    volatile uint32_t T0;        /* [28:0] ID (left-aligned for std: ID<<18)   */
    volatile uint32_t T1;        /* [19:16] DLC                                */
    volatile uint32_t data[2];   /* up to 8 data bytes                         */
} mcan_tx_elem_t;

typedef struct {
    volatile uint32_t R0;        /* [28:0] ID                                  */
    volatile uint32_t R1;        /* [19:16] DLC                                */
    volatile uint32_t data[2];   /* up to 8 data bytes                         */
} mcan_rx_elem_t;

#define MCAN_RXF0_DEPTH   4u

/* Static Message RAM: 1 TX buffer + RXF0_DEPTH RX FIFO0 elements. M_CAN requires
 * 4-byte alignment; place it in plain BSS (SAMC21 SRAM at 0x20000000). */
static struct {
    mcan_tx_elem_t tx;
    mcan_rx_elem_t rxf0[MCAN_RXF0_DEPTH];
} s_mram __attribute__((aligned(4)));

static Can *const k_can[2] = { CAN0, CAN1 };
static const uint32_t k_ahb[2] = { MCLK_AHBMASK_CAN0, MCLK_AHBMASK_CAN1 };
static const uint8_t  k_gclk[2] = { CAN0_GCLK_ID, CAN1_GCLK_ID };

static Can     *s_dev;
static uint32_t s_tx_id;            /* standard id used for outbound frames     */

/* RX drain state: bytes left in the current RX FIFO0 element being consumed.   */
static uint8_t  s_rx_buf[8];
static uint8_t  s_rx_len;
static uint8_t  s_rx_pos;

/* TX coalescing buffer (filled by putc, emitted on full / flush).              */
static uint8_t  s_tx_buf[8];
static uint8_t  s_tx_len;

/* ------------------------------------------------------------------------- */

static void mcan_send_frame(void)
{
    if (s_tx_len == 0u) return;

    /* Wait for the dedicated TX buffer 0 to be free (request no longer pending). */
    while (s_dev->TXBRP.reg & 0x1u) { }

    s_mram.tx.T0 = (s_tx_id & 0x7FFu) << 18;            /* standard 11-bit id    */
    s_mram.tx.T1 = ((uint32_t)s_tx_len & 0xFu) << 16;  /* DLC = byte count      */
    s_mram.tx.data[0] = 0;
    s_mram.tx.data[1] = 0;
    for (uint8_t i = 0; i < s_tx_len; i++)
        ((volatile uint8_t *)s_mram.tx.data)[i] = s_tx_buf[i];

    s_dev->TXBAR.reg = CAN_TXBAR_AR0;                  /* add request, buffer 0  */
    while (s_dev->TXBRP.reg & 0x1u) { }                /* wait until transmitted */
    s_tx_len = 0;
}

static bool mcan_pull_rx(void)
{
    /* A frame is waiting if RX FIFO0 fill level is non-zero. */
    uint32_t f0s = s_dev->RXF0S.reg;
    uint32_t fill = f0s & CAN_RXF0S_F0FL_Msk;
    if (fill == 0u) return false;

    uint32_t gi = (f0s & CAN_RXF0S_F0GI_Msk) >> CAN_RXF0S_F0GI_Pos;
    if (gi >= MCAN_RXF0_DEPTH) gi = 0;
    mcan_rx_elem_t *e = &s_mram.rxf0[gi];

    uint8_t dlc = (uint8_t)((e->R1 >> 16) & 0xFu);
    if (dlc > 8u) dlc = 8u;
    for (uint8_t i = 0; i < dlc; i++)
        s_rx_buf[i] = ((volatile uint8_t *)e->data)[i];
    s_rx_len = dlc;
    s_rx_pos = 0;

    /* Acknowledge the element so the controller can reuse it. */
    s_dev->RXF0A.reg = CAN_RXF0A_F0AI(gi);
    return s_rx_len > 0u;
}

/* ------------------------------------------------------------------------- */

static bl_status_t mcan_init(const transport_cfg_t *cfg)
{
    uint8_t n = (cfg && cfg->instance < 2u) ? cfg->instance : 0u;
    Can *c = k_can[n];
    s_dev = c;
    s_tx_id = cfg && cfg->address ? cfg->address : (uint32_t)BL_CAN_TX_ID;
    s_rx_len = s_rx_pos = 0;
    s_tx_len = 0;

    MCLK->AHBMASK.reg |= k_ahb[n];          /* CAN host (AHB) clock              */
    gclk_samc21_enable_channel(k_gclk[n]);  /* CAN core clock from GCLK0 (8 MHz) */

    /* Enter init + config-change-enable. */
    c->CCCR.reg |= CAN_CCCR_INIT;
    while (!(c->CCCR.reg & CAN_CCCR_INIT)) { }
    c->CCCR.reg |= CAN_CCCR_CCE;

    /* Message RAM base. On SAMC21 the M_CAN sees system SRAM directly; MRCFG
     * selects the bus access. xxxC registers take element start addresses. */
    c->MRCFG.reg = 0x00000002u;             /* DTR/RTR default bus qos           */

    /* Nominal bit timing. With an 8 MHz CAN clock and NBRP=1 (prescaler /1):
     *   tq = 1/8 MHz = 125 ns; bit = (1 + (NTSEG1+1) + (NTSEG2+1)) tq.
     * For 500 kbit/s -> 16 tq/bit: sync(1) + tseg1(13) + tseg2(2).
     * Register fields store (value-1): NTSEG1=12, NTSEG2=1, NSJW=1, NBRP=0.
     * (cfg->bitrate is recorded but this minimal build hardcodes 500k timing;
     *  retuning per bitrate is a HW-validation TODO.) */
    (void)cfg;
    c->NBTP.reg = CAN_NBTP_NBRP(0) | CAN_NBTP_NTSEG1(12) |
                  CAN_NBTP_NTSEG2(1) | CAN_NBTP_NSJW(1);

    /* RX FIFO0: depth, start address, 8-byte data section. */
    c->RXESC.reg = CAN_RXESC_F0DS(0);       /* F0DS=0 -> 8 data bytes            */
    c->RXF0C.reg = CAN_RXF0C_F0SA((uint32_t)(uintptr_t)&s_mram.rxf0[0]) |
                   CAN_RXF0C_F0S(MCAN_RXF0_DEPTH);

    /* TX: one dedicated buffer, 8-byte data section. */
    c->TXESC.reg = CAN_TXESC_TBDS(0);       /* TBDS=0 -> 8 data bytes            */
    c->TXBC.reg  = CAN_TXBC_TBSA((uint32_t)(uintptr_t)&s_mram.tx) |
                   CAN_TXBC_NDTB(1);

    /* Global filter: accept all non-matching std+ext frames into FIFO0
     * (ANFS=0, ANFE=0). No filter elements configured -> all frames non-matching. */
    c->GFC.reg = CAN_GFC_ANFS(0) | CAN_GFC_ANFE(0);
    c->SIDFC.reg = 0;                       /* no standard id filters            */
    c->XIDFC.reg = 0;                       /* no extended id filters            */

    /* Leave config, leave init -> controller goes on-bus. */
    c->CCCR.reg &= ~CAN_CCCR_CCE;
    c->CCCR.reg &= ~CAN_CCCR_INIT;
    while (c->CCCR.reg & CAN_CCCR_INIT) { }
    return BL_OK;
}

static bool mcan_data_ready(void)
{
    if (!s_dev) return false;
    if (s_rx_pos < s_rx_len) return true;
    return mcan_pull_rx();
}

static int mcan_getc(void)
{
    if (!s_dev) return -1;
    if (s_rx_pos >= s_rx_len) {
        if (!mcan_pull_rx()) return -1;
    }
    return (int)s_rx_buf[s_rx_pos++];
}

static bl_status_t mcan_putc(uint8_t ch)
{
    if (!s_dev) return BL_ERR;
    s_tx_buf[s_tx_len++] = ch;
    if (s_tx_len >= sizeof(s_tx_buf))
        mcan_send_frame();
    return BL_OK;
}

static void mcan_flush(void)
{
    if (s_dev) mcan_send_frame();
}

const transport_drv_t mcan_samc21_can = {
    .name = "can", .init = mcan_init, .getc = mcan_getc, .putc = mcan_putc,
    .data_ready = mcan_data_ready, .flush = mcan_flush, .probe = 0,
};
