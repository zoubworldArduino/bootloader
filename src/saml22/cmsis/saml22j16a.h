/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file saml22j16a.h
 * \brief ATSAML22J16A device header (Cortex-M0+ low-power, 64 KB flash, 8 KB RAM).
 *        Reuses the SAML21 union register-field headers + the SAML22 base map
 *        (see saml22_common.h). SERCOM0..3, NVMCTRL U2207, PORT U2210, OSC16M.
 */
#ifndef _SAML22J16A_H_
#define _SAML22J16A_H_

#define FLASH_SIZE       _UL_(0x00010000)  /* 64 kB */
#define FLASH_PAGE_SIZE  64
#define HSRAM_SIZE       _UL_(0x00002000)  /* 8 kB  */

#include "saml22_common.h"

#endif /* _SAML22J16A_H_ */
