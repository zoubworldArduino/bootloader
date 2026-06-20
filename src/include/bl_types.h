/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file bl_types.h
 * \brief Common types and status codes shared by all bootloader layers.
 *
 * Layer-agnostic. Included by driver, protocol-library and application code.
 */
#ifndef BL_TYPES_H
#define BL_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/** Uniform status/return code used across every layer. */
typedef enum {
    BL_OK = 0,            /**< Success.                                   */
    BL_ERR,              /**< Generic/unspecified failure.               */
    BL_ERR_TIMEOUT,      /**< Operation timed out (transport/protocol).  */
    BL_ERR_CRC,          /**< Frame or image CRC mismatch.               */
    BL_ERR_RANGE,        /**< Address/length outside the allowed region. */
    BL_ERR_VERIFY,       /**< Read-back/verify mismatch after write.     */
    BL_ERR_PARAM,        /**< Invalid argument.                          */
    BL_ERR_UNSUPPORTED,  /**< Command/feature not supported here.        */
    BL_ERR_BUSY,         /**< Resource busy / would block.               */
} bl_status_t;

/** A flash address in the target's program space. */
typedef uint32_t bl_addr_t;

#endif /* BL_TYPES_H */
