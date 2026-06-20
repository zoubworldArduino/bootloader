/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_port_U2210.c
 * \brief ATSAMD20 PORT (GPIO) elementary operations.
 */
#include "samd20j18.h"
#include "driver_port_U2210.h"

void port_u2210_set_dir(uint16_t pin_id, port_dir_t dir)
{
    uint8_t g = PORT_GROUP(pin_id), p = PORT_NUM(pin_id);
    uint32_t mask = (1u << p);

    if (dir == PORT_OUT) {
        PORT->Group[g].DIRSET.reg = mask;
        PORT->Group[g].PINCFG[p].reg = 0;            /* plain output */
    } else {
        PORT->Group[g].DIRCLR.reg = mask;
        PORT->Group[g].PINCFG[p].reg = PORT_PINCFG_INEN
            | ((dir == PORT_IN) ? 0 : PORT_PINCFG_PULLEN);
        if (dir == PORT_IN_PULLUP)        PORT->Group[g].OUTSET.reg = mask;
        else if (dir == PORT_IN_PULLDOWN) PORT->Group[g].OUTCLR.reg = mask;
    }
}

void port_u2210_write(uint16_t pin_id, bool level)
{
    uint8_t g = PORT_GROUP(pin_id), p = PORT_NUM(pin_id);
    if (level) PORT->Group[g].OUTSET.reg = (1u << p);
    else       PORT->Group[g].OUTCLR.reg = (1u << p);
}

bool port_u2210_read(uint16_t pin_id)
{
    uint8_t g = PORT_GROUP(pin_id), p = PORT_NUM(pin_id);
    return (PORT->Group[g].IN.reg >> p) & 1u;
}

void port_u2210_set_mux(uint16_t pin_id, uint8_t function)
{
    uint8_t g = PORT_GROUP(pin_id), p = PORT_NUM(pin_id);
    PORT->Group[g].PINCFG[p].reg |= PORT_PINCFG_PMUXEN;
    if (p & 1)
        PORT->Group[g].PMUX[p >> 1].bit.PMUXO = function;
    else
        PORT->Group[g].PMUX[p >> 1].bit.PMUXE = function;
}
