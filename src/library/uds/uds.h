/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file uds.h
 * \brief UDS (ISO 14229) flash-programming server, PDU-in / PDU-out (layer B).
 *
 * Implements the server side of the diagnostic services a flash bootloader needs.
 * It is transport-agnostic: it consumes one complete UDS request PDU and produces
 * one response PDU. The personality (src/app/uds) reassembles/segments those PDUs
 * over CAN with the ISO-TP library and owns the jump policy. Programming goes
 * through the image manager (bl_protocol.h) only — never raw flash. No malloc.
 *
 * Supported services (request SID → positive response SID):
 *  - 0x10 DiagnosticSessionControl (default/programming/extended) → 0x50
 *  - 0x11 ECUReset (hardReset 0x01)                               → 0x51 (then jump)
 *  - 0x27 SecurityAccess (requestSeed 0x01 / sendKey 0x02)        → 0x67
 *  - 0x34 RequestDownload                                         → 0x74
 *  - 0x36 TransferData (blockSequenceCounter + data)              → 0x76
 *  - 0x37 RequestTransferExit                                     → 0x77
 *  - 0x3E TesterPresent (0x00)                                    → 0x7E
 * Anything else, or a malformed/out-of-sequence request, yields a negative
 * response 0x7F + SID + NRC.
 */
#ifndef LIB_UDS_H
#define LIB_UDS_H

#include "bl_types.h"
#include "bl_protocol.h"

/* --- Service identifiers (request SIDs). Positive response = SID + 0x40. ---- */
#define UDS_SID_SESSION        0x10u
#define UDS_SID_ECU_RESET      0x11u
#define UDS_SID_SECURITY       0x27u
#define UDS_SID_REQ_DOWNLOAD   0x34u
#define UDS_SID_TRANSFER_DATA  0x36u
#define UDS_SID_REQ_XFER_EXIT  0x37u
#define UDS_SID_TESTER_PRESENT 0x3Eu
#define UDS_POSITIVE           0x40u    /**< added to the SID for a positive resp */
#define UDS_NEG_RESP           0x7Fu    /**< negative-response service id          */

/* --- Negative response codes (NRC). --------------------------------------- */
#define UDS_NRC_GENERAL_REJECT 0x10u    /**< generalReject                        */
#define UDS_NRC_SERVICE_NS     0x11u    /**< serviceNotSupported                  */
#define UDS_NRC_SUBFUNC_NS     0x12u    /**< subFunctionNotSupported              */
#define UDS_NRC_LEN_FORMAT     0x13u    /**< incorrectMessageLength/InvalidFormat */
#define UDS_NRC_CONDITIONS     0x22u    /**< conditionsNotCorrect                 */
#define UDS_NRC_SEQUENCE       0x24u    /**< requestSequenceError                 */
#define UDS_NRC_OUT_OF_RANGE   0x31u    /**< requestOutOfRange                    */
#define UDS_NRC_SECURITY       0x33u    /**< securityAccessDenied                 */
#define UDS_NRC_INVALID_KEY    0x35u    /**< invalidKey                           */
#define UDS_NRC_PROG_FAILURE   0x72u    /**< generalProgrammingFailure            */

/* --- Sub-functions used by the supported services. ------------------------- */
#define UDS_SESSION_DEFAULT    0x01u
#define UDS_SESSION_PROGRAM    0x02u
#define UDS_SESSION_EXTENDED   0x03u
#define UDS_RESET_HARD         0x01u
#define UDS_SEC_REQUEST_SEED   0x01u
#define UDS_SEC_SEND_KEY       0x02u

/** Fixed SecurityAccess seed and the trivial expected key (key = seed XOR ~0). */
#ifndef UDS_SECURITY_SEED
#define UDS_SECURITY_SEED      0x11223344u
#endif
#define UDS_SECURITY_KEY       (UDS_SECURITY_SEED ^ 0xFFFFFFFFu)

/**
 * Require a successful SecurityAccess unlock before RequestDownload is accepted.
 * Build with -DUDS_REQUIRE_SECURITY=1 to enforce it (NRC 0x33 when locked).
 */
#ifndef UDS_REQUIRE_SECURITY
#define UDS_REQUIRE_SECURITY   0
#endif

/** Largest TransferData block we advertise (maxNumberOfBlockLength, 2 bytes). */
#ifndef UDS_MAX_BLOCK_LEN
#define UDS_MAX_BLOCK_LEN      0x0100u
#endif

/** Max response PDU we ever build (positive responses are tiny). */
#define UDS_RESP_MAX           8u

/** UDS programming-server context. */
typedef struct {
    bl_image_t *img;           /**< Image-manager session (flash sink).        */
    bool        unlocked;      /**< SecurityAccess granted.                    */
    bool        seed_sent;     /**< requestSeed issued, awaiting sendKey.      */
    bool        downloading;   /**< Between RequestDownload and TransferExit.  */
    uint8_t     block_seq;     /**< Next expected blockSequenceCounter.        */
    bool        reset_req;     /**< ECUReset accepted → personality must jump. */
    uint8_t     resp[UDS_RESP_MAX];  /**< Response PDU staging buffer.         */
} uds_t;

/** Bind the server to an image session and reset its state. */
void uds_init(uds_t *u, bl_image_t *img);

/**
 * Process one complete request PDU and build the response PDU.
 * \param req     request bytes (SID first).
 * \param req_len request length (>=1).
 * \param resp    receives a pointer into the server's response buffer.
 * \return response length in bytes (always >= 1: positive or negative response).
 */
uint16_t uds_process(uds_t *u, const uint8_t *req, uint16_t req_len,
                     const uint8_t **resp);

/** \return true once an ECUReset was accepted (the app should jump). */
bool uds_complete(const uds_t *u);

#endif /* LIB_UDS_H */
