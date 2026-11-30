/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Copyright (c) 2017-2018 Linaro LTD
 * Copyright (c) 2017-2019 JUUL Labs
 * Copyright (c) 2020 Arm Limited
 *
 * Original license:
 *
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements.  See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership.  The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License.  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

/*
 * RSIP RSA-PSS signature verification for MCUboot
 * Ported from SCE9 implementation
 */

#include <string.h>

#include "mcuboot_config/mcuboot_config.h"

#include "rsip_keys.h"
#ifdef MCUBOOT_SIGN_RSA
 #if defined MCUBOOT_USE_USER_DEFINED_CRYPTO_STACK
  #include "bootutil/sign_key.h"
  #include "bootutil/crypto/sha.h"
  #include "bootutil_priv.h"
  #include "bootutil/fault_injection_hardening.h"

  #if (MCUBOOT_SIGN_RSA_LEN == 2048)
   #define RSIP_RSA_KEY_TYPE              RSIP_KEY_TYPE_RSA_2048_PUBLIC
   #define RSIP_RSA_N_SIZE                RSIP_PRV_BYTE_SIZE_RSA_2048_N
  #elif (MCUBOOT_SIGN_RSA_LEN == 3072)
   #define RSIP_RSA_KEY_TYPE              RSIP_KEY_TYPE_RSA_3072_PUBLIC
   #define RSIP_RSA_N_SIZE                RSIP_PRV_BYTE_SIZE_RSA_3072_N
  #else
   #error "Unsupported RSA key length for RSIP"
  #endif

/*
 * Constants for this particular constrained implementation of
 * RSA-PSS.  In particular, we support RSA 2048/3072, with a SHA256 hash,
 * and a 32-byte salt.  A signature with different parameters will be
 * rejected as invalid.
 */


/* The size of the hash function.  For SHA256, this is 32 bytes. */
  #define PSS_HLEN                       32

/* Size of the salt, should be fixed. */
  #define PSS_SLEN                       32

/*
 * Validate an RSA signature, using RSA-PSS, as described in PKCS #1
 * v2.2, section 9.1.2, with many parameters required to have fixed
 * values.
 */
static fih_int
rsip_bootutil_cmp_rsasig (uint8_t * pub_key, uint8_t * hash, uint32_t hlen,
                          uint8_t * sig)
{
    bootutil_sha_context ctx;
    int                  rc = 0;
    fih_int              fih_rc = FIH_FAILURE;
    fsp_err_t            fsp_err;

    if (hlen != PSS_HLEN)
    {
        rc = -1;
        goto out;
    }

    /* Setup wrapped key structure for RSA-PSS verification */
    rsip_wrapped_key_t wrapped_public_key;
    wrapped_public_key.type    = RSIP_RSA_KEY_TYPE;
    wrapped_public_key.p_value = pub_key;

    /* Use RSIP to perform RSA-PSS signature verification
     * RSIP will handle the complete RSA-PSS verification process
     */
    fsp_err = g_rsip_on_rsip.rsassaPssVerify(&rsip_ctrl,
                                             &wrapped_public_key,
                                             RSIP_HASH_TYPE_SHA256,
                                             RSIP_MGF_TYPE_MGF1_SHA256,
                                             PSS_SLEN,
                                             hash,
                                             sig);

    if (FSP_SUCCESS != fsp_err)
    {
        rc = -1;
    }

    fih_rc = FIH_SUCCESS;

out:
    if (rc)
    {
        fih_rc = fih_int_encode(rc);
    }

    FIH_RET(fih_rc);
}

fih_int
bootutil_verify_sig (uint8_t * hash, uint32_t hlen, uint8_t * sig, size_t slen,
                     uint8_t key_id)
{
    fih_int fih_rc = FIH_FAILURE;
    uint8_t * pubkey;

    if (slen != RM_MCUBOOT_PORT_BITS_TO_BYTES(MCUBOOT_SIGN_RSA_LEN))
    {
        goto out;
    }

    pubkey = (uint8_t *) bootutil_keys_wrapped[key_id].key;
    FIH_CALL(rsip_bootutil_cmp_rsasig, fih_rc, pubkey, hash, hlen, sig);

out:
    FIH_RET(fih_rc);
}

 #endif                                /* MCUBOOT_USE_USER_DEFINED_CRYPTO_STACK */
#endif                                 /* MCUBOOT_SIGN_RSA */