/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file mcuboot_app.c
 * \brief mcuboot personality: verified boot. Unlike the other personalities it
 *        serves no wire protocol — it validates the MCUboot image already in the
 *        application slot and only jumps when the SHA-256 integrity check passes;
 *        otherwise it stays in the bootloader (LED) and never hands over control.
 *        bl_main() (src/core) owns the trigger flow and calls begin()/run().
 */
#include "bl_app.h"
#include "hal.h"
#include "mcuboot.h"

static void mcuboot_begin(void)
{
    hal_led(false);
}

static void mcuboot_run(void)
{
    const hal_memmap_t *mm = hal_memmap();
    bl_addr_t entry = 0;

    /* Slot = application region: from app_base to the end of program flash. */
    uint32_t slot_len = (uint32_t)(mm->flash_base + mm->flash_size - mm->app_base);

    if (mcuboot_verify(mm->app_base, slot_len, &entry, NULL) == BL_OK)
        hal_jump_to_app(entry);          /* valid image — never returns on target */

    /* Invalid/absent image: refuse to boot. Stay lit and idle. */
    hal_led(true);
    for (;;) { }
}

static const bl_app_t k_app_mcuboot = {
    .name = "mcuboot", .begin = mcuboot_begin, .run = mcuboot_run,
};

const bl_app_t *bl_app_selected(void) { return &k_app_mcuboot; }
