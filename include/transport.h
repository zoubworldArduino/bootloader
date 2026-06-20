/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file transport.h
 * \brief Transport Abstraction Layer (TAL) — byte-stream comm contract (layer A).
 *
 * Every physical transport (USART, SPI, I2C, CAN, LIN, USB) implements
 * \ref transport_drv_t. The protocol library (layer B) and applications (layer C)
 * exchange bytes through this contract, transport-agnostically. The active
 * transport and its pin mux / peripheral instance are chosen by the per-target
 * config (config/targets/<name>.h).
 */
#ifndef TRANSPORT_H
#define TRANSPORT_H

#include "bl_types.h"

/** Generic transport configuration (interpretation is transport-specific). */
typedef struct {
    uint8_t  instance;   /**< Peripheral instance index (e.g. SERCOM3).     */
    uint8_t  pad0;
    uint16_t pin_rx_tx;  /**< Packed pin mux selector (transport-defined).  */
    uint32_t bitrate;    /**< Baud / bitrate (UART/SPI/I2C/CAN).            */
    uint16_t address;    /**< Node address: I2C target addr / CAN id.       */
    uint16_t flags;      /**< Transport-specific option flags.              */
} transport_cfg_t;

/** Uniform driver contract a transport must provide. */
typedef struct {
    const char *name;                              /**< "usart","can",...   */
    bl_status_t (*init)(const transport_cfg_t *cfg);
    int         (*getc)(void);                     /**< byte, or -1 if none */
    bl_status_t (*putc)(uint8_t c);
    bool        (*data_ready)(void);               /**< rx byte available?  */
    void        (*flush)(void);                    /**< drain tx            */
    /**
     * Optional autoprobe hook (may be NULL). Init the transport on this cfg and
     * listen up to \p window_ms for host activity (break/sync/'C'/address match).
     * \return BL_OK if a host is detected on this transport+pin-mux.
     */
    bl_status_t (*probe)(const transport_cfg_t *cfg, uint32_t window_ms);
} transport_drv_t;

/**
 * One autoprobe candidate: a transport driver bound to a specific pin-mux/config.
 * The per-target config provides an array of these (e.g. USART@PA00/PA01,
 * USART@PB00/PB01, I2C@PAxx ...). Answer to ask.md Q3.
 */
typedef struct {
    const transport_drv_t *drv;
    transport_cfg_t        cfg;
} transport_candidate_t;

/** Bind the active transport for this build (set from config at startup). */
bl_status_t           transport_select(const transport_drv_t *drv,
                                       const transport_cfg_t *cfg);

/**
 * Optional autoprobe (compiled in only when BL_FEATURE_AUTOPROBE): try each
 * candidate in order, calling its probe() within \p window_ms; the first one that
 * detects a host becomes the active transport. Falls back to candidate[0] if none
 * (or to the single configured transport when the feature is off). Answer to Q3.
 * \return BL_OK if a transport was selected (probed or fallback).
 */
bl_status_t           transport_autoprobe(const transport_candidate_t *cands,
                                          size_t n, uint32_t window_ms);
/** \return The currently active transport driver, or NULL. */
const transport_drv_t *transport_active(void);

/* Convenience wrappers over the active transport. */
int         transport_getc(void);
bl_status_t transport_putc(uint8_t c);
bool        transport_data_ready(void);

/** Blocking read with timeout (ms); BL_ERR_TIMEOUT if none. */
bl_status_t transport_read(uint8_t *out, uint32_t timeout_ms);

#endif /* TRANSPORT_H */
