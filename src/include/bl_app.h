/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file bl_app.h
 * \brief Application layer (C) — bootloader personality contract.
 *
 * A personality (src/app/<name>/) implements one host-visible behavior/protocol
 * (arduino, stk600, samba, dfu, uf2, hid, ...). Exactly one is selected per build
 * by config (BL_APP_*); the design allows several compiled-in with runtime
 * selection later. Each personality drives the protocol layer (B) and the driver
 * layer (A); it owns handshake, command semantics, timeouts and jump policy.
 */
#ifndef BL_APP_H
#define BL_APP_H

#include "bl_types.h"

/** A selectable bootloader application (personality). */
typedef struct {
    const char *name;          /**< "arduino", "stk600", "samba", ...       */
    void (*begin)(void);       /**< One-time setup for this personality.    */
    void (*run)(void);        /**< Main loop: serve the host until jump.   */
} bl_app_t;

/** \return The personality selected for this build (from config). */
const bl_app_t *bl_app_selected(void);

/**
 * Top-level bootloader entry, called from the CPU startup once the driver layer
 * is up: evaluates the trigger, then either jumps to the app or runs the
 * selected personality.
 */
void bl_main(void);

#endif /* BL_APP_H */
