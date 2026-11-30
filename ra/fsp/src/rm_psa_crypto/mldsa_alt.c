/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/
#include "common.h"

#if defined(MBEDTLS_ML_DSA_C)

#include "mbedtls/mldsa.h"
#include "mbedtls/threading.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/error.h"
#include "mbedtls/oid.h"
#include "mbedtls/platform.h"
#include "r_pqc_api.h"
#include "r_sha_api.h"
#include "mbedtls/shake.h"

#define PQC_BUF_BYTESIZE    (PQC_BUFSIZE_USECASE_ALL)
#define PQC_SHA_BYTESIZE    (232U)
#define PSA_TO_PQC_RET(status) ((PSA_SUCCESS == (status)) ? PQC_RET_OK : PQC_RET_INTERNALERR)

static uint32_t         pqc_buf[PQC_BUF_BYTESIZE / 4];

static st_pqc_hash_t    hash_info_shake128;
static st_pqc_hash_t    hash_info_shake256;

#if defined(MBEDTLS_SHAKE_ALT)

#define PQC_DIGEST_BUF_SIZE    (918U)

typedef struct
{
    mbedtls_shake_context mbedtls_ctx;
    uint8_t             * p_digest_buf;
    size_t                bytes_squeezed;
    bool squeezing;
    bool initted;
} pqc_lib_shake_context_t;

static pqc_lib_shake_context_t ctx_sw_shake128;
static pqc_lib_shake_context_t ctx_sw_shake256;
static uint8_t                 digest_buffer[PQC_DIGEST_BUF_SIZE];

#else

static st_sha_ctx_t     ctx_sw_shake128;
static st_sha_ctx_t     ctx_sw_shake256;
static uint32_t         sha_buf[PQC_SHA_BYTESIZE / 4];
static uint32_t         sha_buf2[PQC_SHA_BYTESIZE / 4];

#endif


#if defined(MBEDTLS_SHAKE_ALT)
static uint32_t shake_accel_init(void * const p_hash_ctx);
static uint32_t shake_accel_update(void * const p_hash_ctx, const uint32_t * const p_data, const uint32_t data_len);
static uint32_t shake_accel_final(void * const p_hash_ctx, uint32_t * const p_md, uint32_t * const p_md_len);
#else
static uint32_t shake_internal_init(void * const p_hash_ctx);
static uint32_t shake_internal_update(void * const p_hash_ctx, const uint32_t * const p_data, const uint32_t data_len);
static uint32_t shake_internal_final(void * const p_hash_ctx, uint32_t * const p_md, uint32_t * const p_md_len);
#endif
static void mldsa_initialize_context(st_pqc_mldsa_ctx_t * ctx, mbedtls_mldsa_bits_t bits);
static int mbedtls_mldsa_generate_key_helper(mbedtls_mldsa_context *ctx, st_pqc_mldsa_ctx_t* pqc_ctx, st_pqc_data_t* seed);
static int mbedtls_mldsa_oid_get(mbedtls_md_type_t md_alg, char *oid_buf, size_t *oid_len);

#if defined(MBEDTLS_SHAKE_ALT)

static uint32_t shake_accel_init (void * const p_hash_ctx)
{
    uint32_t ret = PQC_RET_INTERNALERR;
    pqc_lib_shake_context_t * ctx         = (pqc_lib_shake_context_t *) p_hash_ctx;
    mbedtls_shake_context   * mbedtls_ctx = &ctx->mbedtls_ctx;

    ctx->bytes_squeezed = 0;
    ctx->squeezing      = false;
    ctx->initted      = true;
    ret = PSA_TO_PQC_RET(mbedtls_shake_start(mbedtls_ctx, mbedtls_ctx->shake_type));
    return ret;
}

static uint32_t shake_accel_update (void * const p_hash_ctx,
                                    const uint32_t * const p_data,
                                    const uint32_t data_len)
{
    uint32_t ret = PQC_RET_INTERNALERR;
    pqc_lib_shake_context_t * ctx         = (pqc_lib_shake_context_t *) p_hash_ctx;
    mbedtls_shake_context   * mbedtls_ctx = &ctx->mbedtls_ctx;
    ret = PSA_TO_PQC_RET(mbedtls_shake_update(mbedtls_ctx, (uint8_t *) p_data, (size_t) data_len));
    return ret;
}

static uint32_t shake_accel_final (void * const p_hash_ctx,
                                   uint32_t * const p_md,
                                   uint32_t * const p_md_len)
{
    uint32_t ret = PQC_RET_INTERNALERR;
    size_t requested_digest_len = *p_md_len;
    pqc_lib_shake_context_t * ctx         = (pqc_lib_shake_context_t *) p_hash_ctx;
    mbedtls_shake_context   * mbedtls_ctx = &ctx->mbedtls_ctx;

    // PQC-Lib team mentioned only needing to buffer multiple XOF squeezes for SHAKE128. We could implement the same path for
    // SHAKE256 for simplicity, but keeping them separate saves a large buffer from needing to be reserved for both SHAKE128
    // and SHAK256
    if (mbedtls_ctx->shake_type == MBEDTLS_SHAKE_128)
    {
        // Check if there is enough data for the current request in the buffer
        if ((requested_digest_len + ctx->bytes_squeezed) > PQC_DIGEST_BUF_SIZE)
        {
            return PSA_TO_PQC_RET(PQC_RET_INTERNALERR);
        }

        if (!ctx->p_digest_buf)
        {
            return PSA_TO_PQC_RET(PQC_RET_INTERNALERR);
        }

        // Only want to call the HW procedures the first time this function is called for a given hash operation
        if (!ctx->squeezing)
        {
            // Fill buffer with maximum amount of data that PQC-Lib will ask for
            ret = PSA_TO_PQC_RET(mbedtls_shake_output(mbedtls_ctx, ctx->p_digest_buf, PQC_DIGEST_BUF_SIZE));
            if (ret == PQC_RET_OK)
            {
                ret = PSA_TO_PQC_RET(mbedtls_shake_abort(mbedtls_ctx));
                if (ret == PQC_RET_OK)
                {
                    ctx->squeezing = true;
                }
            }
        }

        // Copy out requested amount from the buffer
        if (ctx->squeezing)
        {
            memcpy(p_md, ctx->p_digest_buf + ctx->bytes_squeezed, requested_digest_len);
            ctx->bytes_squeezed += requested_digest_len;
            ret = PQC_RET_OK;
        }
    }
    else
    {
        if (!ctx->initted)
        {
            return PQC_RET_INTERNALERR;
        }

        ret = PSA_TO_PQC_RET(mbedtls_shake_output(mbedtls_ctx, (uint8_t *) p_md, requested_digest_len));
        if (ret == PQC_RET_OK)
        {
            ret = PSA_TO_PQC_RET(mbedtls_shake_abort(mbedtls_ctx));
        }
    }
    ctx->initted = false;
    return ret;
}

#else

static uint32_t shake_internal_init (void * const p_hash_ctx)
{
    uint32_t ret = PQC_RET_INTERNALERR;
    ret = R_SHA_Sha3Init((st_sha_ctx_t*)p_hash_ctx);
    return ret;
}

static uint32_t shake_internal_update (void * const p_hash_ctx,
                                       const uint32_t * const p_data,
                                       const uint32_t data_len)
{
    uint32_t ret = PQC_RET_INTERNALERR;
    ret = R_SHA_Sha3Update((st_sha_ctx_t*)p_hash_ctx, p_data, data_len);
    return ret;
}

static uint32_t shake_internal_final (void * const p_hash_ctx,
                                      uint32_t * const p_md,
                                      uint32_t * const p_md_len)
{
    uint32_t ret = PQC_RET_INTERNALERR;
    ret = R_SHA_Sha3Final((st_sha_ctx_t*)p_hash_ctx, p_md, p_md_len);
    return ret;
}
#endif /* MBEDTLS_SHAKE_ALT */

static void mldsa_initialize_context(st_pqc_mldsa_ctx_t * ctx, mbedtls_mldsa_bits_t bits)
{
    switch (bits)
    {
        case MBEDTLS_ML_DSA_44:
        {
            ctx->algo_params = PQC_ALGO_MLDSA44;
            break;
        }
        case MBEDTLS_ML_DSA_65:
        {
            ctx->algo_params = PQC_ALGO_MLDSA65;
            break;
        }
        case MBEDTLS_ML_DSA_87:
        {
            ctx->algo_params = PQC_ALGO_MLDSA87;
            break;
        }
        default:
        {
            return;
        }
    }

    ctx->p_buf = pqc_buf;
    /* p_pre_hash_oid needs to explicitly be set to NULL if it is not being used */
    ctx->p_pre_hash_oid = NULL;

    ctx->p_hash_info_shake128    = &hash_info_shake128;
    ctx->p_hash_info_shake256    = &hash_info_shake256;

#if defined(MBEDTLS_SHAKE_ALT)
    ctx_sw_shake128.mbedtls_ctx.shake_type = MBEDTLS_SHAKE_128;
    ctx_sw_shake128.p_digest_buf           = digest_buffer;
    ctx_sw_shake128.bytes_squeezed         = 0;
    ctx_sw_shake128.squeezing              = false;
    ctx_sw_shake128.initted              = false;

    ctx_sw_shake256.mbedtls_ctx.shake_type = MBEDTLS_SHAKE_256;
    ctx_sw_shake256.p_digest_buf           = NULL; // Buffering only needed for SHAKE128
    ctx_sw_shake256.bytes_squeezed         = 0;
    ctx_sw_shake256.squeezing              = false;
    ctx_sw_shake256.initted              = false;

    hash_info_shake128.p_hash_ctx               = &ctx_sw_shake128;
    hash_info_shake128.p_hash_init_api          = shake_accel_init;
    hash_info_shake128.p_hash_update_api        = shake_accel_update;
    hash_info_shake128.p_hash_final_api         = shake_accel_final;

    hash_info_shake256.p_hash_ctx               = &ctx_sw_shake256;
    hash_info_shake256.p_hash_init_api          = shake_accel_init;
    hash_info_shake256.p_hash_update_api        = shake_accel_update;
    hash_info_shake256.p_hash_final_api         = shake_accel_final;
#else
    ctx_sw_shake128.algo_opt            = SHA_ALGO_SHAKE128;
    ctx_sw_shake128.p_buf               = sha_buf;

    ctx_sw_shake256.algo_opt            = SHA_ALGO_SHAKE256;
    ctx_sw_shake256.p_buf               = sha_buf2;

    hash_info_shake128.p_hash_ctx               = &ctx_sw_shake128;
    hash_info_shake128.p_hash_init_api          = shake_internal_init;
    hash_info_shake128.p_hash_update_api        = shake_internal_update;
    hash_info_shake128.p_hash_final_api         = shake_internal_final;

    hash_info_shake256.p_hash_ctx               = &ctx_sw_shake256;
    hash_info_shake256.p_hash_init_api          = shake_internal_init;
    hash_info_shake256.p_hash_update_api        = shake_internal_update;
    hash_info_shake256.p_hash_final_api         = shake_internal_final;
#endif
}

static int mbedtls_mldsa_generate_key_helper(mbedtls_mldsa_context *ctx, st_pqc_mldsa_ctx_t* pqc_ctx, st_pqc_data_t* seed)
{
    pqc_ret_t pqc_ret;
    pqc_ret = R_PQC_MldsaKeyGenInit(pqc_ctx, seed);
    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }

    pqc_ret = R_PQC_MldsaKeyGenOperate(pqc_ctx);
    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }

    pqc_ret = R_PQC_MldsaKeyGenFinal(pqc_ctx, (st_pqc_data_t*)&(ctx->private_key), (st_pqc_data_t*)&(ctx->public_key), (st_pqc_data_t*)&(ctx->seed));

    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }
    return 0;
}

static int mbedtls_mldsa_oid_get(mbedtls_md_type_t md_alg, char *oid_buf, size_t *oid_len)
{
    if (oid_buf == NULL)
    {
        return MBEDTLS_ERR_ERROR_CORRUPTION_DETECTED;
    }

    const char *oid  = NULL;
    if( mbedtls_oid_get_oid_by_md(md_alg, &oid, oid_len) != 0 )
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }
    memcpy(oid_buf, oid, *oid_len);

    return 0;
}

void mbedtls_mldsa_init(mbedtls_mldsa_context * ctx)
{
    if (ctx == NULL) {
        return;
    }

    memset(ctx, 0, sizeof(mbedtls_mldsa_context));
}

int mbedtls_mldsa_export_keypair(mbedtls_mldsa_context * ctx,
                                 uint8_t * key_buffer,
                                 size_t * key_buffer_length)
{
    memcpy(key_buffer, ctx->seed.p_data, ctx->seed.len);
    *key_buffer_length = ctx->seed.len;
    return 0;
}

int mbedtls_mldsa_export_public_key(mbedtls_mldsa_context * ctx,
                                    uint8_t * key_buffer,
                                    size_t * key_buffer_length)
{
    memcpy(key_buffer, ctx->public_key.p_data, ctx->public_key.len);
    *key_buffer_length = ctx->public_key.len;
    return 0;
}

int mbedtls_mldsa_expand_key_pair(mbedtls_mldsa_context *ctx,
                                  mbedtls_mldsa_bits_t bits,
                                  mbedtls_mldsa_data_t *seed,
                                  uint32_t (*f_rng)(uint32_t, uint32_t *))
{
    st_pqc_mldsa_ctx_t pqc_ctx;

    mldsa_initialize_context(&pqc_ctx, bits);
    pqc_ctx.p_drbg_api = f_rng;

    return mbedtls_mldsa_generate_key_helper(ctx, &pqc_ctx, (st_pqc_data_t*)seed);
}

int mbedtls_mldsa_generate_key(mbedtls_mldsa_context * ctx, 
                               mbedtls_mldsa_bits_t bits, 
                               uint32_t (*f_rng)(uint32_t, uint32_t *))
{
    st_pqc_mldsa_ctx_t pqc_ctx;

    mldsa_initialize_context(&pqc_ctx, bits);
    pqc_ctx.p_drbg_api = f_rng;
    
    return mbedtls_mldsa_generate_key_helper(ctx, &pqc_ctx, NULL);
}

int mbedtls_mldsa_sign(mbedtls_mldsa_context * ctx,
                       mbedtls_mldsa_bits_t bits,
                       mbedtls_md_type_t md_alg,
                       mbedtls_mldsa_data_t * hash,
                       mbedtls_mldsa_data_t * signature,
                       uint32_t (*f_rng)(uint32_t, uint32_t *))
{
    pqc_ret_t pqc_ret;
    st_pqc_mldsa_ctx_t pqc_ctx;
    st_pqc_data_t mldsa_ctx_string = {0x00, 0x00};
    st_pqc_data_t mldsa_oid_data = {0x00, 0x00};
    /* Set the first two values of the OID with the DER object type and length */
    char oid_buf[11] BSP_ALIGN_VARIABLE(4) = {0x06, 0x09};

    mldsa_initialize_context(&pqc_ctx, bits);
    pqc_ctx.p_drbg_api = f_rng;
    /* Needed by R_PQC_MldsaSignInit */
    pqc_ctx.is_random_sign = PQC_BOOL_FALSE;
    /* Needed by R_PQC_MldsaSignOperate */
    pqc_ctx.p_mldsa_ctx = &mldsa_ctx_string;

    /* OID for hash algorithm used */
    if (MBEDTLS_MD_NONE != md_alg)
    {
        size_t oid_size  = 0;
        /* This function only returns the raw OID value */
        if (mbedtls_mldsa_oid_get(md_alg, (oid_buf+2), &oid_size) != 0)
        {
            return(MBEDTLS_ERR_ERROR_GENERIC_ERROR);
        }

        mldsa_oid_data.p_data = (uint32_t*)oid_buf;
        mldsa_oid_data.len = oid_size + 2;
        pqc_ctx.p_pre_hash_oid = &mldsa_oid_data;
    }
    else
    {
        /* No hash algorithm specified so R_PQC will hash it for us */
    }
    
    /* Public key used to verify generated signaure in `R_PQC_MldsaSignFinal()` */
    pqc_ctx.pub_key.p_data  = ctx->public_key.p_data;
    pqc_ctx.pub_key.len     = ctx->public_key.len;

    pqc_ret = R_PQC_MldsaSignInit((st_pqc_data_t*)&(ctx->private_key), &pqc_ctx);
    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }

    pqc_ret = R_PQC_MldsaSignOperate((st_pqc_data_t*)hash, &pqc_ctx);
    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }

    pqc_ret = R_PQC_MldsaSignFinal(&pqc_ctx, (st_pqc_data_t*)signature);
    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }
    return 0;
}
                              
int mbedtls_mldsa_verify(mbedtls_mldsa_context * ctx,
                         mbedtls_mldsa_bits_t bits,
                         mbedtls_md_type_t md_alg,
                         mbedtls_mldsa_data_t * signature,
                         mbedtls_mldsa_data_t * msg,
                         uint32_t (*f_rng)(uint32_t, uint32_t *))
{
    pqc_ret_t pqc_ret;
    st_pqc_mldsa_ctx_t pqc_ctx;
    st_pqc_data_t mldsa_ctx_string = {0x00, 0x00};
    st_pqc_data_t mldsa_oid_data = {0x00, 0x00};
    /* Set the first two values of the OID with the DER object type and length */
    char oid_buf[11] BSP_ALIGN_VARIABLE(4) = {0x06, 0x09};

    mldsa_initialize_context(&pqc_ctx, bits);
    pqc_ctx.p_drbg_api = f_rng;
    /* Needed by R_PQC_MldsaVerifyOperate */
    pqc_ctx.p_mldsa_ctx = &mldsa_ctx_string;

    /* OID for hash algorithm used */
    if (MBEDTLS_MD_NONE != md_alg)
    {
        size_t oid_size  = 0;
        /* This function only returns the raw OID value */
        if (mbedtls_mldsa_oid_get(md_alg, (oid_buf+2), &oid_size) != 0)
        {
            return(MBEDTLS_ERR_ERROR_GENERIC_ERROR);
        }

        mldsa_oid_data.p_data = (uint32_t*)oid_buf;
        mldsa_oid_data.len = oid_size + 2;
        pqc_ctx.p_pre_hash_oid = &mldsa_oid_data;
    }
    else
    {
        /* No hash algorithm specified so R_PQC will hash it for us. */
    }

    pqc_ret = R_PQC_MldsaVerifyInit((st_pqc_data_t*)signature, (st_pqc_data_t*)&(ctx->public_key), &pqc_ctx);
    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }

    pqc_ret = R_PQC_MldsaVerifyOperate((st_pqc_data_t*)msg, &pqc_ctx);
    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }

    pqc_ret = R_PQC_MldsaVerifyFinal(&pqc_ctx);
    if (PQC_RET_OK != pqc_ret)
    {
        return MBEDTLS_ERR_ERROR_GENERIC_ERROR;
    }

    return 0;
}
#endif /* MBEDTLS_ML_DSA_C */
