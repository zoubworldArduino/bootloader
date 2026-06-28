/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_port_pic32cx.h
 * \brief PIC32CX-SG PORT (GPIO, U2210) driver, FLAT register style.
 *
 * Driver layer (A): pin direction / level / pull / peripheral-mux. Used for the
 * status LED and SERCOM pin muxing. Same PORT IP family as the Atmel SAM parts but
 * accessed flat from pic32cx_sg_regs.h instead of the .reg/.bit union.
 */
#ifndef DRIVER_PORT_PIC32CX_H
#define DRIVER_PORT_PIC32CX_H

#include "bl_types.h"

/* Pack a (group,pin): group 0=PA,1=PB,2=PC,3=PD; pin 0..31. */
#define PORT_PIN(group, pin)   (uint16_t)(((group) << 5) | ((pin) & 0x1F))
#define PORT_GROUP(id)         ((id) >> 5)
#define PORT_NUM(id)           ((id) & 0x1F)

typedef enum { PORT_IN, PORT_IN_PULLUP, PORT_IN_PULLDOWN, PORT_OUT } port_dir_t;

void port_pic32cx_set_dir(uint16_t pin_id, port_dir_t dir);
void port_pic32cx_write(uint16_t pin_id, bool level);
bool port_pic32cx_read(uint16_t pin_id);
/** Route a pin to peripheral function (0=A,1=B,...) for SERCOM. */
void port_pic32cx_set_mux(uint16_t pin_id, uint8_t function);

#endif /* DRIVER_PORT_PIC32CX_H */
