/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file mcu.h
 * \brief Device-header selector. The build passes the part define and the device
 *        CMSIS include path (config/targets/<name>.mk); drivers include this, never
 *        a part-specific header, so an IP-version driver compiles unchanged across
 *        every CPU carrying that IP version (e.g. SAMD20/SAMD21 share SERCOM U2201).
 */
#ifndef MCU_H
#define MCU_H

#if   defined(__SAMD20J18__)
#  include "samd20j18.h"
#elif defined(__SAMD21G18A__)
#  include "samd21g18a.h"
#else
#  error "mcu.h: no part defined (e.g. -D__SAMD20J18__ or -D__SAMD21G18A__)"
#endif

#endif /* MCU_H */
