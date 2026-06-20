/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file mock_hal.c
 * \brief Host mock of the driver layer (hal.h) for unit tests: RAM-backed flash,
 *        recorded jump, no real hardware.
 */
#include "hal.h"
#include <string.h>

#define MOCK_FLASH_SIZE  0x10000u      /* 64 KB is enough for tests */

uint8_t  mock_flash[MOCK_FLASH_SIZE];
uint32_t mock_jump_addr;               /* last hal_jump_to_app() target */

static const hal_memmap_t k_mm = {
    .flash_base = 0, .flash_size = MOCK_FLASH_SIZE,
    .app_base = 0x2000, .page_size = 64, .erase_size = 256, .bl_size = 0x2000,
};

const hal_memmap_t *hal_memmap(void) { return &k_mm; }
void hal_clock_init(void) {}

bl_status_t hal_flash_erase(bl_addr_t a, uint32_t n)
{
    if (a + n > MOCK_FLASH_SIZE) return BL_ERR_RANGE;
    memset(&mock_flash[a], 0xFF, n);
    return BL_OK;
}
bl_status_t hal_flash_write(bl_addr_t a, const uint8_t *d, uint32_t n)
{
    if (a + n > MOCK_FLASH_SIZE) return BL_ERR_RANGE;
    memcpy(&mock_flash[a], d, n);
    return BL_OK;
}
bl_status_t hal_flash_read(bl_addr_t a, uint8_t *d, uint32_t n)
{
    if (a + n > MOCK_FLASH_SIZE) return BL_ERR_RANGE;
    memcpy(d, &mock_flash[a], n);
    return BL_OK;
}

bool hal_entry_trigger(void) { return true; }
void hal_jump_to_app(bl_addr_t a) { mock_jump_addr = a; }   /* record, don't jump */
void hal_reset(void) {}
void hal_led(bool on) { (void)on; }
