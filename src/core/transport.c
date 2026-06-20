/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file transport.c
 * \brief Active-transport binding, byte wrappers, and optional autoprobe (Q3).
 */
#include "transport.h"

static const transport_drv_t *s_drv;

bl_status_t transport_select(const transport_drv_t *drv, const transport_cfg_t *cfg)
{
    if (!drv || !drv->init) return BL_ERR_PARAM;
    s_drv = drv;
    return drv->init(cfg);
}

const transport_drv_t *transport_active(void) { return s_drv; }

int  transport_getc(void)        { return s_drv ? s_drv->getc() : -1; }
bool transport_data_ready(void)  { return s_drv ? s_drv->data_ready() : false; }

bl_status_t transport_putc(uint8_t c)
{
    return s_drv ? s_drv->putc(c) : BL_ERR;
}

bl_status_t transport_read(uint8_t *out, uint32_t timeout_ms)
{
    /* Coarse busy-loop timeout (no timebase in the bootloader yet). */
    volatile uint32_t budget = timeout_ms * 4000u + 1u;
    while (budget--) {
        if (s_drv && s_drv->data_ready()) {
            int c = s_drv->getc();
            if (c >= 0) { *out = (uint8_t)c; return BL_OK; }
        }
    }
    return BL_ERR_TIMEOUT;
}

bl_status_t transport_autoprobe(const transport_candidate_t *cands, size_t n,
                                uint32_t window_ms)
{
    for (size_t i = 0; i < n; i++) {
        const transport_drv_t *d = cands[i].drv;
        if (d && d->probe && d->probe(&cands[i].cfg, window_ms) == BL_OK)
            return transport_select(d, &cands[i].cfg);
    }
    if (n) return transport_select(cands[0].drv, &cands[0].cfg);   /* fallback */
    return BL_ERR_PARAM;
}
