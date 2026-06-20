/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file crc.h
 * \brief CRC helpers (protocol library) — frame and image integrity.
 *
 * Stateless one-shot and incremental variants. CRC-16/CCITT (XMODEM) is used by
 * the XMODEM personality and several frame checks; CRC-32 (IEEE) is used for
 * image verification (\ref bl_image_verify).
 */
#ifndef LIB_CRC_H
#define LIB_CRC_H

#include "bl_types.h"

/* CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF) — a.k.a. XMODEM family. */
uint16_t crc16_ccitt(const uint8_t *data, size_t len);
uint16_t crc16_ccitt_update(uint16_t crc, uint8_t byte);   /**< init 0xFFFF */

/* CRC-32/IEEE (poly 0xEDB88320 reflected, init 0xFFFFFFFF, final XOR). */
uint32_t crc32_ieee(const uint8_t *data, size_t len);
uint32_t crc32_ieee_update(uint32_t crc, uint8_t byte);    /**< seed 0xFFFFFFFF */
uint32_t crc32_ieee_final(uint32_t crc);                   /**< apply final XOR */

#endif /* LIB_CRC_H */
