/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_spi_U2201.c
 * \brief ATSAMD20 SERCOM as SPI **target** (slave) — a third transport behind the
 *        same transport_drv_t contract (USART/I2C/SPI all from one IP). Polled.
 *        Byte-stream view: getc() = bytes shifted in; putc() = byte to shift out.
 *        Needs on-target validation.
 */
#include "mcu.h"
#include "driver_sercom_U2201.h"
#include "driver_gclk_U2102.h"

static Sercom *const k_sercom[6] = { SERCOM0, SERCOM1, SERCOM2, SERCOM3, SERCOM4, SERCOM5 };
static const uint32_t k_apbc[6] = {
    PM_APBCMASK_SERCOM0, PM_APBCMASK_SERCOM1, PM_APBCMASK_SERCOM2,
    PM_APBCMASK_SERCOM3, PM_APBCMASK_SERCOM4, PM_APBCMASK_SERCOM5
};
static const uint8_t k_gclk_core[6] = {
    GCLK_CLKCTRL_ID_SERCOM0_CORE_Val, GCLK_CLKCTRL_ID_SERCOM1_CORE_Val,
    GCLK_CLKCTRL_ID_SERCOM2_CORE_Val, GCLK_CLKCTRL_ID_SERCOM3_CORE_Val,
    GCLK_CLKCTRL_ID_SERCOM4_CORE_Val, GCLK_CLKCTRL_ID_SERCOM5_CORE_Val
};

static Sercom *s_dev;

static void spi_sync(Sercom *s) { while (s->SPI.STATUS.bit.SYNCBUSY) {} }

static bl_status_t spi_init(const transport_cfg_t *cfg)
{
    uint8_t n = (cfg->instance < 6) ? cfg->instance : 1;
    Sercom *s = k_sercom[n];
    s_dev = s;

    PM->APBCMASK.reg |= k_apbc[n];
    gclk_u2102_enable_channel(k_gclk_core[n]);

    s->SPI.CTRLA.reg = SERCOM_SPI_CTRLA_SWRST;
    spi_sync(s);

    /* SPI slave, MISO on PAD2 (DOPO=0), MOSI on PAD0 (DIPO=0), MSB first. */
    s->SPI.CTRLA.reg = SERCOM_SPI_CTRLA_MODE_SPI_SLAVE
                     | SERCOM_SPI_CTRLA_DIPO(0)
                     | SERCOM_SPI_CTRLA_DOPO(0);
    s->SPI.CTRLB.reg = SERCOM_SPI_CTRLB_RXEN;
    spi_sync(s);

    s->SPI.CTRLA.reg |= SERCOM_SPI_CTRLA_ENABLE;
    spi_sync(s);
    return BL_OK;
}

static bool spi_data_ready(void) { return s_dev && s_dev->SPI.INTFLAG.bit.RXC; }

static int spi_getc(void)
{
    if (!s_dev || !s_dev->SPI.INTFLAG.bit.RXC) return -1;
    return (int)(s_dev->SPI.DATA.reg & 0xFF);
}

static bl_status_t spi_putc(uint8_t c)
{
    if (!s_dev) return BL_ERR;
    while (!s_dev->SPI.INTFLAG.bit.DRE) {}
    s_dev->SPI.DATA.reg = c;
    return BL_OK;
}

static void spi_flush(void) { if (s_dev) while (!s_dev->SPI.INTFLAG.bit.TXC) {} }

const transport_drv_t sercom_u2201_spi = {
    .name = "spi", .init = spi_init, .getc = spi_getc, .putc = spi_putc,
    .data_ready = spi_data_ready, .flush = spi_flush, .probe = 0,
};
