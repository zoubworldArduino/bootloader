/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file hal_gd32.c \brief GD32VF103 (RISC-V) driver-layer API. No VTOR; jump = call
 *  the application entry. FMC flash, GPIOA LED. UNVERIFIED regs; build is verified. */
#include "mcu.h"
#include "hal.h"
#include "config.h"
#include "driver_fmc_gd32.h"
static const hal_memmap_t k_mm = {
    .flash_base = GD32_FLASH_ADDR, .flash_size = GD32_FLASH_SIZE,
    .app_base = BL_APP_BASE, .page_size = GD32_PAGE_SIZE,
    .erase_size = GD32_PAGE_SIZE, .bl_size = BL_REGION_SIZE };
const hal_memmap_t *hal_memmap(void){ return &k_mm; }
void hal_clock_init(void){ RCU_APB2EN |= RCU_APB2EN_PAEN; fmc_gd32_init(); }
bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n){ return fmc_gd32_erase(a,n); }
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n){ return fmc_gd32_write(a,d,n); }
bl_status_t hal_flash_read (bl_addr_t a, uint8_t *d, uint32_t n){ return fmc_gd32_read(a,d,n); }
void hal_led(bool on){ GPIOA_BOP = on ? (1u<<BL_LED_PIN) : (1u<<(BL_LED_PIN+16)); }
void hal_reset(void){ for(;;){} }   /* TODO: GD32 reset */
bool hal_entry_trigger(void){ return *(volatile uint32_t*)(k_mm.app_base) == 0xFFFFFFFFu; }
void hal_jump_to_app(bl_addr_t app_base){ ((void(*)(void))(uintptr_t)app_base)(); for(;;){} }
