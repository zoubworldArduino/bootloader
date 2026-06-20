/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_U2201.c
 * \brief ATSAMD20 SERCOM USART (internal clock, async) transport.
 *
 * Polled, no interrupts. The caller muxes the physical pins; this driver enables
 * the APBC + GCLK clocks, configures CTRLA/CTRLB/BAUD and runs at 16x oversampling.
 */
#include "samd20j18.h"
#include "driver_sercom_U2201.h"
#include "driver_gclk_U2102.h"

/* Per-instance hardware references. */
static Sercom *const k_sercom[6] = {
    SERCOM0, SERCOM1, SERCOM2, SERCOM3, SERCOM4, SERCOM5
};
static const uint32_t k_apbc[6] = {
    PM_APBCMASK_SERCOM0, PM_APBCMASK_SERCOM1, PM_APBCMASK_SERCOM2,
    PM_APBCMASK_SERCOM3, PM_APBCMASK_SERCOM4, PM_APBCMASK_SERCOM5
};
static const uint8_t k_gclk_core[6] = {
    GCLK_CLKCTRL_ID_SERCOM0_CORE_Val, GCLK_CLKCTRL_ID_SERCOM1_CORE_Val,
    GCLK_CLKCTRL_ID_SERCOM2_CORE_Val, GCLK_CLKCTRL_ID_SERCOM3_CORE_Val,
    GCLK_CLKCTRL_ID_SERCOM4_CORE_Val, GCLK_CLKCTRL_ID_SERCOM5_CORE_Val
};

static Sercom *s_dev;   /* active instance */

static void usart_sync(Sercom *s) { while (s->USART.STATUS.bit.SYNCBUSY) {} }

static bl_status_t usart_init(const transport_cfg_t *cfg)
{
    uint8_t n = (cfg->instance < 6) ? cfg->instance : 3;
    Sercom *s = k_sercom[n];
    s_dev = s;

    PM->APBCMASK.reg |= k_apbc[n];            /* APBC bus clock */
    gclk_u2102_enable_channel(k_gclk_core[n]);/* core clock from GCLK0 (8 MHz) */

    s->USART.CTRLA.reg = SERCOM_USART_CTRLA_SWRST;
    usart_sync(s);

    /* 16x oversampling async baud: BAUD = 65536 * (1 - 16*fbaud/fref). */
    uint32_t fref = GCLK_U2102_CORE_HZ;
    uint32_t fbaud = cfg->bitrate ? cfg->bitrate : 115200u;
    uint64_t ratio = ((uint64_t)fbaud * 16u * 65536u) / fref;
    s->USART.BAUD.reg = (uint16_t)(65536u - ratio);

    /* RXPO/TXPO carried in cfg->pin_rx_tx: low nibble=RXPO pad, next nibble=TXPO. */
    uint8_t rxpo = (uint8_t)(cfg->pin_rx_tx & 0x3);
    uint8_t txpo = (uint8_t)((cfg->pin_rx_tx >> 4) & 0x1);

    s->USART.CTRLA.reg =
          SERCOM_USART_CTRLA_MODE_USART_INT_CLK
        | SERCOM_USART_CTRLA_DORD                 /* LSB first */
        | SERCOM_USART_CTRLA_RXPO(rxpo)
        | (txpo ? SERCOM_USART_CTRLA_TXPO : 0u);
    s->USART.CTRLB.reg =
          SERCOM_USART_CTRLB_CHSIZE(0)            /* 8-bit */
        | SERCOM_USART_CTRLB_RXEN
        | SERCOM_USART_CTRLB_TXEN;
    usart_sync(s);

    s->USART.CTRLA.reg |= SERCOM_USART_CTRLA_ENABLE;
    usart_sync(s);
    return BL_OK;
}

static bool usart_data_ready(void)
{
    return s_dev && s_dev->USART.INTFLAG.bit.RXC;
}

static int usart_getc(void)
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

static void usart_flush(void)
{
    if (s_dev) while (!s_dev->USART.INTFLAG.bit.TXC) {}
}

const transport_drv_t sercom_u2201_usart = {
    .name = "usart",
    .init = usart_init,
    .getc = usart_getc,
    .putc = usart_putc,
    .data_ready = usart_data_ready,
    .flush = usart_flush,
    .probe = 0,
};
