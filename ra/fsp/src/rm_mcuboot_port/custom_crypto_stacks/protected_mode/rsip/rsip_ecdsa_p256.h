/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef __BOOTUTIL_CRYPTO_RSIP_ECDSA_P256_H_
 #define __BOOTUTIL_CRYPTO_RSIP_ECDSA_P256_H_

 #include "rsip_sha256.h"
 #include "r_rsip.h"

 #define BOOTUTIL_CRYPTO_ECDSA_P256_SIGNATURE_SIZE_BYTES         (64U)

 #define MCUBOOT_CHECK_32BIT_UNALIGNED(x)    (0 != (x & 0x03))


 #ifdef __cplusplus
extern "C" {
 #endif

typedef uintptr_t bootutil_ecdsa_context;

static inline void bootutil_ecdsa_init (bootutil_ecdsa_context * ctx)
{
    (void) ctx;
}

static inline void bootutil_ecdsa_drop (bootutil_ecdsa_context * ctx)
{
    (void) ctx;
}

 #ifdef __cplusplus
}
 #endif
#endif                                 /* __BOOTUTIL_CRYPTO_RSIP_ECDSA_P256_H_ */
