/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file mcuboot.h
 * \brief MCUboot image verification (protocol library) — verified boot.
 *
 * Unlike the other personalities, MCUboot is not a reception protocol: it is a
 * signed/hashed image *format* plus a boot decision. This library validates the
 * MCUboot image already present in the application slot — header magic, then the
 * SHA-256 integrity TLV recomputed over the image — and reports whether it may
 * be booted, along with the application entry address.
 *
 * Scope: integrity only (IMAGE_TLV_SHA256). Asymmetric signature TLVs
 * (RSA/ECDSA/ED25519) are *not* verified here; this proves the image is intact,
 * not that it came from a trusted signer.
 */
#ifndef LIB_MCUBOOT_H
#define LIB_MCUBOOT_H

#include "bl_types.h"

/* MCUboot on-flash format constants (little-endian image, see bootutil/image.h). */
#define MCUBOOT_IMAGE_MAGIC       0x96f3b83du /**< struct image_header.ih_magic    */
#define MCUBOOT_HEADER_SIZE       32u         /**< sizeof(struct image_header)     */
#define MCUBOOT_TLV_INFO_MAGIC    0x6907u     /**< struct image_tlv_info.it_magic  */
#define MCUBOOT_TLV_SHA256        0x10u       /**< IMAGE_TLV_SHA256 type           */
#define MCUBOOT_SHA256_LEN        32u         /**< SHA-256 digest length (bytes)   */

/** Image version, mirrors struct image_version (ih_ver). */
typedef struct {
    uint8_t  major;
    uint8_t  minor;
    uint16_t revision;
    uint32_t build_num;
} mcuboot_version_t;

/**
 * Verify the MCUboot image located at \p base (slot of \p slot_len bytes).
 *
 * Steps: (a) read and validate the 32-byte header magic; (b) locate the trailer
 * TLV area and its IMAGE_TLV_SHA256 entry; (c) recompute SHA-256 over
 * header || image (|| protected TLVs) by streaming flash through hal_flash_read,
 * and compare with the TLV digest.
 *
 * \param base      Slot base address in flash (e.g. hal_memmap()->app_base).
 * \param slot_len  Slot length in bytes (upper bound for all offsets).
 * \param entry     If non-NULL, receives the app entry address (base + hdr_size).
 * \param ver       If non-NULL, receives the image version from the header.
 * \return BL_OK if the image is present and its SHA-256 matches, else BL_ERR
 *         (bad magic, missing/short SHA TLV, out-of-range offsets, or mismatch).
 */
bl_status_t mcuboot_verify(bl_addr_t base, uint32_t slot_len,
                           bl_addr_t *entry, mcuboot_version_t *ver);

#endif /* LIB_MCUBOOT_H */
