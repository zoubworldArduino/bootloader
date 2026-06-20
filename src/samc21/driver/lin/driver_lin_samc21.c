/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_lin_samc21.c
 * \brief SAMC21 LIN-master byte-stream transport over SERCOM USART (FORM=LIN master).
 *
 * Reuses the SERCOM USART register revision (same as the plain USART driver: SYNCBUSY,
 * 16x oversampling baud) but selects LIN-master frame format and uses the hardware
 * LINCMD to auto-generate the break + sync + protected-identifier header at the start
 * of each frame burst. Data bytes flow as a raw byte stream (see header for the
 * byte<->LIN frame convention). Polled getc/putc, no interrupts.
 *
 * Clocking matches the USART driver: APBC peripheral clock via MCLK->APBCMASK and the
 * SERCOM core clock from GCLK0 (8 MHz) through the GCLK PCHCTRL channel.
 *
 * Toolchain-verified build; on-bus LIN slave interop (break length, classic checksum)
 * is a separate HW-validation TODO.
 */
#include "mcu.h"
#include "driver_lin_samc21.h"
#include "driver_clock_samc21.h"
#include "config.h"

static Sercom *const k_sercom[6] = { SERCOM0, SERCOM1, SERCOM2, SERCOM3, SERCOM4, SERCOM5 };
static const uint32_t k_mclk[6] = {
    MCLK_APBCMASK_SERCOM0, MCLK_APBCMASK_SERCOM1, MCLK_APBCMASK_SERCOM2,
    MCLK_APBCMASK_SERCOM3, MCLK_APBCMASK_SERCOM4, MCLK_APBCMASK_SERCOM5
};
static const uint8_t k_gclk_core[6] = {
    SERCOM0_GCLK_ID_CORE, SERCOM1_GCLK_ID_CORE, SERCOM2_GCLK_ID_CORE,
    SERCOM3_GCLK_ID_CORE, SERCOM4_GCLK_ID_CORE, SERCOM5_GCLK_ID_CORE
};

/* SERCOM USART CTRLA.FORM = 0x2 -> LIN master. CTRLB.LINCMD = 0x2 -> hardware
 * generates break + sync + PID when DATA is written (master header). */
#define LIN_FORM_MASTER   2u
#define LIN_CMD_HEADER    2u

static Sercom *s_dev;
static uint8_t s_pid;          /* protected identifier sent in each LIN header   */
static bool    s_frame_open;   /* a LIN frame burst is in progress               */

static void usart_sync(Sercom *s) { while (s->USART.SYNCBUSY.reg) {} }

static bl_status_t lin_init(const transport_cfg_t *cfg)
{
    uint8_t n = (cfg && cfg->instance < 6) ? cfg->instance : 3;
    Sercom *s = k_sercom[n];
    s_dev = s;
    s_pid = (uint8_t)((cfg && cfg->address) ? cfg->address : (uint16_t)BL_LIN_PID);
    s_frame_open = false;

    MCLK->APBCMASK.reg |= k_mclk[n];
    gclk_samc21_enable_channel(k_gclk_core[n]);

    s->USART.CTRLA.reg = SERCOM_USART_CTRLA_SWRST;
    usart_sync(s);

    uint32_t fref = SAMC21_CORE_HZ;
    uint32_t fbaud = (cfg && cfg->bitrate) ? cfg->bitrate : (uint32_t)BL_LIN_BAUD;
    uint64_t ratio = ((uint64_t)fbaud * 16u * 65536u) / fref;
    s->USART.BAUD.reg = (uint16_t)(65536u - ratio);

    uint8_t rxpo = (uint8_t)((cfg ? cfg->pin_rx_tx : 0) & 0x3);
    uint8_t txpo = (uint8_t)(((cfg ? cfg->pin_rx_tx : 0) >> 4) & 0x3);

    /* LIN master frame format on the internal generic clock. */
    s->USART.CTRLA.reg =
          SERCOM_USART_CTRLA_MODE(1)             /* USART with internal clock     */
        | SERCOM_USART_CTRLA_FORM(LIN_FORM_MASTER)
        | SERCOM_USART_CTRLA_SAMPR(0)            /* 16x oversampling              */
        | SERCOM_USART_CTRLA_RXPO(rxpo)
        | SERCOM_USART_CTRLA_TXPO(txpo);
    s->USART.CTRLB.reg =
          SERCOM_USART_CTRLB_CHSIZE(0)           /* 8-bit                         */
        | SERCOM_USART_CTRLB_RXEN
        | SERCOM_USART_CTRLB_TXEN;
    usart_sync(s);

    s->USART.CTRLA.reg |= SERCOM_USART_CTRLA_ENABLE;
    usart_sync(s);
    return BL_OK;
}

static bool lin_data_ready(void) { return s_dev && s_dev->USART.INTFLAG.bit.RXC; }

static int lin_getc(void)
{
    if (!s_dev || !s_dev->USART.INTFLAG.bit.RXC) return -1;
    return (int)(s_dev->USART.DATA.reg & 0xFF);
}

/* Issue a LIN master header (break+sync+PID) once per frame burst, then stream
 * payload bytes. The burst is closed by flush(). */
static void lin_send_header(void)
{
    while (!s_dev->USART.INTFLAG.bit.DRE) {}
    /* LINCMD=header: writing the PID to DATA generates break + sync + PID. */
    s_dev->USART.CTRLB.reg =
        (s_dev->USART.CTRLB.reg & ~SERCOM_USART_CTRLB_LINCMD_Msk)
        | SERCOM_USART_CTRLB_LINCMD(LIN_CMD_HEADER);
    usart_sync(s_dev);
    s_dev->USART.DATA.reg = s_pid;
    while (!s_dev->USART.INTFLAG.bit.DRE) {}
}

static bl_status_t lin_putc(uint8_t c)
{
    if (!s_dev) return BL_ERR;
    if (!s_frame_open) {
        lin_send_header();
        s_frame_open = true;
    }
    while (!s_dev->USART.INTFLAG.bit.DRE) {}
    s_dev->USART.DATA.reg = c;
    return BL_OK;
}

static void lin_flush(void)
{
    if (!s_dev) return;
    while (!s_dev->USART.INTFLAG.bit.TXC) {}
    s_frame_open = false;        /* next putc() starts a fresh LIN frame header */
}

const transport_drv_t lin_samc21_lin = {
    .name = "lin", .init = lin_init, .getc = lin_getc, .putc = lin_putc,
    .data_ready = lin_data_ready, .flush = lin_flush, .probe = 0,
};
