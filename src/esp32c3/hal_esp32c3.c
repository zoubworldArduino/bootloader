/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/**
 * \file hal_esp32c3.c
 * \brief ESP32-C3 (Espressif, RISC-V RV32IMC) driver-layer API.
 *
 *  EXTERNAL XIP FLASH: the memory map reflects the instruction-bus flash window
 *  (0x42000000). app_base is an IROM virtual address; erase/write are delegated
 *  to the SPI-NOR driver, which programs the chip through the mask-ROM
 *  esp_rom_spiflash_* routines (real logic; ROM addresses to be confirmed —
 *  see driver_spiflash_esp32c3.c and soc/esp32c3_rom.h).
 *  No VTOR / no CMSIS: "jump to app" is a plain call to the app entry, which on
 *  a real ESP32-C3 would normally be done by the ROM via the partition table.
 *  UNVERIFIED registers; build is toolchain-verified.
 */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_spiflash_esp32c3.h"

static const hal_memmap_t k_mm = {
    .flash_base = ESP32C3_FLASH_IROM_BASE,
    .flash_size = ESP32C3_FLASH_SIZE,
    .app_base   = BL_APP_BASE,
    .page_size  = ESP32C3_FLASH_PAGE,    /* 256 B SPI-NOR program page          */
    .erase_size = ESP32C3_FLASH_SECTOR,  /* 4 KB SPI-NOR sector                 */
    .bl_size    = BL_REGION_SIZE,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }

void hal_clock_init(void)
{
    /* The ROM first-stage bootloader has already configured the PLL/clock tree
     * and the SPI flash cache before handing control to us; we only enable the
     * UART clock and the SPI-flash helper. */
    SYSTEM_PERIP_CLK_EN0_REG |= SYSTEM_UART_CLK_EN;
    spiflash_esp32c3_init();
}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n) { return spiflash_esp32c3_erase(a, n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n) { return spiflash_esp32c3_write(a, d, n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n) { return spiflash_esp32c3_read(a, d, n); }

void hal_led(bool on)
{
    GPIO_ENABLE_W1TS_REG = (1u << BL_LED_PIN);      /* drive-enable the LED pin   */
    if (on) GPIO_OUT_W1TS_REG = (1u << BL_LED_PIN);
    else    GPIO_OUT_W1TC_REG = (1u << BL_LED_PIN);
}

void hal_reset(void) { for (;;) { } }   /* TODO(HW): RTC_CNTL software reset.     */

bool hal_entry_trigger(void)
{
    /* Stay in the bootloader if the application slot is erased (0xFFFFFFFF). */
    return *(volatile uint32_t *)(uintptr_t)k_mm.app_base == 0xFFFFFFFFu;
}

void hal_jump_to_app(bl_addr_t app_base)
{
    /* No vector table to relocate on RISC-V: call the app entry point directly.
     * On real silicon the ROM normally maps & starts the app via the partition
     * table; this direct call is the toolchain-port equivalent. */
    ((void (*)(void))(uintptr_t)app_base)();
    for (;;) { }
}
