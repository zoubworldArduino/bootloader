/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_usb_pic32mm.c
 * \brief Microchip full-speed USB device-controller driver (Buffer-Descriptor-Table
 *        "USB-OTG" SIE) — implements the usbd.h contract for PIC32MM, full-speed,
 *        control + a couple of bulk endpoints, POLLED (no ISRs).
 *
 *        This is the same BDT-based SIE shared by PIC18-USB / PIC24-USB /
 *        PIC32MX-2xx / PIC32MM: a RAM Buffer Descriptor Table (BDT) whose base the
 *        SIE reads from U1BDTP1/2/3 as a PHYSICAL address, each endpoint direction
 *        described by an 8-byte BD { BDnSTAT word, buffer PHYSICAL address word }.
 *        The SIE owns a BD when its UOWN bit is set; ownership flips back to the CPU
 *        on transaction-complete (U1IR.TRNIF), and U1STAT then names the BD that
 *        finished. Target part: PIC32MM0256GPM064 (all USB SFRs verified in <xc.h>).
 *
 *        Minimal bootloader design: single-buffered (EVEN BD only, ping-pong reset
 *        at init); EP0 control + optional EP1 bulk. The 48 MHz USB clock bring-up is
 *        a documented placeholder (HARDWARE-VALIDATION TODO), matching config.h's
 *        FRC clock-assumption comment.
 */
#include "pic32mm_regs.h"      /* <xc.h> SFR map + PIC32_KVA_TO_PA / PIC32_PA_TO_KVA1 */
#include "usbd.h"
#include <string.h>

/* --- endpoint layout ------------------------------------------------------ */
#define NUM_EP   2u            /* EP0 (control) + EP1 (bulk); DFU uses only EP0 */
#define EP_MTU   64u           /* full-speed control/bulk max packet            */

/* --- BDnSTAT (BD word0) bit layout ---------------------------------------- */
#define BD_UOWN    (1u << 7)   /* 1 = SIE owns the BD, 0 = CPU owns it          */
#define BD_DTS     (1u << 6)   /* data-toggle value carried by this BD          */
#define BD_KEEP    (1u << 5)   /* (unused here) keep BD owned by SIE            */
#define BD_DTSEN   (1u << 3)   /* enable hardware data-toggle sync              */
#define BD_BSTALL  (1u << 2)   /* issue STALL handshake for this transfer       */
#define BD_BC_SHIFT   16u      /* byte-count field BDnSTAT<25:16>               */
#define BD_BC_MASK    0x3FFu   /* 10-bit byte count (max 1023)                  */
/* On completion the SIE writes the token PID into BDnSTAT<5:2>. */
#define BD_PID(stat)  (((stat) >> 2) & 0x0Fu)
#define PID_SETUP     0x0Du    /* SETUP token (host→device, control setup stage)*/

/* A Buffer Descriptor is two 32-bit words: status/count + buffer phys address. */
typedef struct { volatile uint32_t stat; volatile uint32_t addr; } bd_t;

/* The BDT is indexed by the SIE as (ENDPT*4 + DIR*2 + PPBI)*8 bytes, so we keep the
 * full 4-BD-per-endpoint stride even though we only ever use the EVEN (PPBI=0) BD —
 * that keeps the SIE's physical addressing correct while staying single-buffered. */
#define BDT_ENTRIES   (NUM_EP * 4u)
#define BD_IDX(ep, dir_in)  (((ep) * 4u) + ((dir_in) ? 2u : 0u))   /* EVEN BD */

/* 512-byte-aligned BDT (U1BDTP* only carry address bits [31:9]). */
static __attribute__((aligned(512))) bd_t bdt[BDT_ENTRIES];
/* Endpoint buffers: [ep][dir] (dir 0 = OUT/RX, 1 = IN/TX), 64 bytes each. */
static __attribute__((aligned(4))) uint8_t ep_buf[NUM_EP][2][EP_MTU];

/* Software data-toggle tracking (we drive DTS explicitly with DTSEN). */
static uint8_t tx_dts[NUM_EP];   /* next DATA0/1 to send on the IN BD  */
static uint8_t rx_dts[NUM_EP];   /* next DATA0/1 expected on the OUT BD */

/* PIC32MM (microAptiv UC) has no data cache, so the CPU can touch the BDT and the
 * endpoint buffers directly; only the SIE-visible pointers are converted to physical
 * addresses. Should a cached core ever reuse this driver, route buffer access through
 * PIC32_PA_TO_KVA1() (uncached KSEG1) — HARDWARE-VALIDATION TODO. */
static inline uint32_t phys(const void *v) { return PIC32_KVA_TO_PA(v); }

/* --- 48 MHz USB clock bring-up (documented placeholder) ------------------- */
static void usb_clock_init(void)
{
    /* HARDWARE-VALIDATION TODO — USB clock source.
     * The FS SIE needs a 48 MHz reference (USB clock). On PIC32MM this comes from the
     * USB PLL / FRC path selected by the DEVCFG2 configuration fuses (UPLLEN + the
     * FPLLIDIV/FPLLMUL/UPLLFSEL divider chain that yields 48 MHz from the 8 MHz FRC),
     * i.e. it is established at reset by the config words rather than by a runtime SFR
     * write. config.h documents the FRC-only assumption for the UART; a production USB
     * build must also program DEVCFG2 (UPLLEN=ON, dividers = 48 MHz) — validate on
     * hardware. Nothing to poke here beyond powering the module below. */
}

/* --- arm / re-arm a BD for the SIE ---------------------------------------- */
static void bd_arm_out(uint8_t ep)
{
    bd_t *b = &bdt[BD_IDX(ep, 0)];
    b->addr = phys(ep_buf[ep][0]);
    uint32_t s = ((uint32_t)EP_MTU << BD_BC_SHIFT) | BD_UOWN | BD_DTSEN;
    if (rx_dts[ep]) s |= BD_DTS;
    b->stat = s;
}

void usbd_init(void)
{
    usb_clock_init();

    U1PWRC |= _U1PWRC_USBPWR_MASK;          /* power the USB module on          */

    U1IE  = 0;                              /* polled: no interrupt sources     */
    U1EIE = 0;
    U1CON = 0;                              /* module disabled while we set up  */
    U1CNFG1 = 0;                            /* run in active mode, eye-pattern off */

    memset(bdt, 0, sizeof bdt);
    memset(tx_dts, 0, sizeof tx_dts);
    memset(rx_dts, 0, sizeof rx_dts);

    /* Publish the BDT base (PHYSICAL) into U1BDTP1/2/3 (address bits [31:9]). */
    uint32_t base = phys(bdt);
    U1BDTP1 = (base >> 8)  & 0xFFu;
    U1BDTP2 = (base >> 16) & 0xFFu;
    U1BDTP3 = (base >> 24) & 0xFFu;

    U1CON |= _U1CON_PPBRST_MASK;            /* reset the even/odd ping-pong ptr */
    U1CON &= ~_U1CON_PPBRST_MASK;

    U1ADDR = 0;                             /* default address 0 until enumerated */

    /* Enable EP0: handshake + RX + TX (control needs both directions). */
    U1EP0 = _U1EP0_EPHSHK_MASK | _U1EP0_EPRXEN_MASK | _U1EP0_EPTXEN_MASK;
    bd_arm_out(USBD_EP_CTRL);               /* arm EP0-OUT to catch the first SETUP */

    U1CON |= _U1CON_USBEN_MASK;             /* enable the SIE (D+/D- driven)     */
}

void usbd_connect(bool on)
{
    /* The internal transceiver enables the D+ pull-up together with the SIE, so
     * connect/disconnect maps onto U1CON.USBEN. */
    if (on) U1CON |=  _U1CON_USBEN_MASK;
    else    U1CON &= ~_U1CON_USBEN_MASK;
}

void usbd_set_address(uint8_t addr)
{
    /* Called after the SET_ADDRESS status stage (like the reference SAM driver). */
    U1ADDR = addr & _U1ADDR_DEVADDR_MASK;
}

void usbd_ep_open(uint8_t ep, usbd_ep_type_t type, uint16_t mtu)
{
    uint8_t n = ep & 0x0Fu;
    if (n >= NUM_EP) return;
    (void)type;                             /* FS ctrl/bulk share the same setup */
    (void)mtu;

    tx_dts[n] = 0;
    rx_dts[n] = 0;

    /* EPxCONDIS=0 lets EP0 pass SETUP; bulk endpoints disable control handshakes'
     * SETUP handling by setting EPCONDIS. All use handshaking + RX + TX enabled. */
    uint32_t cfg = _U1EP0_EPHSHK_MASK | _U1EP0_EPRXEN_MASK | _U1EP0_EPTXEN_MASK;
    if (n != 0) cfg |= _U1EP0_EPCONDIS_MASK;     /* non-control: no SETUP stage */

    volatile uint32_t *epreg = &U1EP0 + (n * 4u);   /* U1EPn are 16 bytes apart */
    *epreg = cfg;

    bd_arm_out(n);                          /* arm the OUT BD to receive         */
}

uint16_t usbd_ep_write(uint8_t ep, const uint8_t *data, uint16_t len)
{
    uint8_t n = ep & 0x0Fu;
    if (n >= NUM_EP) return 0;
    if (len > EP_MTU) len = EP_MTU;
    if (len) memcpy(ep_buf[n][1], data, len);

    bd_t *b = &bdt[BD_IDX(n, 1)];
    b->addr = phys(ep_buf[n][1]);
    uint32_t s = ((uint32_t)len << BD_BC_SHIFT) | BD_UOWN | BD_DTSEN;
    if (tx_dts[n]) s |= BD_DTS;
    b->stat = s;
    tx_dts[n] ^= 1u;                        /* alternate DATA0/DATA1 next time   */
    return len;
}

uint16_t usbd_ep_read(uint8_t ep, uint8_t *data, uint16_t max)
{
    uint8_t n = ep & 0x0Fu;
    if (n >= NUM_EP) return 0;

    bd_t *b = &bdt[BD_IDX(n, 0)];
    if (b->stat & BD_UOWN) return 0;        /* still owned by SIE: no OUT data    */

    uint16_t cnt = (uint16_t)((b->stat >> BD_BC_SHIFT) & BD_BC_MASK);
    if (cnt > max) cnt = max;
    if (cnt) memcpy(data, ep_buf[n][0], cnt);

    rx_dts[n] ^= 1u;                        /* next OUT packet toggles            */
    bd_arm_out(n);                          /* hand the BD back to the SIE        */
    return cnt;
}

void usbd_ep_read_setup(uint8_t *setup8)
{
    memcpy(setup8, ep_buf[0][0], 8);

    /* A SETUP always arrives as DATA0; the following data/status stage is DATA1. */
    rx_dts[0] = 1;
    tx_dts[0] = 1;
    bd_arm_out(USBD_EP_CTRL);               /* re-arm EP0-OUT for the next stage  */

    /* The SIE froze token processing (PKTDIS) after the SETUP stage — resume it. */
    U1CON &= ~_U1CON_PKTDIS_MASK;
}

void usbd_ep_stall(uint8_t ep, bool stall)
{
    uint8_t n = ep & 0x0Fu;
    if (n >= NUM_EP) return;
    volatile uint32_t *epreg = &U1EP0 + (n * 4u);
    if (stall) {
        *epreg |= _U1EP0_EPSTALL_MASK;
        /* Also arm the relevant BD with BSTALL so the next token is STALLed. */
        bd_t *b = &bdt[BD_IDX(n, (ep & USBD_EP_DIR_IN) ? 1u : 0u)];
        b->stat = BD_UOWN | BD_BSTALL;
    } else {
        *epreg &= ~_U1EP0_EPSTALL_MASK;
    }
}

usbd_event_t usbd_poll(void)
{
    usbd_event_t e = { USBD_EV_NONE, 0 };

    /* Bus reset: clear, drop back to address 0, re-arm EP0. */
    if (U1IR & _U1IR_URSTIF_MASK) {
        U1IR = _U1IR_URSTIF_MASK;           /* write-1-to-clear                   */
        U1ADDR = 0;
        U1CON &= ~_U1CON_PKTDIS_MASK;
        tx_dts[0] = rx_dts[0] = 0;
        bd_arm_out(USBD_EP_CTRL);
        e.kind = USBD_EV_RESET;
        return e;
    }

    /* Transaction complete: U1STAT names the finished BD (valid only while TRNIF=1).*/
    if (U1IR & _U1IR_TRNIF_MASK) {
        uint32_t stat = U1STAT;
        uint8_t ep  = (uint8_t)((stat & _U1STAT_ENDPT_MASK) >> _U1STAT_ENDPT_POSITION);
        uint8_t dir = (uint8_t)((stat & _U1STAT_DIR_MASK)   >> _U1STAT_DIR_POSITION);
        uint8_t idx = (uint8_t)(BD_IDX(ep, dir));

        uint32_t bdstat = (ep < NUM_EP) ? bdt[idx].stat : 0;
        U1IR = _U1IR_TRNIF_MASK;            /* clear → advance the U1STAT FIFO    */

        if (ep >= NUM_EP) return e;

        if (dir == 0) {                     /* OUT / SETUP direction              */
            if (BD_PID(bdstat) == PID_SETUP) {
                e.kind = USBD_EV_SETUP;     /* 8-byte SETUP now in ep_buf[0][0]   */
                e.ep = 0;
            } else {
                e.kind = USBD_EV_OUT;
                e.ep = ep;
            }
        } else {                            /* IN completed                       */
            e.kind = USBD_EV_IN_DONE;
            e.ep = (uint8_t)(USBD_EP_DIR_IN | ep);
        }
        return e;
    }

    return e;
}
