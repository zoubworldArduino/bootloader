/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_port_pic32cx.c
 * \brief PIC32CX-SG PORT (GPIO) elementary operations, FLAT register style.
 */
#include "mcu.h"
#include "driver_port_pic32cx.h"

void port_pic32cx_set_dir(uint16_t pin_id, port_dir_t dir)
{
    uint8_t g = PORT_GROUP(pin_id), p = PORT_NUM(pin_id);
    uint32_t mask = (1u << p);

    if (dir == PORT_OUT) {
        PORT_DIRSET(g) = mask;
        PORT_PINCFG(g, p) = 0;                       /* plain output */
    } else {
        PORT_DIRCLR(g) = mask;
        PORT_PINCFG(g, p) = (uint8_t)(PORT_PINCFG_INEN
            | ((dir == PORT_IN) ? 0u : PORT_PINCFG_PULLEN));
        if (dir == PORT_IN_PULLUP)        PORT_OUTSET(g) = mask;
        else if (dir == PORT_IN_PULLDOWN) PORT_OUTCLR(g) = mask;
    }
}

void port_pic32cx_write(uint16_t pin_id, bool level)
{
    uint8_t g = PORT_GROUP(pin_id), p = PORT_NUM(pin_id);
    if (level) PORT_OUTSET(g) = (1u << p);
    else       PORT_OUTCLR(g) = (1u << p);
}

bool port_pic32cx_read(uint16_t pin_id)
{
    uint8_t g = PORT_GROUP(pin_id), p = PORT_NUM(pin_id);
    return (PORT_IN(g) >> p) & 1u;
}

void port_pic32cx_set_mux(uint16_t pin_id, uint8_t function)
{
    uint8_t g = PORT_GROUP(pin_id), p = PORT_NUM(pin_id);
    PORT_PINCFG(g, p) |= PORT_PINCFG_PMUXEN;
    uint8_t pmux = PORT_PMUX(g, p >> 1);
    if (p & 1) pmux = (uint8_t)((pmux & 0x0Fu) | (uint8_t)(function << 4));
    else       pmux = (uint8_t)((pmux & 0xF0u) | (function & 0x0Fu));
    PORT_PMUX(g, p >> 1) = pmux;
}
