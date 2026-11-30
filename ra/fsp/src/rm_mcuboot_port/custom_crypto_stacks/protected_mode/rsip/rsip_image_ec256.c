/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Copyright (c) 2016-2019 JUUL Labs
 * Copyright (c) 2017 Linaro LTD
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

#include <string.h>

#include "mcuboot_config/mcuboot_config.h"
#include "rsip_keys.h"

#ifdef MCUBOOT_SIGN_EC256

 #if defined MCUBOOT_USE_USER_DEFINED_CRYPTO_STACK
  #include "mbedtls/build_info.h"
  #include "bootutil/sign_key.h"

  #include "mbedtls/asn1.h"
  #include "bootutil/crypto/ecdsa.h"
  #include "bootutil_priv.h"
  #include "rsip_ecdsa_p256.h"


/** Aligned buffers to be used if the input data is unaligned since the RSIP procedures require 32 bit aligned buffers. */
static uint32_t aligned_sig[BOOTUTIL_CRYPTO_ECDSA_P256_SIGNATURE_SIZE_BYTES/4] = {0};
static uint32_t aligned_hash[BOOTUTIL_CRYPTO_SHA256_DIGEST_SIZE_BYTES/4] = {0};

/* Verifies hash/sig directly against the RSIP-wrapped public key installed by SKMT/RFP
 * (bootutil_keys_wrapped[]). The public key is never read in plaintext form and never leaves
 * the RSIP engine: R_RSIP_ECDSA_Verify() consumes the wrapped blob as an opaque handle. */
static int bootutil_ecdsa_verify (bootutil_ecdsa_context * ctx,
                                              const uint8_t               * hash,
                                              const uint8_t               * sig,
                                              uint8_t                        key_id)
{
    (void) ctx;
    fsp_err_t fsp_err;
    uint8_t * p_hash = (uint8_t *) hash;
    uint8_t * p_sig = (uint8_t *) sig;
    rsip_wrapped_key_t wrapped_public_key =
    {
        .type    = RSIP_KEY_TYPE_ECC_SECP256R1_PUBLIC,
        .p_value = (void *) bootutil_keys_wrapped[key_id].key,
    };

    if (MCUBOOT_CHECK_32BIT_UNALIGNED((uint32_t) hash))
    {
        memcpy(aligned_hash, hash, BOOTUTIL_CRYPTO_SHA256_DIGEST_SIZE_BYTES);
        p_hash = (uint8_t *) aligned_hash;
    }
    if (MCUBOOT_CHECK_32BIT_UNALIGNED((uint32_t) sig))
    {
        memcpy(aligned_sig, sig, BOOTUTIL_CRYPTO_ECDSA_P256_SIGNATURE_SIZE_BYTES);
        p_sig = (uint8_t *) aligned_sig;
    }

    fsp_err = R_RSIP_ECDSA_Verify(&rsip_ctrl, &wrapped_public_key, p_hash, p_sig);

    if (fsp_err != FSP_SUCCESS)
    {
        return -1;
    }

    return 0;
}

/*
 * cp points to ASN1 string containing an integer.
 * Verify the tag, and that the length is 32 bytes.
 */
static int
bootutil_read_bigint(uint8_t i[NUM_ECC_BYTES], uint8_t **cp, uint8_t *end)
{
    size_t len;

    if (mbedtls_asn1_get_tag(cp, end, &len, MBEDTLS_ASN1_INTEGER)) {
        return -3;
    }

    if (len >= NUM_ECC_BYTES) {
        memcpy(i, *cp + len - NUM_ECC_BYTES, NUM_ECC_BYTES);
    } else {
        memset(i, 0, NUM_ECC_BYTES - len);
        memcpy(i + NUM_ECC_BYTES - len, *cp, len);
    }
    *cp += len;
    return 0;
}

/*
 * Read in signature. Signature has r and s encoded as integers.
 */
static int
bootutil_decode_sig(uint8_t signature[NUM_ECC_BYTES * 2], uint8_t *cp, uint8_t *end)
{
    int rc;
    size_t len;

    rc = mbedtls_asn1_get_tag(&cp, end, &len,
                              MBEDTLS_ASN1_CONSTRUCTED | MBEDTLS_ASN1_SEQUENCE);
    if (rc) {
        return -1;
    }
    if (cp + len > end) {
        return -2;
    }

    rc = bootutil_read_bigint(signature, &cp, end);
    if (rc) {
        return -3;
    }
    rc = bootutil_read_bigint(signature + NUM_ECC_BYTES, &cp, end);
    if (rc) {
        return -4;
    }
    return 0;
}

int
bootutil_verify_sig(uint8_t *hash, uint32_t hlen, uint8_t *sig, size_t slen,
  uint8_t key_id)
{
    int rc;
    bootutil_ecdsa_context ctx;

    uint8_t signature[2 * NUM_ECC_BYTES];

    rc = bootutil_decode_sig(signature, sig, sig + slen);
    if (rc) {
        return -1;
    }

    /*
     * This is simplified, as the hash length is also 32 bytes.
     */
    if (hlen != NUM_ECC_BYTES) {
        return -1;
    }

    /* key_id selects the wrapped key in bootutil_keys_wrapped[] directly. No plaintext key
     * (bootutil_keys[]) is read or compared here - see MCUBOOT_BYPASS_KEY_MATCH in
     * mcuboot_config.h, which keeps bootutil_find_key() from touching plaintext key data too. */
    bootutil_ecdsa_init(&ctx);
    rc = bootutil_ecdsa_verify(&ctx, hash, signature, key_id);
    bootutil_ecdsa_drop(&ctx);

    return rc;
}

 #endif /* MCUBOOT_USE_USER_DEFINED_CRYPTO_STACK */
#endif /* MCUBOOT_SIGN_EC256 */
