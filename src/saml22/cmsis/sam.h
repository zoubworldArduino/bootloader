/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file sam.h
 * \brief Top-level CMSIS device selector for the ATSAML22 J-package parts.
 */
#ifndef _SAM_
#define _SAM_

#if   defined(__SAML22J18A__) || defined(__ATSAML22J18A__)
  #include "saml22j18a.h"
#elif defined(__SAML22J17A__) || defined(__ATSAML22J17A__)
  #include "saml22j17a.h"
#elif defined(__SAML22J16A__) || defined(__ATSAML22J16A__)
  #include "saml22j16a.h"
#else
  #error Library does not support the specified device
#endif

#endif /* _SAM_ */
