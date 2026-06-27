/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_saml11.c
 * \brief ATSAML11 SERCOM0 USART transport, FLAT register style. Polled async USART,
 *        internal clock, 16x oversampling. Same register revision as the SAML21/
 *        SAMC21 SERCOM but accessed through the flat macros in saml11_regs.h; the
 *        peripheral bus clock is gated via MCLK->APBCMASK and the core clock comes
 *        from a GCLK peripheral channel (PCHCTRL). Exports the standard
 *        `sercom_saml11_usart` so the shared app_transport binds it unchanged.
 */
#include "mcu.h"
#include "driver_sercom_saml11.h"
#include "driver_clock_saml11.h"

static void usart_sync(void) { while (SERCOM0_SYNCBUSY) {} }

static bl_status_t usart_init(const transport_cfg_t *cfg)
{
    /* Only SERCOM0 is wired in the flat header; instance index is ignored. */
    MCLK_APBCMASK |= MCLK_APBCMASK_SERCOM0;            /* APBC peripheral clock */
    gclk_saml11_enable_channel(GCLK_PCHID_SERCOM0_CORE);

    SERCOM0_CTRLA = SERCOM_USART_CTRLA_SWRST;
    usart_sync();

    uint32_t fref  = SAML11_CORE_HZ;
    uint32_t fbaud = cfg->bitrate ? cfg->bitrate : 115200u;
    uint64_t ratio = ((uint64_t)fbaud * 16u * 65536u) / fref;
    SERCOM0_BAUD = (uint16_t)(65536u - ratio);

    uint8_t rxpo = (uint8_t)(cfg->pin_rx_tx & 0x3u);
    uint8_t txpo = (uint8_t)((cfg->pin_rx_tx >> 4) & 0x3u);

    SERCOM0_CTRLA =
          SERCOM_USART_CTRLA_MODE_USART_INT_CLK
        | SERCOM_USART_CTRLA_DORD                       /* LSB first */
        | SERCOM_USART_CTRLA_RXPO(rxpo)
        | SERCOM_USART_CTRLA_TXPO(txpo);
    SERCOM0_CTRLB =
          SERCOM_USART_CTRLB_CHSIZE(0)                  /* 8-bit */
        | SERCOM_USART_CTRLB_RXEN
        | SERCOM_USART_CTRLB_TXEN;
    usart_sync();

    SERCOM0_CTRLA |= SERCOM_USART_CTRLA_ENABLE;
    usart_sync();
    return BL_OK;
}

static bool usart_data_ready(void) { return (SERCOM0_INTFLAG & SERCOM_USART_INTFLAG_RXC) != 0; }

static int usart_getc(void)
{
    if (!(SERCOM0_INTFLAG & SERCOM_USART_INTFLAG_RXC)) return -1;
    return (int)(SERCOM0_DATA & 0xFFu);
}

static bl_status_t usart_putc(uint8_t c)
{
    while (!(SERCOM0_INTFLAG & SERCOM_USART_INTFLAG_DRE)) {}
    SERCOM0_DATA = c;
    return BL_OK;
}

static void usart_flush(void) { while (!(SERCOM0_INTFLAG & SERCOM_USART_INTFLAG_TXC)) {} }

const transport_drv_t sercom_saml11_usart = {
    .name = "usart", .init = usart_init, .getc = usart_getc, .putc = usart_putc,
    .data_ready = usart_data_ready, .flush = usart_flush, .probe = 0,
};
