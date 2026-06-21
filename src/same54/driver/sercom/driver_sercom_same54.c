/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_same54.c
 * \brief SAME54 SERCOM USART transport. Identical SERCOM register revision and GCLK
 *        PCHCTRL clocking as the SAME51 (same SYNCBUSY, 2-bit TXPO, SAMPR), but the
 *        SAME54 has EIGHT SERCOM instances (vs six on the SAME51 J-package). The APB
 *        peripheral clocks are split across the same THREE bridges plus the two extra
 *        instances on APBD: SERCOM0/1 on APBA, SERCOM2/3 on APBB, SERCOM4/5/6/7 on
 *        APBD. Exports the standard `sercom_u2201_usart` so the shared SAMD
 *        app_transport binds it unchanged. Reference clock is the 48 MHz DFLL reset
 *        clock (SAME51_CORE_HZ).
 */
#include "mcu.h"
#include "driver_sercom_U2201.h"          /* declares sercom_u2201_usart */
#include "driver_clock_same51.h"

static Sercom *const k_sercom[8] = {
    SERCOM0, SERCOM1, SERCOM2, SERCOM3, SERCOM4, SERCOM5, SERCOM6, SERCOM7
};
static const uint8_t k_gclk_core[8] = {
    SERCOM0_GCLK_ID_CORE, SERCOM1_GCLK_ID_CORE, SERCOM2_GCLK_ID_CORE,
    SERCOM3_GCLK_ID_CORE, SERCOM4_GCLK_ID_CORE, SERCOM5_GCLK_ID_CORE,
    SERCOM6_GCLK_ID_CORE, SERCOM7_GCLK_ID_CORE
};

/* SAME54 spreads the SERCOM peripheral clocks over three APB bridges. */
static void sercom_apb_enable(uint8_t n)
{
    switch (n) {
    case 0: MCLK->APBAMASK.reg |= MCLK_APBAMASK_SERCOM0; break;
    case 1: MCLK->APBAMASK.reg |= MCLK_APBAMASK_SERCOM1; break;
    case 2: MCLK->APBBMASK.reg |= MCLK_APBBMASK_SERCOM2; break;
    case 3: MCLK->APBBMASK.reg |= MCLK_APBBMASK_SERCOM3; break;
    case 4: MCLK->APBDMASK.reg |= MCLK_APBDMASK_SERCOM4; break;
    case 5: MCLK->APBDMASK.reg |= MCLK_APBDMASK_SERCOM5; break;
    case 6: MCLK->APBDMASK.reg |= MCLK_APBDMASK_SERCOM6; break;
    case 7: MCLK->APBDMASK.reg |= MCLK_APBDMASK_SERCOM7; break;
    default: break;
    }
}

static Sercom *s_dev;
static void usart_sync(Sercom *s) { while (s->USART.SYNCBUSY.reg) {} }

static bl_status_t usart_init(const transport_cfg_t *cfg)
{
    uint8_t n = (cfg->instance < 8) ? cfg->instance : 3;
    Sercom *s = k_sercom[n];
    s_dev = s;

    sercom_apb_enable(n);                             /* APB peripheral clock */
    gclk_same51_enable_channel(k_gclk_core[n]);       /* core clock from GCLK0 */

    s->USART.CTRLA.reg = SERCOM_USART_CTRLA_SWRST;
    usart_sync(s);

    uint32_t fref = SAME51_CORE_HZ;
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
