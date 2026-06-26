/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file uds.c
 * \brief UDS (ISO 14229) flash-programming server engine: decode a request PDU,
 *        drive the image manager for the download services, and build the
 *        positive/negative response PDU. Layer B, MCU-agnostic, no malloc.
 */
#include "uds.h"

void uds_init(uds_t *u, bl_image_t *img)
{
    u->img = img;
    u->unlocked = false;
    u->seed_sent = false;
    u->downloading = false;
    u->block_seq = 0;
    u->reset_req = false;
    for (int i = 0; i < (int)UDS_RESP_MAX; i++) u->resp[i] = 0;
}

bool uds_complete(const uds_t *u) { return u->reset_req; }

/* Build a negative response: 0x7F + SID + NRC. */
static uint16_t neg(uds_t *u, uint8_t sid, uint8_t nrc, const uint8_t **resp)
{
    u->resp[0] = UDS_NEG_RESP;
    u->resp[1] = sid;
    u->resp[2] = nrc;
    *resp = u->resp;
    return 3;
}

/* --- 0x10 DiagnosticSessionControl ---------------------------------------- */
static uint16_t svc_session(uds_t *u, const uint8_t *req, uint16_t len,
                            const uint8_t **resp)
{
    if (len < 2) return neg(u, UDS_SID_SESSION, UDS_NRC_LEN_FORMAT, resp);
    uint8_t sub = req[1];
    if (sub != UDS_SESSION_DEFAULT && sub != UDS_SESSION_PROGRAM &&
        sub != UDS_SESSION_EXTENDED)
        return neg(u, UDS_SID_SESSION, UDS_NRC_SUBFUNC_NS, resp);
    /* Positive: echo sub + P2server_max / P2*server_max timing (ms / 10ms). */
    u->resp[0] = UDS_SID_SESSION + UDS_POSITIVE;   /* 0x50 */
    u->resp[1] = sub;
    u->resp[2] = 0x00; u->resp[3] = 0x32;          /* P2server_max  = 50 ms     */
    u->resp[4] = 0x01; u->resp[5] = 0xF4;          /* P2*server_max = 5000/10ms */
    *resp = u->resp;
    return 6;
}

/* --- 0x11 ECUReset -------------------------------------------------------- */
static uint16_t svc_ecu_reset(uds_t *u, const uint8_t *req, uint16_t len,
                              const uint8_t **resp)
{
    if (len < 2) return neg(u, UDS_SID_ECU_RESET, UDS_NRC_LEN_FORMAT, resp);
    if (req[1] != UDS_RESET_HARD)
        return neg(u, UDS_SID_ECU_RESET, UDS_NRC_SUBFUNC_NS, resp);
    u->reset_req = true;                            /* app will jump on complete */
    u->resp[0] = UDS_SID_ECU_RESET + UDS_POSITIVE; /* 0x51 */
    u->resp[1] = UDS_RESET_HARD;
    *resp = u->resp;
    return 2;
}

/* --- 0x3E TesterPresent --------------------------------------------------- */
static uint16_t svc_tester_present(uds_t *u, const uint8_t *req, uint16_t len,
                                   const uint8_t **resp)
{
    if (len < 2) return neg(u, UDS_SID_TESTER_PRESENT, UDS_NRC_LEN_FORMAT, resp);
    if (req[1] != 0x00)
        return neg(u, UDS_SID_TESTER_PRESENT, UDS_NRC_SUBFUNC_NS, resp);
    u->resp[0] = UDS_SID_TESTER_PRESENT + UDS_POSITIVE;  /* 0x7E */
    u->resp[1] = 0x00;
    *resp = u->resp;
    return 2;
}

/* --- 0x27 SecurityAccess -------------------------------------------------- */
/* Trivial algorithm (documented, not secure): a fixed seed is returned and the
 * tester must reply with key = seed XOR 0xFFFFFFFF (one's complement). */
static uint16_t svc_security(uds_t *u, const uint8_t *req, uint16_t len,
                             const uint8_t **resp)
{
    if (len < 2) return neg(u, UDS_SID_SECURITY, UDS_NRC_LEN_FORMAT, resp);
    uint8_t sub = req[1];
    if (sub == UDS_SEC_REQUEST_SEED) {
        u->seed_sent = true;
        u->resp[0] = UDS_SID_SECURITY + UDS_POSITIVE;  /* 0x67 */
        u->resp[1] = sub;
        u->resp[2] = (uint8_t)(UDS_SECURITY_SEED >> 24);
        u->resp[3] = (uint8_t)(UDS_SECURITY_SEED >> 16);
        u->resp[4] = (uint8_t)(UDS_SECURITY_SEED >> 8);
        u->resp[5] = (uint8_t)(UDS_SECURITY_SEED);
        *resp = u->resp;
        return 6;
    }
    if (sub == UDS_SEC_SEND_KEY) {
        if (!u->seed_sent)
            return neg(u, UDS_SID_SECURITY, UDS_NRC_SEQUENCE, resp);
        if (len < 6) return neg(u, UDS_SID_SECURITY, UDS_NRC_LEN_FORMAT, resp);
        uint32_t key = ((uint32_t)req[2] << 24) | ((uint32_t)req[3] << 16) |
                       ((uint32_t)req[4] << 8)  | (uint32_t)req[5];
        if (key != UDS_SECURITY_KEY)
            return neg(u, UDS_SID_SECURITY, UDS_NRC_INVALID_KEY, resp);
        u->unlocked = true;
        u->seed_sent = false;
        u->resp[0] = UDS_SID_SECURITY + UDS_POSITIVE;  /* 0x67 */
        u->resp[1] = sub;
        *resp = u->resp;
        return 2;
    }
    return neg(u, UDS_SID_SECURITY, UDS_NRC_SUBFUNC_NS, resp);
}

/* --- 0x34 RequestDownload ------------------------------------------------- */
static uint16_t svc_request_download(uds_t *u, const uint8_t *req, uint16_t len,
                                     const uint8_t **resp)
{
    if (UDS_REQUIRE_SECURITY && !u->unlocked)
        return neg(u, UDS_SID_REQ_DOWNLOAD, UDS_NRC_SECURITY, resp);
    if (len < 4) return neg(u, UDS_SID_REQ_DOWNLOAD, UDS_NRC_LEN_FORMAT, resp);

    uint8_t dfi   = req[1];                    /* dataFormatIdentifier          */
    uint8_t alfid = req[2];                    /* addressAndLengthFormatId      */
    uint8_t addr_len = (uint8_t)(alfid & 0x0F);
    uint8_t size_len = (uint8_t)((alfid >> 4) & 0x0F);

    if (dfi != 0x00)                            /* no compression/encryption    */
        return neg(u, UDS_SID_REQ_DOWNLOAD, UDS_NRC_OUT_OF_RANGE, resp);
    if (addr_len == 0 || addr_len > 4 || size_len == 0 || size_len > 4)
        return neg(u, UDS_SID_REQ_DOWNLOAD, UDS_NRC_OUT_OF_RANGE, resp);
    if (len < (uint16_t)(3 + addr_len + size_len))
        return neg(u, UDS_SID_REQ_DOWNLOAD, UDS_NRC_LEN_FORMAT, resp);

    uint32_t addr = 0;
    for (uint8_t i = 0; i < addr_len; i++) addr = (addr << 8) | req[3 + i];
    /* memorySize is decoded for protocol completeness but the image manager
     * tracks the written range itself, so we do not need to retain it here. */

    /* Interpret addresses below the app region as offsets from app_base. */
    const hal_memmap_t *mm = hal_memmap();
    uint32_t target = (addr < mm->app_base) ? (mm->app_base + addr) : addr;
    if (bl_image_seek(u->img, target) != BL_OK)
        return neg(u, UDS_SID_REQ_DOWNLOAD, UDS_NRC_OUT_OF_RANGE, resp);

    u->downloading = true;
    u->block_seq = 1;                           /* first TransferData = 0x01    */

    /* Positive: lengthFormatIdentifier (high nibble = byte count) + maxBlock. */
    u->resp[0] = UDS_SID_REQ_DOWNLOAD + UDS_POSITIVE;   /* 0x74 */
    u->resp[1] = 0x20;                                  /* 2 length bytes follow */
    u->resp[2] = (uint8_t)(UDS_MAX_BLOCK_LEN >> 8);
    u->resp[3] = (uint8_t)(UDS_MAX_BLOCK_LEN);
    *resp = u->resp;
    return 4;
}

/* --- 0x36 TransferData ---------------------------------------------------- */
static uint16_t svc_transfer_data(uds_t *u, const uint8_t *req, uint16_t len,
                                  const uint8_t **resp)
{
    if (!u->downloading)
        return neg(u, UDS_SID_TRANSFER_DATA, UDS_NRC_SEQUENCE, resp);
    if (len < 2) return neg(u, UDS_SID_TRANSFER_DATA, UDS_NRC_LEN_FORMAT, resp);

    uint8_t bsc = req[1];
    uint8_t prev = (uint8_t)(u->block_seq - 1);
    if (bsc == prev) {                          /* retransmission: re-ack only  */
        u->resp[0] = UDS_SID_TRANSFER_DATA + UDS_POSITIVE;  /* 0x76 */
        u->resp[1] = bsc;
        *resp = u->resp;
        return 2;
    }
    if (bsc != u->block_seq)
        return neg(u, UDS_SID_TRANSFER_DATA, UDS_NRC_SEQUENCE, resp);

    uint16_t dlen = (uint16_t)(len - 2);
    if (dlen && bl_image_write(u->img, &req[2], dlen) != BL_OK)
        return neg(u, UDS_SID_TRANSFER_DATA, UDS_NRC_PROG_FAILURE, resp);

    u->block_seq++;                             /* 0xFF → 0x00 wrap is fine     */
    u->resp[0] = UDS_SID_TRANSFER_DATA + UDS_POSITIVE;      /* 0x76 */
    u->resp[1] = bsc;
    *resp = u->resp;
    return 2;
}

/* --- 0x37 RequestTransferExit --------------------------------------------- */
static uint16_t svc_transfer_exit(uds_t *u, const uint8_t *req, uint16_t len,
                                  const uint8_t **resp)
{
    (void)req; (void)len;
    if (!u->downloading)
        return neg(u, UDS_SID_REQ_XFER_EXIT, UDS_NRC_SEQUENCE, resp);
    if (bl_image_end(u->img) != BL_OK)
        return neg(u, UDS_SID_REQ_XFER_EXIT, UDS_NRC_PROG_FAILURE, resp);
    u->downloading = false;
    u->resp[0] = UDS_SID_REQ_XFER_EXIT + UDS_POSITIVE;      /* 0x77 */
    *resp = u->resp;
    return 1;
}

uint16_t uds_process(uds_t *u, const uint8_t *req, uint16_t req_len,
                     const uint8_t **resp)
{
    if (req_len < 1) return neg(u, 0x00, UDS_NRC_LEN_FORMAT, resp);

    switch (req[0]) {
    case UDS_SID_SESSION:        return svc_session(u, req, req_len, resp);
    case UDS_SID_ECU_RESET:      return svc_ecu_reset(u, req, req_len, resp);
    case UDS_SID_SECURITY:       return svc_security(u, req, req_len, resp);
    case UDS_SID_REQ_DOWNLOAD:   return svc_request_download(u, req, req_len, resp);
    case UDS_SID_TRANSFER_DATA:  return svc_transfer_data(u, req, req_len, resp);
    case UDS_SID_REQ_XFER_EXIT:  return svc_transfer_exit(u, req, req_len, resp);
    case UDS_SID_TESTER_PRESENT: return svc_tester_present(u, req, req_len, resp);
    default:                     return neg(u, req[0], UDS_NRC_SERVICE_NS, resp);
    }
}
