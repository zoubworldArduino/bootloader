/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file bl_main.c
 * \brief Top-level bootloader flow, shared by every personality. The selected
 *        application (src/app/<name>) provides only begin()/run()/bl_app_selected().
 */
#include "bl_app.h"
#include "hal.h"

void bl_main(void)
{
    hal_clock_init();
    if (!hal_entry_trigger())
        hal_jump_to_app(hal_memmap()->app_base);

    const bl_app_t *app = bl_app_selected();
    app->begin();
    app->run();
}
