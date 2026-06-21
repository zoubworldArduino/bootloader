/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_rp2040.c
 * \brief RP2040 self-programming of the EXTERNAL QSPI flash via the on-chip
 *        bootrom functions (the standard Pico SDK approach). The RP2040 cannot
 *        program its flash with simple register writes: the flash is off-chip,
 *        reached over QSPI/SSI and normally mapped read-only at XIP 0x10000000.
 *        The bootrom (16 KB ROM at 0x0000) exposes helpers we look up by code:
 *
 *          'IF' connect_internal_flash  - take over the QSPI pads from XIP
 *          'EX' flash_exit_xip          - leave XIP, put SSI in command mode
 *          'RE' flash_range_erase       - erase (4 KB sectors / 32 KB / 64 KB)
 *          'RP' flash_range_program     - program in 256-byte pages
 *          'FC' flash_flush_cache       - invalidate XIP cache after writing
 *          'CX' flash_enter_cmd_xip     - restore XIP so code is executable again
 *
 * Offsets into flash passed to the ROM are FLASH-RELATIVE (0-based), so we strip
 * the XIP base before calling.
 *
 * RAM-RESIDENT CRITICAL SECTION (this is now REAL, not just documented):
 * While the QSPI is in command mode (between flash_exit_xip and
 * flash_enter_cmd_xip) the XIP window is unmapped — ANY instruction fetch from
 * 0x10xxxxxx faults. Therefore the whole connect → exit_xip → erase/program →
 * flush → enter_xip sequence is packed into a single function placed in the
 * .ramfunc section (rp2040_flash_op_ram). The linker (rp2040_bootzone.ld) copies
 * .ramfunc into SRAM as part of .data, so this routine executes from
 * 0x2000xxxx. Proof: `arm-none-eabi-nm bootloader_*.elf | grep flash_op_ram`
 * shows a 0x2000xxxx address (same technique as the Kinetis ftfe_launch_ram).
 * The bootrom helpers it calls live in ROM at 0x0000 (NOT in XIP flash), so
 * calling them through pointers while XIP is down is safe. IRQs are disabled
 * across the section so no flash-resident ISR can run while XIP is off.
 *
 * ROM lookup mechanics (datasheet 2.8.3): a 16-bit code is (c1<<8 | c2). The ROM
 * exports rom_func_table (ptr at 0x14) and a rom_table_lookup routine (ptr at
 * 0x18) which scans the table and returns the function entry point.
 */
#include "mcu.h"
#include "config.h"
#include "driver_flash_rp2040.h"

/* rom_table_lookup signature (datasheet): void* (*)(uint16_t *table, uint32_t code). */
typedef void *(*rom_table_lookup_fn)(uint16_t *table, uint32_t code);

/* Bootrom flash helper signatures. */
typedef void (*rom_void_fn)(void);
typedef void (*rom_flash_erase_fn)(uint32_t addr, uint32_t count,
                                   uint32_t block_size, uint8_t block_cmd);
typedef void (*rom_flash_program_fn)(uint32_t addr, const uint8_t *data, uint32_t count);

#define ROM_CODE(c1, c2) ((uint32_t)(c1) | ((uint32_t)(c2) << 8))

static rom_void_fn          rom_connect_internal_flash;
static rom_void_fn          rom_flash_exit_xip;
static rom_flash_erase_fn   rom_flash_range_erase;
static rom_flash_program_fn rom_flash_range_program;
static rom_void_fn          rom_flash_flush_cache;
static rom_void_fn          rom_flash_enter_cmd_xip;
static bool                 rom_ready;

static void *rom_func(uint32_t code)
{
    /* The two table pointers live at fixed ROM offsets, stored as 16-bit values. */
    uint16_t *func_table = (uint16_t *)(uintptr_t)RP2040_ROM_FUNC_TABLE;
    rom_table_lookup_fn lookup =
        (rom_table_lookup_fn)(uintptr_t)RP2040_ROM_TABLE_LOOKUP;
    return lookup(func_table, code);
}

void rp2040_flash_init(void)
{
    rom_connect_internal_flash = (rom_void_fn)rom_func(ROM_CODE('I', 'F'));
    rom_flash_exit_xip         = (rom_void_fn)rom_func(ROM_CODE('E', 'X'));
    rom_flash_range_erase      = (rom_flash_erase_fn)rom_func(ROM_CODE('R', 'E'));
    rom_flash_range_program    = (rom_flash_program_fn)rom_func(ROM_CODE('R', 'P'));
    rom_flash_flush_cache      = (rom_void_fn)rom_func(ROM_CODE('F', 'C'));
    rom_flash_enter_cmd_xip    = (rom_void_fn)rom_func(ROM_CODE('C', 'X'));
    rom_ready = rom_connect_internal_flash && rom_flash_exit_xip &&
                rom_flash_range_erase && rom_flash_range_program &&
                rom_flash_flush_cache && rom_flash_enter_cmd_xip;
}

/* Operation selector for the single RAM-resident critical section. */
enum { FLASH_OP_ERASE = 0, FLASH_OP_PROGRAM = 1 };

/*
 * THE critical section — runs entirely from SRAM (.ramfunc).
 * No call into XIP flash may happen between exit_xip and enter_cmd_xip; the only
 * calls here are through the ROM function pointers (ROM @ 0x0000) and this
 * function itself is RAM-resident, so the constraint is satisfied.
 *
 * noinline + the explicit section keep the compiler from cloning or hoisting any
 * part of it back into a flash-resident .text section.
 */
__attribute__((section(".ramfunc"), noinline, used))
static void rp2040_flash_op_ram(int op, uint32_t off,
                                const uint8_t *data, uint32_t len)
{
    rom_connect_internal_flash();
    rom_flash_exit_xip();

    if (op == FLASH_OP_ERASE)
        rom_flash_range_erase(off, len, BL_FLASH_SECTOR, 0x20u); /* 4 KB, cmd 0x20 */
    else
        rom_flash_range_program(off, data, len);

    rom_flash_flush_cache();
    rom_flash_enter_cmd_xip();
}

bl_status_t rp2040_flash_erase(uint32_t addr, uint32_t len)
{
    if (!rom_ready) return BL_ERR_UNSUPPORTED;
    if (addr < RP2040_XIP_BASE) return BL_ERR_RANGE;
    uint32_t off = addr - RP2040_XIP_BASE;
    if ((off & (BL_FLASH_SECTOR - 1u)) || (len & (BL_FLASH_SECTOR - 1u)))
        return BL_ERR_PARAM;

    __disable_irq();
    rp2040_flash_op_ram(FLASH_OP_ERASE, off, 0, len);
    __enable_irq();
    return BL_OK;
}

bl_status_t rp2040_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if (!rom_ready) return BL_ERR_UNSUPPORTED;
    if (addr < RP2040_XIP_BASE) return BL_ERR_RANGE;
    uint32_t off = addr - RP2040_XIP_BASE;
    if ((off & (BL_FLASH_PAGE - 1u)) || (len & (BL_FLASH_PAGE - 1u)))
        return BL_ERR_PARAM;

    __disable_irq();
    rp2040_flash_op_ram(FLASH_OP_PROGRAM, off, data, len);
    __enable_irq();
    return BL_OK;
}

bl_status_t rp2040_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    /* XIP read path: flash is memory-mapped read-only at 0x10000000. */
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}
