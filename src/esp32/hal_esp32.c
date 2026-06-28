/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/**
 * \file hal_esp32.c
 * \brief ESP32 (original, Espressif, Xtensa LX6 DUAL-CORE) driver-layer API.
 *
 *  EXTERNAL XIP FLASH: the memory map reflects the instruction-bus flash window
 *  (0x400D0000). app_base is an IROM virtual address; erase/write are delegated
 *  to the SPI-NOR driver (documented stub on the write path — see that file).
 *  No CMSIS / no ARM VTOR: "jump to app" is a plain call to the app entry, which
 *  on a real ESP32 would normally be done by the ROM via the partition table.
 *  Structure mirrors hal_esp32s3.c; the differences vs the S3 are the LEGACY DPORT
 *  clock-enable register and the 0x3FF4_xxxx peripheral / 0x400D0000 flash bases.
 *  UNVERIFIED registers; toolchain-verified (xtensa-esp32-elf-gcc 15.2.0) but NOT
 *  hardware-verified.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_spiflash_esp32.h"

static const hal_memmap_t k_mm = {
    .flash_base = ESP32_FLASH_IROM_BASE,
    .flash_size = ESP32_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = ESP32_FLASH_PAGE,    /* 256 B SPI-NOR program page             */
    .erase_size = ESP32_FLASH_SECTOR,  /* 4 KB SPI-NOR sector                    */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* The ROM 1st/2nd-stage bootloaders have already configured the PLL/clock tree
     * and the SPI flash cache before handing control to us; we only enable the
     * UART0 clock (via DPORT) and the SPI-flash helper. The APP cpu stays parked. */
    DPORT_PERIP_CLK_EN_REG |= DPORT_UART_CLK_EN;
    spiflash_esp32_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return spiflash_esp32_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return spiflash_esp32_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return spiflash_esp32_read(a, d, n); }

void hal_led(bool on)
{
    GPIO_ENABLE_W1TS_REG = (1u << BL_LED_PIN);      /* drive-enable the LED pin   */
    if (on) GPIO_OUT_W1TS_REG = (1u << BL_LED_PIN);
    else    GPIO_OUT_W1TC_REG = (1u << BL_LED_PIN);
}

void hal_reset(void)
{
    /* Software system reset via RTC_CNTL_OPTIONS0_REG.SW_SYS_RST (bit 31).
     * Register/bit are best-effort (TRM) and UNVERIFIED; halt if it does not take. */
    RTC_CNTL_OPTIONS0_REG |= RTC_CNTL_SW_SYS_RST;
    for (;;) { }
}

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader if the application slot is erased (0xFFFFFFFF). */
    return *(volatile uint32_t *)(uintptr_t)k_mm.app_base == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /* No ARM vector table to relocate on Xtensa: call the app entry point directly.
     * On real silicon the ROM normally maps & starts the app (and its own Xtensa
     * window/vector setup) via the partition table; this direct call is the
     * toolchain-port equivalent. */
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}
