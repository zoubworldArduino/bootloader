/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file driver_flash_nvm.c
 * \brief ATxmega flash self-programming through the NVM controller.
 *
 * XMEGA does not expose the classic ATmega SPM bit-fields, so <avr/boot.h> errors
 * out ("AVR processor does not provide bootloader support"). The flash is instead
 * programmed by the NVM peripheral, driven by the dedicated SPM instruction:
 *
 *   - Load the flash page buffer, word by word: NVM.CMD = LOAD_FLASH_BUFFER, the
 *     word to store goes in R1:R0, the in-page byte offset in Z (RAMPZ:ZH:ZL), then
 *     the CCP-protected SPM instruction commits it.
 *   - Erase+write the page: NVM.ADDR0/1/2 hold the 24-bit byte address (so > 64 KB
 *     parts are reached via NVM_ADDR2), NVM.CMD = ERASE_WRITE_FLASH_PAGE, then the
 *     CCP-protected SPM. NVMBUSY is polled until the controller is idle.
 *
 * The CCP+SPM pair must be atomic; we emit it with inline asm (out CCP, key ; spm),
 * matching Atmel's sp_driver. ERASE_WRITE_FLASH_PAGE does the erase implicitly, so a
 * stand-alone avr_flash_erase() is provided only for the HAL contract.
 *
 * Page size = SPM_PAGESIZE (256 B on 32/64 KB parts, 512 B on 128/192/256/384 KB).
 * Reads use pgm_read_byte_far() so they reach above the 64 KB near window too.
 */
#include "mcu.h"              /* <avr/io.h> → NVM, RAMPZ, CCP_SPM_gc */
#include <avr/pgmspace.h>
#include "driver_flash_nvm.h"

/* Wait for the NVM controller to finish the in-flight command. */
static void nvm_wait_busy(void)
{
    while ((NVM.STATUS & NVM_NVMBUSY_bm) != 0) { }
}

/* Trigger the loaded NVM.CMD with the CCP-protected SPM instruction, Z = `zaddr`
 * low 16 bits and RAMPZ = bits 16+. Loading Z, unlocking CCP and issuing spm must be
 * one atomic asm block (CCP arms only the next instruction). */
static void nvm_spm(uint16_t zl, uint8_t rampz)
{
    __asm__ __volatile__(
        "out  %[rampz_io], %[rampz]   \n\t"
        "movw r30, %[zl]              \n\t"   /* Z = zl */
        "out  %[ccp_io],   %[ccpspm]  \n\t"   /* unlock change protection */
        "spm                          \n\t"
        :
        : [rampz_io] "I" (_SFR_IO_ADDR(RAMPZ)), [rampz] "r" (rampz),
          [zl] "r" (zl),
          [ccp_io] "I" (_SFR_IO_ADDR(CCP)), [ccpspm] "r" ((uint8_t)CCP_SPM_gc)
        : "r30", "r31");
}

/* Store one 16-bit word into the flash page buffer at byte offset `off`. The word
 * must sit in R1:R0 when spm runs, so the movw and the CCP+spm are emitted together
 * (no compiler-inserted code may clobber R1:R0 in between). */
static void nvm_load_word(uint16_t off, uint16_t word)
{
    NVM.CMD = NVM_CMD_LOAD_FLASH_BUFFER_gc;
    __asm__ __volatile__(
        "movw r0, %[word]             \n\t"   /* R1:R0 = word to buffer */
        "movw r30, %[off]             \n\t"   /* Z = in-page byte offset */
        "out  %[ccp_io], %[ccpspm]    \n\t"
        "spm                          \n\t"
        "clr  r1                      \n\t"   /* restore GCC's zero-reg */
        :
        : [word] "r" (word), [off] "r" (off),
          [ccp_io] "I" (_SFR_IO_ADDR(CCP)), [ccpspm] "r" ((uint8_t)CCP_SPM_gc)
        : "r0", "r30", "r31");
}

/* Address-driven page command (erase, or erase+write) via NVM.ADDR + SPM. The byte
 * address also goes into RAMPZ:Z (some XMEGA revisions latch it from Z for SPM). */
static void nvm_page_cmd(uint32_t addr, uint8_t cmd)
{
    nvm_wait_busy();
    NVM.ADDR0 = (uint8_t)(addr & 0xFFu);
    NVM.ADDR1 = (uint8_t)((addr >> 8) & 0xFFu);
    NVM.ADDR2 = (uint8_t)((addr >> 16) & 0xFFu);
    NVM.CMD = cmd;
    nvm_spm((uint16_t)(addr & 0xFFFFu), (uint8_t)((addr >> 16) & 0xFFu));
    nvm_wait_busy();
    NVM.CMD = NVM_CMD_NO_OPERATION_gc;
}

void avr_flash_init(void)
{
    /* NVM is idle with CMD = NO_OPERATION at reset; nothing to set up. */
}

bl_status_t avr_flash_erase(uint32_t addr, uint32_t len)
{
    /* addr is page-aligned by the protocol; erase one page per SPM_PAGESIZE step. */
    while ((int32_t)len > 0) {
        nvm_page_cmd(addr, NVM_CMD_ERASE_FLASH_PAGE_gc);
        addr += SPM_PAGESIZE;
        len  -= SPM_PAGESIZE;
    }
    return BL_OK;
}

bl_status_t avr_flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    /* Walk the source with a 16-bit per-page remainder (page <= 512), keeping the
     * inner arithmetic 8/16-bit; only the page base address stays 32-bit (FAR). */
    while (len) {
        uint16_t avail = (len < SPM_PAGESIZE) ? (uint16_t)len : SPM_PAGESIZE;
        for (uint16_t i = 0; i < SPM_PAGESIZE; i += 2) {
            uint16_t w = 0xFFFFu;
            if (i + 1u < avail)   w = (uint16_t)(data[i] | (data[i + 1u] << 8));
            else if (i < avail)   w = (uint16_t)(data[i] | 0xFF00u);
            nvm_load_word(i, w);
        }
        nvm_page_cmd(addr, NVM_CMD_ERASE_WRITE_FLASH_PAGE_gc);  /* atomic erase+write */

        addr += SPM_PAGESIZE;
        data += avail;
        len  -= avail;
    }
    return BL_OK;
}

bl_status_t avr_flash_read(uint32_t addr, uint8_t *data, uint32_t len)
{
    /* FAR read (reaches > 64 KB): pgm_read_byte_far carries the full 24-bit address
     * each call, so it stays correct across the 64 KB boundary. */
    while (len--)
        *data++ = pgm_read_byte_far(addr++);
    return BL_OK;
}
