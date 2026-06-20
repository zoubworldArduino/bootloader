/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_port_U2210.h
 * \brief SAMD21 PORT (GPIO) driver (IP PORT, Microchip module U2210).
 *
 * Driver layer (A): elementary pin direction / level / pull / peripheral-mux
 * control. Used for the status LED (hal_led), the entry-trigger button
 * (hal_entry_trigger), and by SERCOM pin-mux setup. Shared by any CPU carrying
 * PORT U2210.
 */
#ifndef DRIVER_PORT_U2210_H
#define DRIVER_PORT_U2210_H

#include "bl_types.h"

/** Pack a (group,pin) into a single id: group 0=PA,1=PB; pin 0..31. */
#define PORT_PIN(group, pin)   (((group) << 5) | ((pin) & 0x1F))
#define PORT_GROUP(id)         ((id) >> 5)
#define PORT_NUM(id)           ((id) & 0x1F)

typedef enum { PORT_IN, PORT_IN_PULLUP, PORT_IN_PULLDOWN, PORT_OUT } port_dir_t;

void  port_u2210_set_dir(uint16_t pin_id, port_dir_t dir);
void  port_u2210_write(uint16_t pin_id, bool level);
bool  port_u2210_read(uint16_t pin_id);
/** Route a pin to a peripheral function (A..H) for SERCOM/USB mux. */
void  port_u2210_set_mux(uint16_t pin_id, uint8_t function);

#endif /* DRIVER_PORT_U2210_H */
