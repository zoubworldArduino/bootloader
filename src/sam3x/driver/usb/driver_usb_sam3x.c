/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usb_sam3x.c
 * \brief SAM3X8E UOTGHS device-controller driver — implements the usbd.h contract
 *        for the Atmel USB On-The-Go High-Speed peripheral, run as a FULL-SPEED
 *        device (polled, no IRQs). This is a completely different register block
 *        from the shared SAM (SAMD21/SAME5x) driver: instead of an SRAM descriptor
 *        table it uses the internal DPRAM FIFO window (UOTGHS_RAM_ADDR + n*0x8000)
 *        and per-endpoint status/clear/enable/disable register banks.
 *
 *        Clock: the UTMI PLL (UPLL, 480 MHz) is brought up via PMC and divided to
 *        the mandatory 48 MHz USB clock; the OTG pad is forced to device mode and
 *        the link locked to full speed.
 *
 *        IN completion is gated on the TXINE mask (armed by usbd_ep_write, cleared
 *        by usbd_poll) so a permanently-free bank does not surface spurious events.
 *
 *        Structurally complete and register-accurate against CMSIS; the on-bus
 *        enumeration is HARDWARE-VALIDATION TODO.
 */
#include "mcu.h"
#include "usbd.h"

#define NUM_EP   5u    /* EP0 (ctrl) + EP1..4 (bulk IN/OUT, interrupt notify)      */

/* DPRAM FIFO data window: endpoint n is a byte array at RAM base + n*0x8000. */
#define EP_FIFO(n)  (((volatile uint8_t *)UOTGHS_RAM_ADDR) + (uint32_t)(n) * 0x8000u)


/* --- 48 MHz USB clock (UPLL/UTMI) + peripheral clock ---------------------- */
static void usb_clock_init(void)
{
    /* Enable the UTMI PLL (480 MHz) and wait for lock. */
    PMC->CKGR_UCKR |= CKGR_UCKR_UPLLEN | CKGR_UCKR_UPLLCOUNT(0xFu);
    while (!(PMC->PMC_SR & PMC_SR_LOCKU)) { }

    /* USB clock = UPLL / 10 = 48 MHz (USBS = UPLL source, USBDIV = divider-1). */
    PMC->PMC_USB = PMC_USB_USBS | PMC_USB_USBDIV(9u);

    /* Ungate the UOTGHS peripheral clock (peripheral ID 40 lives in PCER1). */
    PMC->PMC_PCER1 = PMC_PCER1_PID40;
}

void usbd_init(void)
{
    usb_clock_init();

    /* Device mode from UIMOD, enable the OTG pad, VBus polarity off (VBus seen
     * as present without an external comparator). UIDE stays 0 → mode from UIMOD. */
    UOTGHS->UOTGHS_CTRL = UOTGHS_CTRL_UIMOD | UOTGHS_CTRL_OTGPADE | UOTGHS_CTRL_VBUSPO;
    UOTGHS->UOTGHS_CTRL |= UOTGHS_CTRL_USBE;          /* enable the controller     */
    UOTGHS->UOTGHS_CTRL &= ~UOTGHS_CTRL_FRZCLK;       /* unfreeze the USB clock    */
    while (!(UOTGHS->UOTGHS_SR & UOTGHS_SR_CLKUSABLE)) { }

    /* Lock the link to full speed whatever the host capability. */
    UOTGHS->UOTGHS_DEVCTRL = (UOTGHS->UOTGHS_DEVCTRL & ~UOTGHS_DEVCTRL_SPDCONF_Msk) |
                             UOTGHS_DEVCTRL_SPDCONF_FORCED_FS;

    UOTGHS->UOTGHS_DEVCTRL |= UOTGHS_DEVCTRL_DETACH;  /* stay disconnected for now */
}

void usbd_connect(bool on)
{
    if (on) UOTGHS->UOTGHS_DEVCTRL &= ~UOTGHS_DEVCTRL_DETACH;   /* pull-up on  */
    else    UOTGHS->UOTGHS_DEVCTRL |=  UOTGHS_DEVCTRL_DETACH;   /* pull-up off */
}

void usbd_set_address(uint8_t addr)
{
    /* Deferred: load UADD first, then set ADDEN in a separate write (datasheet). */
    UOTGHS->UOTGHS_DEVCTRL = (UOTGHS->UOTGHS_DEVCTRL & ~UOTGHS_DEVCTRL_UADD_Msk) |
                             UOTGHS_DEVCTRL_UADD(addr);
    UOTGHS->UOTGHS_DEVCTRL |= UOTGHS_DEVCTRL_ADDEN;
}

void usbd_ep_open(uint8_t ep, usbd_ep_type_t type, uint16_t mtu)
{
    uint8_t n = ep & 0x0F;
    if (n >= NUM_EP) return;
    /* EPSIZE: 0=8,1=16,2=32,3=64 (FS bootloader uses 64). */
    uint32_t szcode = (mtu >= 64) ? UOTGHS_DEVEPTCFG_EPSIZE_64_BYTE :
                      (mtu >= 32) ? UOTGHS_DEVEPTCFG_EPSIZE_32_BYTE :
                      (mtu >= 16) ? UOTGHS_DEVEPTCFG_EPSIZE_16_BYTE :
                                    UOTGHS_DEVEPTCFG_EPSIZE_8_BYTE;
    /* usbd_ep_type_t already matches the EPTYPE encoding (ctrl/iso/bulk/int). */
    uint32_t cfg = UOTGHS_DEVEPTCFG_ALLOC | UOTGHS_DEVEPTCFG_EPBK_1_BANK | szcode |
                   ((uint32_t)type << UOTGHS_DEVEPTCFG_EPTYPE_Pos);
    if (ep & USBD_EP_DIR_IN) cfg |= UOTGHS_DEVEPTCFG_EPDIR_IN;

    UOTGHS->UOTGHS_DEVEPT   |= (UOTGHS_DEVEPT_EPEN0 << n);   /* enable endpoint  */
    UOTGHS->UOTGHS_DEVEPTCFG[n] = cfg;                       /* allocate + config */
    /* (DEVEPTISR.CFGOK check omitted — HARDWARE-VALIDATION TODO.) */
}

uint16_t usbd_ep_write(uint8_t ep, const uint8_t *data, uint16_t len)
{
    uint8_t n = ep & 0x0F;
    if (n >= NUM_EP) return 0;
    if (len > 64) len = 64;

    volatile uint8_t *fifo = EP_FIFO(n);
    for (uint16_t i = 0; i < len; i++) fifo[i] = data[i];

    UOTGHS->UOTGHS_DEVEPTICR[n] = UOTGHS_DEVEPTICR_TXINIC;   /* ack: hand to USB */
    UOTGHS->UOTGHS_DEVEPTIDR[n] = UOTGHS_DEVEPTIDR_FIFOCONC; /* commit the bank  */
    UOTGHS->UOTGHS_DEVEPTIER[n] = UOTGHS_DEVEPTIER_TXINES;   /* arm IN-done poll */
    return len;
}

uint16_t usbd_ep_read(uint8_t ep, uint8_t *data, uint16_t max)
{
    uint8_t n = ep & 0x0F;
    if (n >= NUM_EP) return 0;
    if (!(UOTGHS->UOTGHS_DEVEPTISR[n] & UOTGHS_DEVEPTISR_RXOUTI))
        return 0;                                   /* no OUT data ready */
    uint16_t cnt = (uint16_t)((UOTGHS->UOTGHS_DEVEPTISR[n] & UOTGHS_DEVEPTISR_BYCT_Msk)
                              >> UOTGHS_DEVEPTISR_BYCT_Pos);
    if (cnt > max) cnt = max;

    volatile uint8_t *fifo = EP_FIFO(n);
    for (uint16_t i = 0; i < cnt; i++) data[i] = fifo[i];

    UOTGHS->UOTGHS_DEVEPTICR[n] = UOTGHS_DEVEPTICR_RXOUTIC;  /* ack OUT       */
    UOTGHS->UOTGHS_DEVEPTIDR[n] = UOTGHS_DEVEPTIDR_FIFOCONC; /* free the bank */
    return cnt;
}

void usbd_ep_read_setup(uint8_t *setup8)
{
    volatile uint8_t *fifo = EP_FIFO(0);
    for (uint8_t i = 0; i < 8; i++) setup8[i] = fifo[i];
    UOTGHS->UOTGHS_DEVEPTICR[0] = UOTGHS_DEVEPTICR_RXSTPIC;  /* ack SETUP */
}

void usbd_ep_stall(uint8_t ep, bool stall)
{
    uint8_t n = ep & 0x0F;
    if (n >= NUM_EP) return;
    if (stall) {
        UOTGHS->UOTGHS_DEVEPTIER[n] = UOTGHS_DEVEPTIER_STALLRQS;
    } else {
        UOTGHS->UOTGHS_DEVEPTIDR[n] = UOTGHS_DEVEPTIDR_STALLRQC;
        UOTGHS->UOTGHS_DEVEPTICR[n] = UOTGHS_DEVEPTICR_STALLEDIC;
        UOTGHS->UOTGHS_DEVEPTIER[n] = UOTGHS_DEVEPTIER_RSTDTS;   /* reset toggle */
    }
}

usbd_event_t usbd_poll(void)
{
    usbd_event_t e = { USBD_EV_NONE, 0 };

    if (UOTGHS->UOTGHS_DEVISR & UOTGHS_DEVISR_EORST) {
        UOTGHS->UOTGHS_DEVICR = UOTGHS_DEVICR_EORSTC;
        e.kind = USBD_EV_RESET; return e;
    }
    for (uint8_t n = 0; n < NUM_EP; n++) {
        uint32_t s = UOTGHS->UOTGHS_DEVEPTISR[n];
        if (n == 0 && (s & UOTGHS_DEVEPTISR_RXSTPI)) {
            e.kind = USBD_EV_SETUP; e.ep = 0; return e;
        }
        /* IN done only when we armed TXINE and the bank is free again. */
        if ((s & UOTGHS_DEVEPTISR_TXINI) &&
            (UOTGHS->UOTGHS_DEVEPTIMR[n] & UOTGHS_DEVEPTIMR_TXINE)) {
            UOTGHS->UOTGHS_DEVEPTIDR[n] = UOTGHS_DEVEPTIDR_TXINEC;
            e.kind = USBD_EV_IN_DONE; e.ep = (uint8_t)(USBD_EP_DIR_IN | n); return e;
        }
        if (s & UOTGHS_DEVEPTISR_RXOUTI) {
            e.kind = USBD_EV_OUT; e.ep = n; return e;
        }
    }
    return e;
}
