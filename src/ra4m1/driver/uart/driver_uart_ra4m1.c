/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_uart_ra4m1.c
 * \brief Renesas RA4M1 SCI2 async UART, polled. SCI2 is on P301 (RXD2) / P302
 *        (TXD2) on the Arduino UNO R4. Sequence: ungate SCI2 in MSTPCRB (unlock via
 *        PRCR), mux P301/P302 to the SCI peripheral via PFS (PMR + PSEL), then set
 *        up the SCI: SCR=0 to stop, SMR=0 for 8N1 async with CKS=PCLKB/1, BRR =
 *        PCLKB/(32*baud)-1, finally SCR.TE|RE. The polled putc/getc gate on the
 *        SSR TDRE/RDRF flags. Baud is computed off the 8 MHz MOCO reset clock.
 */
#include "mcu.h"
#include "config.h"
#include "driver_uart_ra4m1.h"

static void pfs_unlock(void)  { PFS_PWPR &= (uint8_t)~PFS_PWPR_B0WI; PFS_PWPR |= PFS_PWPR_PFSWE; }
static void pfs_relock(void)  { PFS_PWPR &= (uint8_t)~PFS_PWPR_PFSWE; }

static bl_status_t u_init(const transport_cfg_t *cfg)
{
    uint32_t baud = cfg->bitrate ? cfg->bitrate : BL_UART_BAUD;

    /* Ungate SCI2: unlock the protected SYSC registers, clear the module-stop bit,
     * re-lock. A module runs when its MSTPB bit is 0. */
    SYSTEM_PRCR    = SYSTEM_PRCR_KEY_UNLOCK;
    SYSTEM_MSTPCRB &= ~SYSTEM_MSTPB_SCI2;
    SYSTEM_PRCR    = SYSTEM_PRCR_KEY_LOCK;

    /* Mux P301 -> RXD2 and P302 -> TXD2: peripheral mode (PMR) + SCI PSEL. */
    pfs_unlock();
    PFS_PmnPFS(RA4M1_SCI2_RXD_PORT, RA4M1_SCI2_RXD_PIN) = PFS_PMR | PFS_PSEL_SCI;
    PFS_PmnPFS(RA4M1_SCI2_TXD_PORT, RA4M1_SCI2_TXD_PIN) = PFS_PMR | PFS_PSEL_SCI;
    pfs_relock();

    /* Configure SCI2 for 8N1 async, polled. */
    SCI2_SCR = 0u;                       /* stop TX/RX while reconfiguring      */
    SCI2_SMR = 0u;                       /* async, 8-bit, no parity, 1 stop, /1 */
    SCI2_SEMR = 0u;                      /* no double-speed / base-clock tweaks */

    uint32_t brr = (RA4M1_PCLKB_HZ / (32u * baud));
    SCI2_BRR = (uint8_t)(brr ? brr - 1u : 0u);

    SCI2_SCR = SCR_TE | SCR_RE;          /* enable transmit + receive           */
    return BL_OK;
}

static bool u_data_ready(void) { return (SCI2_SSR & SSR_RDRF) != 0u; }

static int u_getc(void)
{
    uint8_t ssr = SCI2_SSR;
    if ((ssr & SSR_RDRF) == 0u) return -1;
    int c = (int)SCI2_RDR;
    /* Clear RDRF and any error flags by writing them back as 0. */
    SCI2_SSR = (uint8_t)(ssr & ~(SSR_RDRF | SSR_ORER | SSR_FER | SSR_PER));
    return c;
}

static bl_status_t u_putc(uint8_t c)
{
    while ((SCI2_SSR & SSR_TDRE) == 0u) { }
    SCI2_TDR = c;
    SCI2_SSR &= (uint8_t)~SSR_TDRE;      /* clear TDRE to launch the transfer   */
    return BL_OK;
}

static void u_flush(void) { while ((SCI2_SSR & SSR_TDRE) == 0u) { } }

const transport_drv_t ra4m1_uart = {
    .name = "uart", .init = u_init, .getc = u_getc, .putc = u_putc,
    .data_ready = u_data_ready, .flush = u_flush, .probe = 0,
};
