/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_ftfe.c
 * \brief NXP Kinetis FTFE program/erase sequences.
 *
 * FCCOB packing follows the NXP convention of aliasing &FTFE->FCCOB3 as a uint32
 * array so whole 32-bit words are written at once:
 *   fccob[0] = (command << 24) | (addr24)   -> FCCOB0=cmd, FCCOB1..3 = addr[23:0]
 *   fccob[1] = data word 0                   -> FCCOB4..7
 *   fccob[2] = data word 1                   -> FCCOB8..B   (phrase = 8 bytes)
 * The command is launched by writing 1 to FSTAT.CCIF; that write and the completion
 * poll execute from RAM (ftfe_launch_ram) so no flash fetch occurs while the
 * program-flash block is stalled.
 */
#include "mcu.h"
#include "driver_flash_ftfe.h"

#define FTFE_CMD_PROGRAM_PHRASE   0x07u
#define FTFE_CMD_ERASE_SECTOR     0x09u

static volatile uint32_t *const k_fccob = (volatile uint32_t *)&FTFE->FCCOB3;

/* Critical section: clear CCIF to launch, then spin until the command completes.
 * MUST run from RAM (.ramfunc) — see file header. */
__attribute__((section(".ramfunc"), noinline))
static void ftfe_launch_ram(void)
{
    FTFE->FSTAT = FTFE_FSTAT_CCIF_MASK;                 /* launch */
    while (!(FTFE->FSTAT & FTFE_FSTAT_CCIF_MASK)) { }   /* wait done */
}

static bl_status_t ftfe_exec(void)
{
    /* Clear any stale protection/access/collision errors before launching. */
    FTFE->FSTAT = FTFE_FSTAT_RDCOLERR_MASK | FTFE_FSTAT_ACCERR_MASK | FTFE_FSTAT_FPVIOL_MASK;
    ftfe_launch_ram();
    if (FTFE->FSTAT & (FTFE_FSTAT_ACCERR_MASK | FTFE_FSTAT_FPVIOL_MASK | FTFE_FSTAT_MGSTAT0_MASK))
        return BL_ERR;
    return BL_OK;
}

void ftfe_init(void)
{
    while (!(FTFE->FSTAT & FTFE_FSTAT_CCIF_MASK)) { }   /* wait controller idle */
}

bl_status_t ftfe_erase_sector(uint32_t addr, uint32_t len)
{
    uint32_t a = addr & ~(FTFE_SECTOR_SIZE - 1u);
    uint32_t end = addr + len;
    for (; a < end; a += FTFE_SECTOR_SIZE) {
        while (!(FTFE->FSTAT & FTFE_FSTAT_CCIF_MASK)) { }
        k_fccob[0] = (FTFE_CMD_ERASE_SECTOR << 24) | (a & 0x00FFFFFFu);
        if (ftfe_exec() != BL_OK) return BL_ERR;
    }
    return BL_OK;
}

bl_status_t ftfe_program(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if (addr & (FTFE_PHRASE_SIZE - 1u)) return BL_ERR_PARAM;

    while (len) {
        uint8_t buf[FTFE_PHRASE_SIZE];
        uint32_t chunk = (len < FTFE_PHRASE_SIZE) ? len : FTFE_PHRASE_SIZE;
        /* Pad a short final phrase with 0xFF (erased state). */
        for (uint32_t i = 0; i < FTFE_PHRASE_SIZE; i++)
            buf[i] = (i < chunk) ? data[i] : 0xFFu;

        uint32_t w0 = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8)
                    | ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
        uint32_t w1 = (uint32_t)buf[4] | ((uint32_t)buf[5] << 8)
                    | ((uint32_t)buf[6] << 16) | ((uint32_t)buf[7] << 24);

        while (!(FTFE->FSTAT & FTFE_FSTAT_CCIF_MASK)) { }
        k_fccob[0] = (FTFE_CMD_PROGRAM_PHRASE << 24) | (addr & 0x00FFFFFFu);
        k_fccob[1] = w0;
        k_fccob[2] = w1;
        if (ftfe_exec() != BL_OK) return BL_ERR;

        addr += chunk; data += chunk; len -= chunk;
    }
    return BL_OK;
}

bl_status_t ftfe_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++) data[i] = src[i];
    return BL_OK;
}
