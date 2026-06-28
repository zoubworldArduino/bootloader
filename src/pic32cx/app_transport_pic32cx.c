/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file app_transport_pic32cx.c
 * \brief PIC32CX-SG transport binding. Muxes the SERCOM0 USART pins and selects the
 *        flat SERCOM USART driver as the active transport. The PIC32CX port uses its
 *        own (flat) PORT/SERCOM drivers, so it cannot share the SAMD app_transport;
 *        this file is the PIC32CX equivalent of src/pic32cz/app_transport_pic32cz.c.
 */
#include "app_transport.h"
#include "transport.h"
#include "config.h"
#include "driver_sercom_pic32cx.h"
#include "driver_port_pic32cx.h"

void bl_setup_transport(void)
{
    /* USART (default and only transport on this part). */
    port_pic32cx_set_mux(PORT_PIN(0, BL_UART_TX_PIN), BL_UART_PINMUX);
    port_pic32cx_set_mux(PORT_PIN(0, BL_UART_RX_PIN), BL_UART_PINMUX);
    transport_cfg_t cfg = { 0 };
    cfg.instance  = BL_UART_SERCOM;
    cfg.bitrate   = BL_UART_BAUD;
    cfg.pin_rx_tx = (uint16_t)((BL_UART_RXPO & 0x3u) | ((BL_UART_TXPO & 0x1u) << 4));
    transport_select(&sercom_pic32cx_usart, &cfg);
}
