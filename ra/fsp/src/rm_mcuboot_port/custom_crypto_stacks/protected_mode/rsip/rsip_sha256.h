/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef __BOOTUTIL_CRYPTO_RSIP_SHA256_H_
 #define __BOOTUTIL_CRYPTO_RSIP_SHA256_H_

 #include "r_rsip.h"
 #define BOOTUTIL_CRYPTO_SHA256_BLOCK_SIZE           (64)
 #define BOOTUTIL_CRYPTO_SHA256_DIGEST_SIZE_BYTES    (32)

 #include <stdint.h>
 #include "fsp_common_api.h"

 #ifdef __cplusplus
extern "C" {
 #endif

extern rsip_instance_ctrl_t rsip_ctrl;
extern const rsip_cfg_t     rsip_cfg;

  typedef uint32_t bootutil_sha_context;

static inline void bootutil_sha_init (bootutil_sha_context * ctx)
{
    (void) ctx;
    R_RSIP_SHA_Init(&rsip_ctrl, RSIP_HASH_TYPE_SHA256);
}

static inline void bootutil_sha_drop (bootutil_sha_context * ctx)
{
    (void) ctx;
}

static inline int bootutil_sha_update (bootutil_sha_context * ctx, const void * data, uint32_t data_len)
{
    fsp_err_t fsp_err = FSP_SUCCESS;
    (void) ctx;
    fsp_err = R_RSIP_SHA_Update(&rsip_ctrl, (uint8_t *) data, data_len);
    if (fsp_err != FSP_SUCCESS)
    {
        return -1;
    }

    return 0;
}

static inline int bootutil_sha_finish (bootutil_sha_context * ctx, uint8_t * output)
{
    fsp_err_t fsp_err       = FSP_SUCCESS;

    (void) ctx;
    fsp_err = R_RSIP_SHA_Finish(&rsip_ctrl, output);
    if (fsp_err != FSP_SUCCESS)
    {
        return -1;
    }

    return 0;
}

 #ifdef __cplusplus
}
 #endif

#endif                                 /* __BOOTUTIL_CRYPTO_RSIP_SHA256_H_ */
