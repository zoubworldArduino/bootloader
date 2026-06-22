/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_port_saml11.h
 * \brief ATSAML11 PORT (GPIO) driver, FLAT register style.
 *
 * Driver layer (A): pin direction / level / pull / peripheral-mux. Used for the
 * status LED and SERCOM pin muxing. The PORT IP is the same family as SAMD20
 * (PORT U2210) but accessed flat from saml11_regs.h instead of the .reg/.bit
 * union, hence its own driver.
 */
#ifndef DRIVER_PORT_SAML11_H
#define DRIVER_PORT_SAML11_H

#include "bl_types.h"

/** Pack a (group,pin): group 0=PA,1=PB; pin 0..31. */
#define PORT_PIN(group, pin)   (uint16_t)(((group) << 5) | ((pin) & 0x1F))
#define PORT_GROUP(id)         ((id) >> 5)
#define PORT_NUM(id)           ((id) & 0x1F)

typedef enum { PORT_IN, PORT_IN_PULLUP, PORT_IN_PULLDOWN, PORT_OUT } port_dir_t;

void port_saml11_set_dir(uint16_t pin_id, port_dir_t dir);
void port_saml11_write(uint16_t pin_id, bool level);
bool port_saml11_read(uint16_t pin_id);
/** Route a pin to peripheral function (0=A,1=B,...) for SERCOM. */
void port_saml11_set_mux(uint16_t pin_id, uint8_t function);

#endif /* DRIVER_PORT_SAML11_H */
