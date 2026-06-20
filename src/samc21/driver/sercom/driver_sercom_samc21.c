/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_samc21.c
 * \brief SAMC21 SERCOM USART transport. Same register revision as SAMD21 (SYNCBUSY
 *        register, 2-bit TXPO, SAMPR) but newer clock plumbing: peripheral clock via
 *        MCLK->APBCMASK and the core clock via GCLK PCHCTRL. Exports the standard
 *        `sercom_u2201_usart` so the shared app_transport binds it unchanged.
 */
#include "mcu.h"
#include "driver_sercom_U2201.h"          /* declares sercom_u2201_usart */
#include "driver_clock_samc21.h"

static Sercom *const k_sercom[6] = { SERCOM0, SERCOM1, SERCOM2, SERCOM3, SERCOM4, SERCOM5 };
static const uint32_t k_mclk[6] = {
    MCLK_APBCMASK_SERCOM0, MCLK_APBCMASK_SERCOM1, MCLK_APBCMASK_SERCOM2,
    MCLK_APBCMASK_SERCOM3, MCLK_APBCMASK_SERCOM4, MCLK_APBCMASK_SERCOM5
};
static const uint8_t k_gclk_core[6] = {
    SERCOM0_GCLK_ID_CORE, SERCOM1_GCLK_ID_CORE, SERCOM2_GCLK_ID_CORE,
    SERCOM3_GCLK_ID_CORE, SERCOM4_GCLK_ID_CORE, SERCOM5_GCLK_ID_CORE
};

static Sercom *s_dev;
static void usart_sync(Sercom *s) { while (s->USART.SYNCBUSY.reg) {} }

static bl_status_t usart_init(const transport_cfg_t *cfg)
{
    uint8_t n = (cfg->instance < 6) ? cfg->instance : 3;
    Sercom *s = k_sercom[n];
    s_dev = s;

    MCLK->APBCMASK.reg |= k_mclk[n];                  /* APBC peripheral clock */
    gclk_samc21_enable_channel(k_gclk_core[n]);       /* core clock from GCLK0 */

    s->USART.CTRLA.reg = SERCOM_USART_CTRLA_SWRST;
    usart_sync(s);

    uint32_t fref = SAMC21_CORE_HZ;
    uint32_t fbaud = cfg->bitrate ? cfg->bitrate : 115200u;
    uint64_t ratio = ((uint64_t)fbaud * 16u * 65536u) / fref;
    s->USART.BAUD.reg = (uint16_t)(65536u - ratio);

    uint8_t rxpo = (uint8_t)(cfg->pin_rx_tx & 0x3);
    uint8_t txpo = (uint8_t)((cfg->pin_rx_tx >> 4) & 0x3);

    s->USART.CTRLA.reg =
          SERCOM_USART_CTRLA_MODE(1)
        | SERCOM_USART_CTRLA_DORD
        | SERCOM_USART_CTRLA_SAMPR(0)
        | SERCOM_USART_CTRLA_RXPO(rxpo)
        | SERCOM_USART_CTRLA_TXPO(txpo);
    s->USART.CTRLB.reg =
          SERCOM_USART_CTRLB_CHSIZE(0)
        | SERCOM_USART_CTRLB_RXEN
        | SERCOM_USART_CTRLB_TXEN;
    usart_sync(s);

    s->USART.CTRLA.reg |= SERCOM_USART_CTRLA_ENABLE;
    usart_sync(s);
    return BL_OK;
}

static bool usart_data_ready(void) { return s_dev && s_dev->USART.INTFLAG.bit.RXC; }
static int  usart_getc(void)
{
    if (!s_dev || !s_dev->USART.INTFLAG.bit.RXC) return -1;
    return (int)(s_dev->USART.DATA.reg & 0xFF);
}
static bl_status_t usart_putc(uint8_t c)
{
    if (!s_dev) return BL_ERR;
    while (!s_dev->USART.INTFLAG.bit.DRE) {}
    s_dev->USART.DATA.reg = c;
    return BL_OK;
}
static void usart_flush(void) { if (s_dev) while (!s_dev->USART.INTFLAG.bit.TXC) {} }

const transport_drv_t sercom_u2201_usart = {
    .name = "usart", .init = usart_init, .getc = usart_getc, .putc = usart_putc,
    .data_ready = usart_data_ready, .flush = usart_flush, .probe = 0,
};
