/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file efm32gg_regs.h
 * \brief MINIMAL, hand-written EFM32GG990F1024 (Silicon Labs / Energy Micro
 *        "Giant Gecko", Cortex-M3) register definitions for the bootloader. The
 *        official Silicon Labs CMSIS device header (efm32gg990f1024.h) was NOT
 *        present on the build machine, so only the peripherals the bootloader
 *        needs are defined here: CMU (clock enables), MSC (flash self-program),
 *        UART0 (polled async UART) and GPIO. Addresses and bit encodings are from
 *        the EFM32GG Reference Manual (Silicon Labs), clean-room. Build is
 *        toolchain-verified (arm-none-eabi-gcc, -mcpu=cortex-m3); replace with the
 *        official Silicon Labs device header when available.
 *
 * The EFM32GG maps its 1 MB internal flash at 0x00000000 (CPU executes in place)
 * and 128 KB RAM at 0x20000000. Reset clock is the HFRCO at 14 MHz. The
 * bootloader is fully polled; no IRQs are used.
 */
#ifndef EFM32GG_REGS_H
#define EFM32GG_REGS_H

#include <stdint.h>

/* ----- CMSIS core (Cortex-M3, ARMv7-M, VTOR present, no FPU) ---------------- */
typedef enum IRQn {
    /* Cortex-M3 processor exceptions */
    NonMaskableInt_IRQn   = -14,
    HardFault_IRQn        = -13,
    MemoryManagement_IRQn = -12,
    BusFault_IRQn         = -11,
    UsageFault_IRQn       = -10,
    SVCall_IRQn           = -5,
    DebugMonitor_IRQn     = -4,
    PendSV_IRQn           = -2,
    SysTick_IRQn          = -1,
    /* EFM32GG peripheral IRQ for UART0 RX; the bootloader is polled. */
    UART0_RX_IRQn         = 20,
    UART0_TX_IRQn         = 21,
} IRQn_Type;

#define __CM3_REV              0x0200
#define __MPU_PRESENT          1   /* EFM32GG Cortex-M3 has an MPU              */
#define __VTOR_PRESENT         1   /* Cortex-M3 has VTOR                        */
#define __NVIC_PRIO_BITS       3
#define __Vendor_SysTickConfig 0

#include <core_cm3.h>

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ----- Memory map bases (EFM32GG RM, Memory System) ------------------------ */
#define EFM32GG_FLASH_BASE     0x00000000u   /* 1 MB internal flash, XIP        */
#define EFM32GG_RAM_BASE       0x20000000u   /* 128 KB SRAM                     */
#define EFM32GG_PAGE_SIZE      4096u          /* flash page = 4 KB              */

/* ----- CMU @ 0x400C8000 (Clock Management Unit) ---------------------------- */
/* On reset the HFRCO (14 MHz) clocks the core. We only enable peripheral clock
 * gates: HFPERCLKEN0 gates GPIO and the USART/UART peripherals.               */
#define CMU_BASE               0x400C8000u
#define CMU_HFPERCLKEN0        REG32(CMU_BASE + 0x044u)
#define CMU_HFPERCLKEN0_GPIO   (1u << 13)    /* GPIO clock enable               */
#define CMU_HFPERCLKEN0_UART0  (1u << 19)    /* UART0 clock enable              */
#define CMU_HFPERCLKEN0_USART1 (1u << 18)    /* USART1 clock enable             */

/* ----- MSC @ 0x400C0000 (Memory System Controller — flash program/erase) --- */
/* Unlock: MSC->LOCK = 0x1B71; enable writes: WRITECTRL.WREN = 1.
 * Word program: ADDRB = addr; WRITECMD.LADDRIM; WDATA = word; WRITECMD.WRITEONCE
 * (or WRITETRIG after WDATAREADY). Erase 4 KB page: ADDRB = addr; LADDRIM;
 * WRITECMD.ERASEPAGE. Poll STATUS.BUSY between steps; STATUS.WDATAREADY for the
 * write FIFO. (EFM32GG RM, MSC chapter.)                                       */
#define MSC_BASE                0x400C0000u
#define MSC_CTRL                REG32(MSC_BASE + 0x000u)
#define MSC_READCTRL            REG32(MSC_BASE + 0x004u)
#define MSC_WRITECTRL           REG32(MSC_BASE + 0x008u)
#define MSC_WRITECMD            REG32(MSC_BASE + 0x00Cu)
#define MSC_ADDRB               REG32(MSC_BASE + 0x010u)
#define MSC_WDATA               REG32(MSC_BASE + 0x018u)
#define MSC_STATUS              REG32(MSC_BASE + 0x01Cu)
#define MSC_LOCK                REG32(MSC_BASE + 0x03Cu)

#define MSC_UNLOCK_CODE         0x1B71u       /* write to MSC_LOCK to unlock     */

#define MSC_WRITECTRL_WREN      (1u << 0)     /* enable write/erase              */

#define MSC_WRITECMD_LADDRIM    (1u << 0)     /* load ADDRB into internal addr   */
#define MSC_WRITECMD_ERASEPAGE  (1u << 1)     /* erase the loaded page           */
#define MSC_WRITECMD_WRITEEND   (1u << 2)     /* end write mode                  */
#define MSC_WRITECMD_WRITEONCE  (1u << 3)     /* program one word from WDATA     */
#define MSC_WRITECMD_WRITETRIG  (1u << 4)     /* trigger a sequence of writes    */

#define MSC_STATUS_BUSY         (1u << 0)     /* erase/write in progress         */
#define MSC_STATUS_LOCKED       (1u << 1)     /* addr locked / write masked      */
#define MSC_STATUS_INVADDR      (1u << 2)     /* loaded addr invalid             */
#define MSC_STATUS_WDATAREADY   (1u << 3)     /* WDATA can accept the next word   */

/* ----- GPIO @ 0x40006000 (per-port P[] array, stride 0x24) ----------------- */
/* P[port]: CTRL(0x00) MODEL(0x04) MODEH(0x08) DOUT(0x0C) DOUTSET(0x10)
 *          DOUTCLR(0x14) DOUTTGL(0x18) DIN(0x1C) PINLOCKN(0x20).
 * MODEL/MODEH hold 4 bits per pin (low 8 pins / high 8 pins). Mode 4 = push-pull
 * output; mode 1 = input. (EFM32GG RM, GPIO chapter.)                          */
#define GPIO_BASE               0x40006000u
#define GPIO_PORT_STRIDE        0x24u
#define GPIO_P(port)            (GPIO_BASE + GPIO_PORT_STRIDE * (uint32_t)(port))
#define GPIO_Px_MODEL(port)     REG32(GPIO_P(port) + 0x04u)
#define GPIO_Px_MODEH(port)     REG32(GPIO_P(port) + 0x08u)
#define GPIO_Px_DOUT(port)      REG32(GPIO_P(port) + 0x0Cu)
#define GPIO_Px_DOUTSET(port)   REG32(GPIO_P(port) + 0x10u)
#define GPIO_Px_DOUTCLR(port)   REG32(GPIO_P(port) + 0x14u)
#define GPIO_Px_DIN(port)       REG32(GPIO_P(port) + 0x1Cu)
#define GPIO_MODE_PUSHPULL      4u            /* MODEL/MODEH nibble: push-pull   */
#define GPIO_MODE_INPUT         1u            /* MODEL/MODEH nibble: input       */
/* Port indices (GPIO_PORTA..F = 0..5). */
#define GPIO_PORTA              0u
#define GPIO_PORTB              1u
#define GPIO_PORTC              2u
#define GPIO_PORTD              3u
#define GPIO_PORTE              4u
#define GPIO_PORTF              5u

/* ----- UART0 @ 0x4000E000 (USART-class async UART, register layout) -------- */
/* CTRL(0x00) FRAME(0x04) ... CMD(0x0C) STATUS(0x10) CLKDIV(0x14)
 * RXDATA(0x18) ... TXDATA(0x34) ... ROUTE(0x54).
 * Async 8N1: FRAME = 8 data, no parity, 1 stop. Baud uses the oversampled
 * fractional divider: CLKDIV = 256 * (fHFPER / (16 * baud) - 1).
 * ROUTE selects the pin location and enables TX/RX pins. (EFM32GG RM, USART.)  */
#define UART0_BASE              0x4000E000u
#define UART0_CTRL              REG32(UART0_BASE + 0x000u)
#define UART0_FRAME             REG32(UART0_BASE + 0x004u)
#define UART0_CMD               REG32(UART0_BASE + 0x00Cu)
#define UART0_STATUS            REG32(UART0_BASE + 0x010u)
#define UART0_CLKDIV            REG32(UART0_BASE + 0x014u)
#define UART0_RXDATA            REG32(UART0_BASE + 0x018u)
#define UART0_TXDATA            REG32(UART0_BASE + 0x034u)
#define UART0_ROUTE             REG32(UART0_BASE + 0x054u)

/* CMD bitfields. */
#define UART_CMD_RXEN           (1u << 0)
#define UART_CMD_RXDIS          (1u << 1)
#define UART_CMD_TXEN           (1u << 2)
#define UART_CMD_TXDIS          (1u << 3)
#define UART_CMD_CLEARTX        (1u << 8)
#define UART_CMD_CLEARRX        (1u << 9)
/* STATUS bitfields. */
#define UART_STATUS_TXENS       (1u << 1)
#define UART_STATUS_RXDATAV     (1u << 7)     /* RX buffer has a byte            */
#define UART_STATUS_TXBL        (1u << 6)     /* TX buffer can take a byte       */
#define UART_STATUS_TXC         (1u << 5)     /* TX complete (shift reg empty)   */
/* FRAME bitfields: 8 data bits, no parity, 1 stop bit (8N1). */
#define UART_FRAME_DATABITS_8   (0x5u << 0)   /* DATABITS field: 8 bits          */
#define UART_FRAME_PARITY_NONE  (0x0u << 8)
#define UART_FRAME_STOPBITS_1   (0x1u << 12)
#define UART_FRAME_8N1          (UART_FRAME_DATABITS_8 | UART_FRAME_PARITY_NONE | \
                                 UART_FRAME_STOPBITS_1)
/* CTRL bitfields: async, no oversampling override (OVS = 16x default = 0). */
#define UART_CTRL_OVS_X16       (0x0u << 5)
/* ROUTE bitfields: enable TX/RX pins and pick a pin LOCATION. */
#define UART_ROUTE_RXPEN        (1u << 0)
#define UART_ROUTE_TXPEN        (1u << 1)
#define UART_ROUTE_LOCATION(n)  ((uint32_t)(n) << 8)

#endif /* EFM32GG_REGS_H */
