/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file crc.c
 * \brief CRC-16/CCITT and CRC-32/IEEE, bit-serial (small, no tables).
 */
#include "crc.h"

uint16_t crc16_ccitt_update(uint16_t crc, uint8_t byte)
{
    crc ^= (uint16_t)byte << 8;
    for (int i = 0; i < 8; i++)
        crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    return crc;
}

uint16_t crc16_ccitt(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFF;
    while (len--) crc = crc16_ccitt_update(crc, *data++);
    return crc;
}

uint32_t crc32_ieee_update(uint32_t crc, uint8_t byte)
{
    crc ^= byte;
    for (int i = 0; i < 8; i++)
        crc = (crc & 1u) ? (crc >> 1) ^ 0xEDB88320u : (crc >> 1);
    return crc;
}

uint32_t crc32_ieee_final(uint32_t crc) { return crc ^ 0xFFFFFFFFu; }

uint32_t crc32_ieee(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    while (len--) crc = crc32_ieee_update(crc, *data++);
    return crc32_ieee_final(crc);
}
