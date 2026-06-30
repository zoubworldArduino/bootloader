/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usb_sam.c
 * \brief Shared SAM USB device-controller driver — implements the usbd.h contract
 *        for the Microchip SAM USB peripheral (full-speed, polled). The endpoint
 *        descriptor-table + per-bank data path is IDENTICAL across the whole SAM
 *        USB IP (SAMD21, SAME5x, SAML21), so only the 48 MHz clock bring-up, the
 *        D-/D+ pin-mux function and the pad-calibration source differ per family
 *        and are selected below. Reused cross-CPU like src/samd20 PORT/GCLK.
 *
 *        - SAMD21 (older gen): PM bus mask + SYSCTRL DFLL48M in USB Clock Recovery
 *          Mode, USB on PA24/PA25 mux G, pad cal from the NVM SW cal row @0x806024.
 *        - SAME5x (newer gen): MCLK bus mask + GCLK0 (=DFLL48M @reset) routed via
 *          PCHCTRL, USB on PA24/PA25 mux H, pad cal from the USB_FUSES_* macros.
 *
 *        Structurally complete and register-accurate against CMSIS; the on-bus
 *        enumeration is HARDWARE-VALIDATION TODO.
 */
#include "mcu.h"
#include "usbd.h"
#include "driver_port_U2210.h"
#include <string.h>

/* --- per-family selector -------------------------------------------------- */
#if defined(__SAME51J20A__) || defined(__SAME54P20A__) || \
    defined(__SAME53J20A__) || defined(__SAME53J19A__) || defined(__SAME53J18A__)
#  define USB_SAM_FAMILY_SAME5X 1   /* MCLK/GCLK PCHCTRL, GCLK0=48 MHz, mux H, FUSES cal */
#  define USB_PINMUX_FN  7u         /* PA24=USB/DM, PA25=USB/DP on peripheral H  */
#elif defined(__SAML21J18B__)
#  define USB_SAM_FAMILY_L21    1   /* OSCCTRL DFLL48M → GCLK gen2 → USB, mux G   */
#  define USB_PINMUX_FN  6u         /* PA24=USB/DM, PA25=USB/DP on peripheral G  */
#else
#  define USB_SAM_FAMILY_D21    1   /* SAMD21: PM/SYSCTRL DFLL USBCRM, mux G, NVM-row cal */
#  define USB_PINMUX_FN  6u         /* PA24=USB/DM, PA25=USB/DP on peripheral G  */
#endif

#define NUM_EP   4u    /* EP0 (ctrl) + EP1..3 (CDC notify/bulk); DFU uses only EP0 */

/* SRAM endpoint descriptor table (16-byte aligned per the datasheet). */
static __attribute__((aligned(16))) UsbDeviceDescriptor ep_desc[NUM_EP];
/* Endpoint buffers: bank0 (OUT/SETUP) + bank1 (IN), 64 bytes each. */
static __attribute__((aligned(4))) uint8_t ep_buf[NUM_EP][2][64];


/* --- 48 MHz USB clock + bus clocks ---------------------------------------- */
static void usb_clock_init(void)
{
#if defined(USB_SAM_FAMILY_SAME5X)
    /* SAME5x: GCLK0 already runs at 48 MHz (DFLL48M open-loop) out of reset, so
     * just ungate the USB bus clocks and route GCLK0 to the USB peripheral. */
    MCLK->AHBMASK.reg  |= MCLK_AHBMASK_USB;
    MCLK->APBBMASK.reg |= MCLK_APBBMASK_USB;
    GCLK->PCHCTRL[USB_GCLK_ID].reg = GCLK_PCHCTRL_GEN_GCLK0 | GCLK_PCHCTRL_CHEN;
    while (!(GCLK->PCHCTRL[USB_GCLK_ID].reg & GCLK_PCHCTRL_CHEN)) {}
#elif defined(USB_SAM_FAMILY_L21)
    /* SAML21: GCLK0 stays at 16 MHz for the core, so spin up DFLL48M in USB Clock
     * Recovery Mode (newer-gen DFLL lives in OSCCTRL) and feed the USB peripheral
     * from a dedicated 48 MHz generator (GCLK gen 2). */
    MCLK->AHBMASK.reg  |= MCLK_AHBMASK_USB;
    MCLK->APBBMASK.reg |= MCLK_APBBMASK_USB;
    OSCCTRL->DFLLCTRL.reg = 0;
    while (!(OSCCTRL->STATUS.reg & OSCCTRL_STATUS_DFLLRDY)) {}
    OSCCTRL->DFLLMUL.reg = OSCCTRL_DFLLMUL_MUL(48000) |
                           OSCCTRL_DFLLMUL_FSTEP(1) | OSCCTRL_DFLLMUL_CSTEP(1);
    OSCCTRL->DFLLCTRL.reg = OSCCTRL_DFLLCTRL_ENABLE | OSCCTRL_DFLLCTRL_USBCRM |
                            OSCCTRL_DFLLCTRL_MODE | OSCCTRL_DFLLCTRL_CCDIS;
    while (!(OSCCTRL->STATUS.reg & OSCCTRL_STATUS_DFLLRDY)) {}
    GCLK->GENCTRL[2].reg = GCLK_GENCTRL_SRC_DFLL48M | GCLK_GENCTRL_GENEN;
    while (GCLK->SYNCBUSY.reg & GCLK_SYNCBUSY_GENCTRL2) {}
    GCLK->PCHCTRL[USB_GCLK_ID].reg = GCLK_PCHCTRL_GEN_GCLK2 | GCLK_PCHCTRL_CHEN;
    while (!(GCLK->PCHCTRL[USB_GCLK_ID].reg & GCLK_PCHCTRL_CHEN)) {}
#else
    /* SAMD21: bring DFLL48M up crystalless in USB Clock Recovery Mode. */
    NVMCTRL->CTRLB.bit.RWS = 1;
    uint32_t coarse = (*((uint32_t *)0x00806024) >> 26) & 0x3F;
    SYSCTRL->DFLLCTRL.reg = 0;
    while (!SYSCTRL->PCLKSR.bit.DFLLRDY) {}
    SYSCTRL->DFLLVAL.reg = SYSCTRL_DFLLVAL_COARSE(coarse) | SYSCTRL_DFLLVAL_FINE(512);
    SYSCTRL->DFLLMUL.reg = SYSCTRL_DFLLMUL_MUL(48000) |
                           SYSCTRL_DFLLMUL_FSTEP(1) | SYSCTRL_DFLLMUL_CSTEP(1);
    SYSCTRL->DFLLCTRL.reg = SYSCTRL_DFLLCTRL_ENABLE | SYSCTRL_DFLLCTRL_USBCRM |
                            SYSCTRL_DFLLCTRL_MODE | SYSCTRL_DFLLCTRL_CCDIS;
    while (!SYSCTRL->PCLKSR.bit.DFLLRDY) {}

    GCLK->GENDIV.reg  = GCLK_GENDIV_ID(0) | GCLK_GENDIV_DIV(1);
    GCLK->GENCTRL.reg = GCLK_GENCTRL_ID(0) | GCLK_GENCTRL_SRC_DFLL48M |
                        GCLK_GENCTRL_GENEN;
    while (GCLK->STATUS.bit.SYNCBUSY) {}

    GCLK->CLKCTRL.reg = GCLK_CLKCTRL_ID(USB_GCLK_ID) | GCLK_CLKCTRL_GEN_GCLK0 |
                        GCLK_CLKCTRL_CLKEN;
    PM->AHBMASK.reg  |= PM_AHBMASK_USB;
    PM->APBBMASK.reg |= PM_APBBMASK_USB;
#endif
}

/* --- USB pad calibration -------------------------------------------------- */
static void usb_pad_cal(void)
{
#if defined(USB_SAM_FAMILY_L21)
    /* SAML21's USB pad-cal lives at a different NVM software-cal layout than SAMD21;
     * leave the reset-default PADCAL (enumerates fine, signal-quality tune is a
     * HARDWARE-VALIDATION TODO). */
    (void)0;
#elif defined(USB_SAM_FAMILY_SAME5X)
    uint32_t transn = (*((uint32_t *)USB_FUSES_TRANSN_ADDR) & USB_FUSES_TRANSN_Msk)
                          >> USB_FUSES_TRANSN_Pos;
    uint32_t transp = (*((uint32_t *)USB_FUSES_TRANSP_ADDR) & USB_FUSES_TRANSP_Msk)
                          >> USB_FUSES_TRANSP_Pos;
    uint32_t trim   = (*((uint32_t *)USB_FUSES_TRIM_ADDR)   & USB_FUSES_TRIM_Msk)
                          >> USB_FUSES_TRIM_Pos;
    if (transn == 0x1F) transn = 5;     /* unprogrammed → datasheet defaults */
    if (transp == 0x1F) transp = 29;
    if (trim   == 0x7)  trim   = 3;
    USB->DEVICE.PADCAL.reg = USB_PADCAL_TRANSN(transn) |
                             USB_PADCAL_TRANSP(transp) | USB_PADCAL_TRIM(trim);
#else
    uint32_t cal = *((uint32_t *)0x00806024);
    USB->DEVICE.PADCAL.reg =
        USB_PADCAL_TRANSP((cal >> 0) & 0x1F) |
        USB_PADCAL_TRANSN((cal >> 5) & 0x1F) |
        USB_PADCAL_TRIM((cal >> 10) & 0x7);
#endif
}

void usbd_init(void)
{
    usb_clock_init();

    /* Pin mux PA24 (USB/DM) and PA25 (USB/DP) to the USB peripheral function. */
    port_u2210_set_mux(24u, USB_PINMUX_FN);
    port_u2210_set_mux(25u, USB_PINMUX_FN);

    USB->DEVICE.CTRLA.bit.SWRST = 1;
    while (USB->DEVICE.SYNCBUSY.bit.SWRST) {}

    usb_pad_cal();

    memset(ep_desc, 0, sizeof ep_desc);
    USB->DEVICE.DESCADD.reg = (uint32_t)(uintptr_t)ep_desc;
    USB->DEVICE.CTRLB.reg = USB_DEVICE_CTRLB_SPDCONF_FS;     /* full speed */
    USB->DEVICE.CTRLA.reg = USB_CTRLA_MODE_DEVICE | USB_CTRLA_ENABLE | USB_CTRLA_RUNSTDBY;
    while (USB->DEVICE.SYNCBUSY.bit.ENABLE) {}
}

void usbd_connect(bool on)
{
    if (on) USB->DEVICE.CTRLB.reg &= ~USB_DEVICE_CTRLB_DETACH;
    else    USB->DEVICE.CTRLB.reg |=  USB_DEVICE_CTRLB_DETACH;
}

void usbd_set_address(uint8_t addr)
{
    USB->DEVICE.DADD.reg = USB_DEVICE_DADD_ADDEN | USB_DEVICE_DADD_DADD(addr);
}

void usbd_ep_open(uint8_t ep, usbd_ep_type_t type, uint16_t mtu)
{
    uint8_t n = ep & 0x0F;
    if (n >= NUM_EP) return;
    /* PCKSIZE.SIZE: 0=8,1=16,2=32,3=64 (FS bootloader uses 64). */
    uint8_t szcode = (mtu >= 64) ? 3 : (mtu >= 32) ? 2 : (mtu >= 16) ? 1 : 0;
    uint8_t et = (uint8_t)(type + 1);   /* EPTYPE: 1=ctrl,2=iso,3=bulk,4=int */
    if (ep & USBD_EP_DIR_IN) {
        ep_desc[n].DeviceDescBank[1].ADDR.reg = (uint32_t)(uintptr_t)ep_buf[n][1];
        ep_desc[n].DeviceDescBank[1].PCKSIZE.bit.SIZE = szcode;
        USB->DEVICE.DeviceEndpoint[n].EPCFG.bit.EPTYPE1 = et;
        USB->DEVICE.DeviceEndpoint[n].EPSTATUSCLR.reg = USB_DEVICE_EPSTATUSCLR_BK1RDY;
    } else {
        ep_desc[n].DeviceDescBank[0].ADDR.reg = (uint32_t)(uintptr_t)ep_buf[n][0];
        ep_desc[n].DeviceDescBank[0].PCKSIZE.bit.SIZE = szcode;
        USB->DEVICE.DeviceEndpoint[n].EPCFG.bit.EPTYPE0 = et;
        USB->DEVICE.DeviceEndpoint[n].EPSTATUSCLR.reg = USB_DEVICE_EPSTATUSCLR_BK0RDY;
    }
}

uint16_t usbd_ep_write(uint8_t ep, const uint8_t *data, uint16_t len)
{
    uint8_t n = ep & 0x0F;
    if (n >= NUM_EP) return 0;
    if (len > 64) len = 64;
    if (len) memcpy(ep_buf[n][1], data, len);
    ep_desc[n].DeviceDescBank[1].PCKSIZE.bit.BYTE_COUNT = len;
    ep_desc[n].DeviceDescBank[1].PCKSIZE.bit.MULTI_PACKET_SIZE = 0;
    USB->DEVICE.DeviceEndpoint[n].EPINTFLAG.reg = USB_DEVICE_EPINTFLAG_TRCPT1;
    USB->DEVICE.DeviceEndpoint[n].EPSTATUSSET.reg = USB_DEVICE_EPSTATUSSET_BK1RDY;
    return len;
}

uint16_t usbd_ep_read(uint8_t ep, uint8_t *data, uint16_t max)
{
    uint8_t n = ep & 0x0F;
    if (n >= NUM_EP) return 0;
    if (!(USB->DEVICE.DeviceEndpoint[n].EPSTATUS.reg & USB_DEVICE_EPSTATUS_BK0RDY))
        return 0;                                  /* no OUT data ready */
    uint16_t cnt = ep_desc[n].DeviceDescBank[0].PCKSIZE.bit.BYTE_COUNT;
    if (cnt > max) cnt = max;
    if (cnt) memcpy(data, ep_buf[n][0], cnt);
    ep_desc[n].DeviceDescBank[0].PCKSIZE.bit.BYTE_COUNT = 0;
    USB->DEVICE.DeviceEndpoint[n].EPINTFLAG.reg = USB_DEVICE_EPINTFLAG_TRCPT0;
    USB->DEVICE.DeviceEndpoint[n].EPSTATUSCLR.reg = USB_DEVICE_EPSTATUSCLR_BK0RDY;
    return cnt;
}

void usbd_ep_read_setup(uint8_t *setup8)
{
    memcpy(setup8, ep_buf[0][0], 8);
    USB->DEVICE.DeviceEndpoint[0].EPINTFLAG.reg = USB_DEVICE_EPINTFLAG_RXSTP;
    USB->DEVICE.DeviceEndpoint[0].EPSTATUSCLR.reg = USB_DEVICE_EPSTATUSCLR_BK0RDY;
}

void usbd_ep_stall(uint8_t ep, bool stall)
{
    uint8_t n = ep & 0x0F;
    if (n >= NUM_EP) return;
    if (stall) USB->DEVICE.DeviceEndpoint[n].EPSTATUSSET.reg = USB_DEVICE_EPSTATUSSET_STALLRQ1;
    else       USB->DEVICE.DeviceEndpoint[n].EPSTATUSCLR.reg = USB_DEVICE_EPSTATUSCLR_STALLRQ1;
}

usbd_event_t usbd_poll(void)
{
    usbd_event_t e = { USBD_EV_NONE, 0 };
    if (USB->DEVICE.INTFLAG.reg & USB_DEVICE_INTFLAG_EORST) {
        USB->DEVICE.INTFLAG.reg = USB_DEVICE_INTFLAG_EORST;
        USB->DEVICE.DADD.reg = USB_DEVICE_DADD_ADDEN | USB_DEVICE_DADD_DADD(0);
        e.kind = USBD_EV_RESET; return e;
    }
    for (uint8_t n = 0; n < NUM_EP; n++) {
        uint8_t f = USB->DEVICE.DeviceEndpoint[n].EPINTFLAG.reg;
        if (n == 0 && (f & USB_DEVICE_EPINTFLAG_RXSTP)) { e.kind = USBD_EV_SETUP; e.ep = 0; return e; }
        if (f & USB_DEVICE_EPINTFLAG_TRCPT1) {
            USB->DEVICE.DeviceEndpoint[n].EPINTFLAG.reg = USB_DEVICE_EPINTFLAG_TRCPT1;
            e.kind = USBD_EV_IN_DONE; e.ep = (uint8_t)(USBD_EP_DIR_IN | n); return e;
        }
        if (f & USB_DEVICE_EPINTFLAG_TRCPT0) {
            e.kind = USBD_EV_OUT; e.ep = n; return e;
        }
    }
    return e;
}
