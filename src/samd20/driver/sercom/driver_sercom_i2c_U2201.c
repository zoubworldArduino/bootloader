/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_sercom_i2c_U2201.c
 * \brief ATSAMD20 SERCOM as I2C **target** (slave) — a second transport behind the
 *        same transport_drv_t contract, to validate the TAL abstraction (the same
 *        SAM-BA / blhex personality runs over USART or I2C unchanged).
 *
 * Polled, no interrupts. Byte-stream view: getc() returns bytes the master writes
 * to us; putc() supplies bytes when the master reads. Needs on-target validation.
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

static bl_status_t i2c_init(const transport_cfg_t *cfg)
{
    uint8_t n = (cfg->instance < 6) ? cfg->instance : 3;
    Sercom *s = k_sercom[n];
    s_dev = s;

    PM->APBCMASK.reg |= k_apbc[n];
    gclk_u2102_enable_channel(k_gclk_core[n]);

    s->I2CS.CTRLA.reg = SERCOM_I2CS_CTRLA_SWRST;
    while (s->I2CS.CTRLA.bit.SWRST) {}

    s->I2CS.CTRLA.reg = SERCOM_I2CS_CTRLA_MODE_I2C_SLAVE;
    s->I2CS.ADDR.reg  = SERCOM_I2CS_ADDR_ADDR(cfg->address);   /* 7-bit target addr */
    s->I2CS.CTRLA.reg |= SERCOM_I2CS_CTRLA_ENABLE;
    return BL_OK;
}

/* Acknowledge an address match so the transaction proceeds. */
static void ack_match(Sercom *s)
{
    if (s->I2CS.INTFLAG.bit.AMATCH) {
        s->I2CS.CTRLB.reg = SERCOM_I2CS_CTRLB_CMD(0x3);       /* ACK + wait next */
        s->I2CS.INTFLAG.reg = SERCOM_I2CS_INTFLAG_AMATCH;
    }
    if (s->I2CS.INTFLAG.bit.PREC)                             /* stop seen */
        s->I2CS.INTFLAG.reg = SERCOM_I2CS_INTFLAG_PREC;
}

static bool i2c_data_ready(void)
{
    if (!s_dev) return false;
    ack_match(s_dev);
    return s_dev->I2CS.INTFLAG.bit.DRDY && !s_dev->I2CS.STATUS.bit.DIR;  /* master write */
}

static int i2c_getc(void)
{
    if (!i2c_data_ready()) return -1;
    return (int)(s_dev->I2CS.DATA.reg & 0xFF);
}

static bl_status_t i2c_putc(uint8_t c)
{
    if (!s_dev) return BL_ERR;
    /* master must be reading (DIR=1) and a byte slot ready. */
    while (!(s_dev->I2CS.INTFLAG.bit.DRDY && s_dev->I2CS.STATUS.bit.DIR)) {
        ack_match(s_dev);
    }
    s_dev->I2CS.DATA.reg = c;
    return BL_OK;
}

static void i2c_flush(void) { }

const transport_drv_t sercom_u2201_i2c = {
    .name = "i2c", .init = i2c_init, .getc = i2c_getc, .putc = i2c_putc,
    .data_ready = i2c_data_ready, .flush = i2c_flush, .probe = 0,
};
