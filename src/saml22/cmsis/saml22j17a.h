/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file saml22j17a.h
 * \brief ATSAML22J17A device header (Cortex-M0+ low-power, 128 KB flash, 16 KB RAM).
 *        Reuses the SAML21 union register-field headers + the SAML22 base map
 *        (see saml22_common.h). SERCOM0..3, NVMCTRL U2207, PORT U2210, OSC16M.
 */
#ifndef _SAML22J17A_H_
#define _SAML22J17A_H_

#define FLASH_SIZE       _UL_(0x00020000)  /* 128 kB */
#define FLASH_PAGE_SIZE  64
#define HSRAM_SIZE       _UL_(0x00004000)  /* 16 kB  */

#include "saml22_common.h"

#endif /* _SAML22J17A_H_ */
