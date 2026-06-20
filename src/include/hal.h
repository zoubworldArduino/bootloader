/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file hal.h
 * \brief Driver-layer common API (layer A) — the MCU-independent contract.
 *
 * Each CPU port (src/<CPU>/driver/...) implements these functions by wrapping
 * raw register accesses. The protocol library (layer B) and applications
 * (layer C) depend only on this header, never on registers.
 */
#ifndef HAL_H
#define HAL_H

#include "bl_types.h"

/** Static description of the target memory map (filled by the CPU port). */
typedef struct {
    bl_addr_t flash_base;   /**< Start of program flash.                    */
    uint32_t  flash_size;   /**< Total program flash size (bytes).          */
    bl_addr_t app_base;     /**< Application start (after bootloader region).*/
    uint32_t  page_size;    /**< Flash write granularity (bytes).           */
    uint32_t  erase_size;   /**< Flash erase granularity: row/sector (bytes).*/
    uint32_t  bl_size;      /**< Reserved bootloader region size (bytes).   */
} hal_memmap_t;

/** Bring the core clock tree up to the operating frequency. */
void               hal_clock_init(void);

/** \return Pointer to this target's immutable memory map. */
const hal_memmap_t *hal_memmap(void);

/* --- Flash (self-programming) --------------------------------------------- */
bl_status_t        hal_flash_erase(bl_addr_t addr, uint32_t len);
bl_status_t        hal_flash_write(bl_addr_t addr, const uint8_t *data, uint32_t len);
bl_status_t        hal_flash_read (bl_addr_t addr, uint8_t *data, uint32_t len);

/* --- Boot decision & control ---------------------------------------------- */
/** \return true to stay in the bootloader, false to run the app. */
bool               hal_entry_trigger(void);
/** Hand control to the application at \p app_base (no return on success). */
void               hal_jump_to_app(bl_addr_t app_base);
/** Software reset of the MCU. */
void               hal_reset(void);

/* --- Status output (optional, may be a no-op) ----------------------------- */
void               hal_led(bool on);

#endif /* HAL_H */
