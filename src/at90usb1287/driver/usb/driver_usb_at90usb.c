/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usb_at90usb.c
 * \brief AT90USB1287 USB device-controller driver — implements the usbd.h contract
 *        for the Atmel/Microchip 8-bit AVR USB device IP (full-speed, polled).
 *
 *        This is the FIFO / UENUM-indexed AVR USB model (NOT a descriptor/BDT
 *        table like the SAM port): an endpoint is selected by writing its number
 *        to UENUM, then all of its config (UECONX/UECFG0X/UECFG1X/UESTA0X) and its
 *        data path (the 8-bit FIFO port UEDATX, byte count UEBCLX/UEBCHX, and the
 *        UEINTX handshake flags RXSTPI/RXOUTI/TXINI/FIFOCON) are reached through
 *        that one selected window. Reused unchanged on the AT90USB646/647/1286
 *        siblings (same USB IP); only the PLL prescaler differs per crystal.
 *
 *        Structurally complete and register-accurate against the AT90USB1287
 *        datasheet; on-bus enumeration is HARDWARE-VALIDATION TODO. The one
 *        board-dependent constant is the USB PLL prescaler (crystal frequency) —
 *        see USB_PLL_PSC below.
 */
#include "mcu.h"          /* <avr/io.h> */
#include "usbd.h"

/* EP0 (control) + a couple of bulk/interrupt endpoints. DFU uses only EP0. The
 * AVR allocates endpoint FIFO memory in ascending order, so keep this tight. */
#define NUM_EP   4u

/* --- USB PLL prescaler (48 MHz USB clock from the board crystal) --------------
 * HARDWARE-VALIDATION TODO: this assumes the crystal frequency equals F_CPU and
 * selects the AT90USB128x PLL prescaler that brings the PLL input to 8 MHz. The
 * values below match the AT90USB646/647/1286/1287 datasheet PLL prescaler table
 * (and LUFA) for the two crystals used on the common boards (AT90USBKEY = 8 MHz,
 * Teensy++ 2.0 = 16 MHz). If the board runs a different crystal, adjust here.  */
#if   (F_CPU == 16000000UL)
#  define USB_PLL_PSC   ((1 << PLLP2) | (1 << PLLP0))   /* 16 MHz → /2 → 8 MHz */
#elif (F_CPU == 8000000UL)
#  define USB_PLL_PSC   ((1 << PLLP1) | (1 << PLLP0))   /* 8 MHz  → /1 → 8 MHz */
#else
#  warning "AT90USB USB: unhandled F_CPU for PLL prescaler — HW-VALIDATION TODO"
#  define USB_PLL_PSC   ((1 << PLLP2) | (1 << PLLP0))
#endif

/* One IN transfer is "in flight" per endpoint once usbd_ep_write() has handed a
 * bank to the SIE (cleared TXINI). When the host has consumed it, TXINI is
 * re-asserted; poll() then reports exactly one USBD_EV_IN_DONE and clears the
 * pending bit — so a bank that is merely idle (never written) never reports one. */
static uint8_t s_in_pending;

/* Encode a max-packet size into the EPSIZE field: 0=8,1=16,2=32,3=64 (bytes). */
static uint8_t ep_size_code(uint16_t mtu)
{
    return (mtu >= 64) ? 3u : (mtu >= 32) ? 2u : (mtu >= 16) ? 1u : 0u;
}

/* Configure the currently selected endpoint (UENUM already set). */
static void ep_configure(uint8_t n, usbd_ep_type_t type, bool dir_in, uint16_t mtu)
{
    UECONX = (1 << EPEN);                              /* enable the endpoint    */
    /* UECFG0X: EPTYPE1:0 (control/iso/bulk/int) in bits 7:6, EPDIR in bit 0.
     * usbd_ep_type_t already matches the EPTYPE encoding (0/1/2/3).            */
    UECFG0X = (uint8_t)(((uint8_t)type << EPTYPE0) | (dir_in ? (1 << EPDIR) : 0));
    /* UECFG1X: EPSIZE2:0 | one bank (EPBK=0) | ALLOC to commit the FIFO memory. */
    UECFG1X = (uint8_t)((ep_size_code(mtu) << EPSIZE0) | (1 << ALLOC));
    (void)(UESTA0X & (1 << CFGOK));   /* CFGOK reads 1 when the size/bank fit    */
    UEINTX = 0;                       /* clear any stale handshake flags         */
    if (n < 8u) s_in_pending &= (uint8_t)~(1u << n);
}

void usbd_init(void)
{
    /* Power up the USB pad regulator and force device mode (OTG part). */
#ifdef UHWCON
    UHWCON = (uint8_t)((1 << UIMOD) | (1 << UVREGE));
#endif
    /* Enable the USB controller with the clock frozen while the PLL locks. */
    USBCON = (uint8_t)((1 << USBE) | (1 << FRZCLK));

    /* Bring up the 48 MHz USB PLL from the board crystal, wait for lock. */
    PLLCSR = (uint8_t)(USB_PLL_PSC | (1 << PLLE));
    while (!(PLLCSR & (1 << PLOCK))) { }

    /* Unfreeze the USB clock and enable the VBUS/OTG pad. */
    USBCON = (uint8_t)((1 << USBE) | (1 << OTGPADE));

    UDCON &= (uint8_t)~(1 << LSM);       /* full-speed (not low-speed)          */
    UDCON |= (uint8_t)(1 << DETACH);     /* stay disconnected until usbd_connect */
    UDINT  = 0;
    s_in_pending = 0;
}

void usbd_connect(bool on)
{
    if (on) UDCON &= (uint8_t)~(1 << DETACH);   /* attach: drive the D+ pull-up */
    else    UDCON |=  (uint8_t)(1 << DETACH);   /* detach                        */
}

void usbd_ep_open(uint8_t ep, usbd_ep_type_t type, uint16_t mtu)
{
    uint8_t n = ep & 0x0Fu;
    if (n >= NUM_EP) return;
    UENUM = n;
    /* Reset the endpoint FIFO before (re)allocating it. */
    UERST = (uint8_t)(1u << n);
    UERST = 0;
    ep_configure(n, type, (ep & USBD_EP_DIR_IN) != 0, mtu);
}

void usbd_set_address(uint8_t addr)
{
    /* Called after the status stage of SET_ADDRESS (deferred by the stack), so it
     * is safe to load and enable the address in one go. */
    UDADDR = (uint8_t)(addr & 0x7Fu);
    UDADDR |= (uint8_t)(1 << ADDEN);
}

uint16_t usbd_ep_write(uint8_t ep, const uint8_t *data, uint16_t len)
{
    uint8_t  n = ep & 0x0Fu;
    uint16_t i;
    if (n >= NUM_EP) return 0;
    UENUM = n;
    /* Wait for the IN bank to be free (TXINI). On EP0 this is set right after the
     * SETUP is acked; on a data endpoint it clears while the SIE owns the bank. */
    while (!(UEINTX & (1 << TXINI))) { }
    if (len > USBD_EP0_MTU) len = USBD_EP0_MTU;   /* one packet per call         */

    if (n == 0u) {
        /* Control IN: fill the FIFO then clear TXINI to hand the bank to the SIE. */
        for (i = 0; i < len; i++) UEDATX = data[i];
        UEINTX &= (uint8_t)~(1 << TXINI);
    } else {
        /* Data IN: ack TXINI, fill while RWAL allows, then clear FIFOCON to send. */
        UEINTX &= (uint8_t)~(1 << TXINI);
        for (i = 0; i < len && (UEINTX & (1 << RWAL)); i++) UEDATX = data[i];
        UEINTX &= (uint8_t)~(1 << FIFOCON);
    }
    if (n < 8u) s_in_pending |= (uint8_t)(1u << n);
    return len;
}

uint16_t usbd_ep_read(uint8_t ep, uint8_t *data, uint16_t max)
{
    uint8_t  n = ep & 0x0Fu;
    uint16_t cnt, i;
    if (n >= NUM_EP) return 0;
    UENUM = n;
    if (!(UEINTX & (1 << RXOUTI))) return 0;       /* no OUT data pending         */

    cnt = (uint16_t)UEBCLX | ((uint16_t)UEBCHX << 8);
    if (cnt > max) cnt = max;
    for (i = 0; i < cnt; i++) data[i] = UEDATX;

    /* Free the bank: clear RXOUTI (and FIFOCON on data endpoints). */
    UEINTX &= (uint8_t)~(1 << RXOUTI);
    if (n != 0u) UEINTX &= (uint8_t)~(1 << FIFOCON);
    return cnt;
}

void usbd_ep_read_setup(uint8_t *setup8)
{
    uint8_t i;
    UENUM = 0;
    for (i = 0; i < 8u; i++) setup8[i] = UEDATX;
    /* Clearing RXSTPI acknowledges the SETUP and arms the data/status stage. A new
     * control transfer starts here, so drop any stale EP0 IN-pending marker. */
    UEINTX &= (uint8_t)~((1 << RXSTPI) | (1 << RXOUTI) | (1 << TXINI));
    s_in_pending &= (uint8_t)~1u;
}

void usbd_ep_stall(uint8_t ep, bool stall)
{
    uint8_t n = ep & 0x0Fu;
    if (n >= NUM_EP) return;
    UENUM = n;
    if (stall) UECONX |= (uint8_t)(1 << STALLRQ);
    else       UECONX |= (uint8_t)(1 << STALLRQC);   /* clear the stall request  */
}

usbd_event_t usbd_poll(void)
{
    usbd_event_t e = { USBD_EV_NONE, 0 };
    uint8_t n, f;

    /* Bus reset: clear it and let the stack re-open EP0. */
    if (UDINT & (1 << EORSTI)) {
        UDINT &= (uint8_t)~(1 << EORSTI);
        s_in_pending = 0;
        e.kind = USBD_EV_RESET;
        return e;
    }

    for (n = 0; n < NUM_EP; n++) {
        UENUM = n;
        f = UEINTX;

        if (n == 0u && (f & (1 << RXSTPI))) {
            e.kind = USBD_EV_SETUP; e.ep = 0;
            return e;
        }
        /* An IN we handed off has been consumed once TXINI is high again. */
        if ((s_in_pending & (uint8_t)(1u << n)) && (f & (1 << TXINI))) {
            s_in_pending &= (uint8_t)~(1u << n);
            e.kind = USBD_EV_IN_DONE; e.ep = (uint8_t)(USBD_EP_DIR_IN | n);
            return e;
        }
        if (f & (1 << RXOUTI)) {
            if (n == 0u && ((uint16_t)UEBCLX | ((uint16_t)UEBCHX << 8)) == 0u) {
                /* Zero-length OUT on EP0 = control status stage: ack silently so
                 * the event loop is not livelocked by an unread status ZLP. */
                UEINTX &= (uint8_t)~(1 << RXOUTI);
                continue;
            }
            e.kind = USBD_EV_OUT; e.ep = n;
            return e;
        }
    }
    return e;
}
