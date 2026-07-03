/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_mcan_samc21.c
 * \brief SAMC21 Bosch M_CAN byte-stream transport (classic CAN 2.0 and CAN-FD).
 *
 * Minimal bootloader subset of the M_CAN controller:
 *   - clocking: AHB peripheral clock via MCLK->AHBMASK, host/core clock via the
 *     CANx GCLK channel (sourced from GCLK0 = 8 MHz, see driver_clock_samc21);
 *   - one dedicated TX buffer, one RX FIFO0 (depth 4), accept-all into FIFO0;
 *   - no interrupts (polled getc/putc).
 *
 * Two build variants share this one driver — the register block is identical, only
 * a few config bits + the element data-field sizing differ (project IP-reuse rule):
 *   - classic (\c TRANSPORT=can,   default): nominal bit timing only, no bit-rate
 *     switching, 8-byte data sections, DLC == byte count (0..8);
 *   - CAN-FD  (\c TRANSPORT=canfd, \c -DBL_TRANSPORT_CANFD): CCCR.FDOE + CCCR.BRSE,
 *     a data-phase bit timing (DBTP) alongside the nominal (NBTP), 64-byte data
 *     sections (TXESC/RXESC element-size code 0x7), the FDF+BRS flags set in the TX
 *     header, and the FD DLC<->length table for DLC codes 9..15.
 *
 * Byte<->frame convention: see driver_mcan_samc21.h. TX bytes are coalesced into
 * frames flushed on fill (8 bytes classic / 64 bytes FD) or flush(); RX frame
 * payloads are drained byte by byte. This bridges the octet-oriented Transport
 * Abstraction Layer onto CAN.
 *
 * The Message RAM is a static, 4-byte-aligned SRAM buffer owned here; the M_CAN
 * addresses it through MRCFG/xxxC start-address registers. Toolchain-verified
 * build; on-target bit timing / transceiver validation is a separate TODO.
 */
#include "mcu.h"
#include "driver_mcan_samc21.h"
#include "driver_clock_samc21.h"
#include "config.h"

/* --- Data-field sizing: 8 bytes (classic) or 64 bytes (FD). ----------------
 * MCAN_ESC_CODE is the TXESC/RXESC element-size code: 0x0 -> 8 bytes, 0x7 -> 64
 * bytes. The element data[] array is sized to match so the same struct serves
 * both variants. */
#ifdef BL_TRANSPORT_CANFD
#  define MCAN_DATA_BYTES  64u
#  define MCAN_ESC_CODE    0x7u   /* 64-byte data field                        */
#else
#  define MCAN_DATA_BYTES  8u
#  define MCAN_ESC_CODE    0x0u   /* 8-byte data field                         */
#endif
#define MCAN_DATA_WORDS   (MCAN_DATA_BYTES / 4u)

/* TX buffer element header (word T1) flags — Bosch M_CAN layout, not a register
 * so defined here: [21] FDF (FD format), [20] BRS (bit-rate switch), [19:16] DLC. */
#define MCAN_ELEM_FDF     (1u << 21)
#define MCAN_ELEM_BRS     (1u << 20)

/* --- M_CAN message RAM element layout (Bosch M_CAN). ------------------------
 * Defined locally as plain 32-bit words so the layout is explicit and does not
 * depend on optional CMSIS bitfield unions. Each element: 2 header words + data. */
typedef struct {
    volatile uint32_t T0;                    /* [28:0] ID (std: ID<<18)        */
    volatile uint32_t T1;                    /* [21]FDF [20]BRS [19:16]DLC     */
    volatile uint32_t data[MCAN_DATA_WORDS]; /* up to 8 (classic) / 64 (FD)    */
} mcan_tx_elem_t;

typedef struct {
    volatile uint32_t R0;                    /* [28:0] ID                      */
    volatile uint32_t R1;                    /* [21]FDF [20]BRS [19:16]DLC     */
    volatile uint32_t data[MCAN_DATA_WORDS]; /* up to 8 (classic) / 64 (FD)    */
} mcan_rx_elem_t;

#define MCAN_RXF0_DEPTH   4u

#ifdef BL_TRANSPORT_CANFD
/* FD DLC codes: 0..8 -> that many bytes; 9..15 -> 12,16,20,24,32,48,64 bytes. */
static const uint8_t k_fd_len[16] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64
};

/** Map an FD DLC code (0..15) to its payload byte count. */
static uint8_t mcan_dlc_to_len(uint8_t dlc)
{
    return k_fd_len[dlc & 0xFu];
}

/** Map a byte count (0..64) to the smallest FD DLC code that holds it. */
static uint8_t mcan_len_to_dlc(uint8_t len)
{
    if (len <= 8u)  return len;
    if (len <= 12u) return 9u;
    if (len <= 16u) return 10u;
    if (len <= 20u) return 11u;
    if (len <= 24u) return 12u;
    if (len <= 32u) return 13u;
    if (len <= 48u) return 14u;
    return 15u;
}
#endif /* BL_TRANSPORT_CANFD */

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
static uint8_t  s_rx_buf[MCAN_DATA_BYTES];
static uint8_t  s_rx_len;
static uint8_t  s_rx_pos;

/* TX coalescing buffer (filled by putc, emitted on full / flush).              */
static uint8_t  s_tx_buf[MCAN_DATA_BYTES];
static uint8_t  s_tx_len;

/* ------------------------------------------------------------------------- */

static void mcan_send_frame(void)
{
    if (s_tx_len == 0u) return;

    /* Wait for the dedicated TX buffer 0 to be free (request no longer pending). */
    while (s_dev->TXBRP.reg & 0x1u) { }

    s_mram.tx.T0 = (s_tx_id & 0x7FFu) << 18;            /* standard 11-bit id    */

    for (uint8_t i = 0; i < MCAN_DATA_WORDS; i++)
        s_mram.tx.data[i] = 0;                          /* clear + zero-pad tail  */

#ifdef BL_TRANSPORT_CANFD
    /* FD frame: round the pending byte count up to a valid FD length, tag the
     * header FDF (FD format) + BRS (switch to the fast data phase). */
    uint8_t dlc = mcan_len_to_dlc(s_tx_len);
    s_mram.tx.T1 = MCAN_ELEM_FDF | MCAN_ELEM_BRS | ((uint32_t)dlc << 16);
#else
    s_mram.tx.T1 = ((uint32_t)s_tx_len & 0xFu) << 16;  /* DLC = byte count      */
#endif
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
#ifdef BL_TRANSPORT_CANFD
    uint8_t len = mcan_dlc_to_len(dlc);          /* FD DLC code -> byte count   */
#else
    uint8_t len = (dlc > 8u) ? 8u : dlc;         /* classic: DLC is byte count  */
#endif
    if (len > MCAN_DATA_BYTES) len = MCAN_DATA_BYTES;
    for (uint8_t i = 0; i < len; i++)
        s_rx_buf[i] = ((volatile uint8_t *)e->data)[i];
    s_rx_len = len;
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

#ifdef BL_TRANSPORT_CANFD
    /* Enable FD operation + bit-rate switching (must be set while CCE/INIT). */
    c->CCCR.reg |= CAN_CCCR_FDOE | CAN_CCCR_BRSE;

    /* Data-phase bit timing. Same 8 MHz CAN clock, DBRP=0 (prescaler /1) ->
     *   tq = 125 ns; data bit = (1 + (DTSEG1+1) + (DTSEG2+1)) tq.
     * For 2 Mbit/s -> 4 tq/bit: sync(1) + tseg1(2) + tseg2(1), sample point 75%.
     * Register fields store (value-1): DTSEG1=1, DTSEG2=0, DSJW=0.
     * (Placeholder timing like NBTP above; on-bus HW validation pending.) */
    c->DBTP.reg = CAN_DBTP_DBRP(0) | CAN_DBTP_DTSEG1(1) |
                  CAN_DBTP_DTSEG2(0) | CAN_DBTP_DSJW(0);
#endif

    /* RX FIFO0: depth, start address, data-section size (8 classic / 64 FD). */
    c->RXESC.reg = CAN_RXESC_F0DS(MCAN_ESC_CODE);
    c->RXF0C.reg = CAN_RXF0C_F0SA((uint32_t)(uintptr_t)&s_mram.rxf0[0]) |
                   CAN_RXF0C_F0S(MCAN_RXF0_DEPTH);

    /* TX: one dedicated buffer, data-section size (8 classic / 64 FD). */
    c->TXESC.reg = CAN_TXESC_TBDS(MCAN_ESC_CODE);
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
#ifdef BL_TRANSPORT_CANFD
    .name = "canfd",
#else
    .name = "can",
#endif
    .init = mcan_init, .getc = mcan_getc, .putc = mcan_putc,
    .data_ready = mcan_data_ready, .flush = mcan_flush, .probe = 0,
};
