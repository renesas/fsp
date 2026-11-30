/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <stdbool.h>
#include <string.h>
#include "r_sce_private.h"

#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)
#include "r_pqc_api.h"
#include "r_sha_api.h"
#endif

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)
#define SCE_PRV_PQC_DRBG_WORDS_PER_CALL    (4U)
#define SCE_PRV_PQC_SHA_BUFFER_BYTESIZE    (SHA_CTX_BUFFER_SIZE)
#define SCE_PRV_PQC_PRE_HASH_OID_LENGTH    (11U)
#endif

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)
static uint32_t g_sce_pqc_work_buffer[(PQC_BUFSIZE_USECASE_VERIFY + 3U) / sizeof(uint32_t)];
static uint32_t g_sce_pqc_sha_buf_shake128[(SCE_PRV_PQC_SHA_BUFFER_BYTESIZE + 3U) / sizeof(uint32_t)];
static uint32_t g_sce_pqc_sha_buf_shake256[(SCE_PRV_PQC_SHA_BUFFER_BYTESIZE + 3U) / sizeof(uint32_t)];

static st_pqc_mldsa_ctx_t g_sce_pqc_mldsa_ctx;
static st_pqc_hash_t      g_sce_pqc_hash_info_shake128;
static st_pqc_hash_t      g_sce_pqc_hash_info_shake256;
static st_sha_ctx_t       g_sce_pqc_ctx_sw_shake128;
static st_sha_ctx_t       g_sce_pqc_ctx_sw_shake256;
static st_pqc_data_t      g_sce_pqc_mldsa_ctx_string;
static st_pqc_data_t      g_sce_pqc_pre_hash_oid;
static uint8_t            g_sce_pqc_pre_hash_oid_buffer[SCE_PRV_PQC_PRE_HASH_OID_LENGTH] BSP_ALIGN_VARIABLE(4);
static uint32_t           g_sce_pqc_active_id;

extern uint32_t g_private_id_counter;
#endif

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)
static fsp_err_t r_sce_pqc_translate_error(pqc_ret_t pqc_error);
static fsp_err_t r_sce_pqc_translate_algorithm(uint32_t algorithm, e_pqc_algo_t * p_pqc_algorithm,
                                               uint32_t * p_signature_length, uint32_t * p_public_key_length);
static fsp_err_t r_sce_pqc_translate_hash_algorithm(uint32_t hash_algorithm,
                                                    st_pqc_data_t ** p_pre_hash_oid);
static bool r_sce_pqc_is_word_aligned(uint8_t const * p_data);
static bool r_sce_pqc_handle_is_active(sce_pqc_handle_t const * handle);
static void r_sce_pqc_context_initialize(e_pqc_algo_t algorithm, st_pqc_data_t * p_pre_hash_oid);
static void r_sce_pqc_operation_clear(sce_pqc_handle_t * handle);
static uint32_t r_sce_pqc_sha3_init(void * const p_hash_ctx);
static uint32_t r_sce_pqc_sha3_update(void * const p_hash_ctx, uint32_t const * const p_data,
                                      uint32_t data_len);
static uint32_t r_sce_pqc_sha3_final(void * const p_hash_ctx, uint32_t * const p_md,
                                     uint32_t * const p_md_len);
static uint32_t r_sce_pqc_drbg(uint32_t rand_len, uint32_t * const p_random);
#endif

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Clears any active ML-DSA verification operation. Called when SCE is opened or closed so handles from a previous
 * SCE session cannot retain ownership of the shared PQC context.
 **********************************************************************************************************************/
void r_sce_pqc_reset (void)
{
#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)
    r_sce_pqc_operation_clear(NULL);
#endif
}

/*******************************************************************************************************************//**
 * Initializes ML-DSA (FIPS 204) signature verification.
 * Signature and plaintext public-key buffers must remain valid and unchanged through VerifyFinal.
 * Only an empty context is currently supported. Future nonempty-context support will copy the bytes during Init,
 * so the context buffer need only remain valid for this call.
 * Init pointer, length, and alignment checks are enabled by SCE_CFG_PARAM_CHECKING_ENABLE. When disabled,
 * callers must supply valid inputs. Unsupported-feature checks remain enabled.
 *
 * @param[in,out] handle           ML-DSA verification handle (work area).
 * @param[in]     algorithm        ML-DSA parameter set: SCE_MLDSA_44, SCE_MLDSA_65, or SCE_MLDSA_87.
 * @param[in]     hash_algorithm   SCE_MLDSA_HASH_NONE for regular ML-DSA, or an SCE_MLDSA_HASH_* pre-hash.
 * @param[in]     signature        Signature to verify.
 * @param[in]     signature_length Signature length in bytes.
 * @param[in]     public_key       Public key used to verify the signature.
 * @param[in]     context          Context bytes, or SCE_MLDSA_CONTEXT_NONE for an empty context.
 * @param[in]     context_length   Context length in bytes (0-255), or SCE_MLDSA_CONTEXT_NONE_LENGTH.
 *                                Zero ignores the context pointer; NULL requires zero length.
 *
 * @retval FSP_SUCCESS                          Initialization succeeded.
 * @retval FSP_ERR_ASSERTION                    A required parameter is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT             An input, length, alignment, or algorithm is invalid.
 * @retval FSP_ERR_UNSUPPORTED                  ML-DSA is disabled, the key is wrapped, or the context is nonempty.
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT Another ML-DSA verification operation is active.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 **********************************************************************************************************************/
fsp_err_t R_SCE_MLDSA_SignatureVerifyInit (sce_pqc_handle_t             * handle,
                                           uint32_t                       algorithm,
                                           uint32_t                       hash_algorithm,
                                           uint8_t                      * signature,
                                           uint32_t                       signature_length,
                                           sce_mldsa_public_key_t const * public_key,
                                           uint8_t const               * context,
                                           uint32_t                       context_length)
{
#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)
#if SCE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(handle);
    FSP_ASSERT(signature);
    FSP_ASSERT(public_key);
    FSP_ASSERT(public_key->pdata);
#endif

    if (0U != g_sce_pqc_active_id)
    {
        return FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT;
    }

    e_pqc_algo_t pqc_algorithm;
    uint32_t     expected_signature_length;
    uint32_t     expected_public_key_length;
    fsp_err_t    error_code = r_sce_pqc_translate_algorithm(algorithm,
                                                            &pqc_algorithm,
                                                            &expected_signature_length,
                                                            &expected_public_key_length);
    if (FSP_SUCCESS != error_code)
    {
        return error_code;
    }

    st_pqc_data_t * p_pre_hash_oid;
    error_code = r_sce_pqc_translate_hash_algorithm(hash_algorithm, &p_pre_hash_oid);
    if (FSP_SUCCESS != error_code)
    {
        return error_code;
    }

#if SCE_CFG_PARAM_CHECKING_ENABLE
    if ((NULL == handle) || (NULL == signature) || (NULL == public_key) || (NULL == public_key->pdata) ||
        (!r_sce_pqc_is_word_aligned(signature)) ||
        (expected_signature_length != signature_length) ||
        (context_length > SCE_MLDSA_CONTEXT_MAX_LENGTH) || ((context_length > 0U) && (NULL == context)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }
#else
    FSP_PARAMETER_NOT_USED(context);
#endif

    switch (public_key->type)
    {
        case SCE_MLDSA_KEY_TYPE_PLAINTEXT:
        {
#if SCE_CFG_PARAM_CHECKING_ENABLE
            if ((!r_sce_pqc_is_word_aligned(public_key->pdata)) ||
                (expected_public_key_length != public_key->data_length))
            {
                return FSP_ERR_INVALID_ARGUMENT;
            }
#endif

            break;
        }

        case SCE_MLDSA_KEY_TYPE_WRAPPED:
        {
            return FSP_ERR_UNSUPPORTED;
        }

        default:
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    if (context_length > 0U)
    {
        return FSP_ERR_UNSUPPORTED;
    }

    st_pqc_data_t pqc_signature =
    {
        .len    = signature_length,
        .p_data = (uint32_t *) signature,
    };
    st_pqc_data_t pqc_public_key =
    {
        .len    = public_key->data_length,
        .p_data = (uint32_t *) public_key->pdata,
    };

    memset(handle, 0, sizeof(*handle));
    r_sce_pqc_context_initialize(pqc_algorithm, p_pre_hash_oid);

    pqc_ret_t const pqc_error = R_PQC_MldsaVerifyInit(&pqc_signature, &pqc_public_key, &g_sce_pqc_mldsa_ctx);
    error_code = r_sce_pqc_translate_error(pqc_error);
    if (FSP_SUCCESS != error_code)
    {
        r_sce_pqc_operation_clear(handle);
        return error_code;
    }

    g_private_id_counter++;
    g_sce_pqc_active_id = g_private_id_counter;
    handle->id          = g_sce_pqc_active_id;
    handle->algorithm   = algorithm;

    return FSP_SUCCESS;
#else
    FSP_PARAMETER_NOT_USED(handle);
    FSP_PARAMETER_NOT_USED(algorithm);
    FSP_PARAMETER_NOT_USED(hash_algorithm);
    FSP_PARAMETER_NOT_USED(signature);
    FSP_PARAMETER_NOT_USED(signature_length);
    FSP_PARAMETER_NOT_USED(public_key);
    FSP_PARAMETER_NOT_USED(context);
    FSP_PARAMETER_NOT_USED(context_length);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Updates ML-DSA signature verification with a message fragment or pre-hash. For regular ML-DSA, this function may
 * be called multiple times with message fragments. For HashML-DSA, pass the externally calculated pre-hash selected
 * by the hash_algorithm supplied to R_SCE_MLDSA_SignatureVerifyInit().
 *
 * @param[in,out] handle         ML-DSA verification handle (work area).
 * @param[in]     message        Message fragment or pre-hash covered by the signature.
 * @param[in]     message_length Message fragment or pre-hash length in bytes.
 *
 * @retval FSP_SUCCESS              Update succeeded.
 * @retval FSP_ERR_ASSERTION        A required parameter is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT The message pointer or alignment is invalid.
 * @retval FSP_ERR_INVALID_STATE    The handle does not identify the active operation.
 * @retval FSP_ERR_UNSUPPORTED      ML-DSA is disabled.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 **********************************************************************************************************************/
fsp_err_t R_SCE_MLDSA_SignatureVerifyUpdate (sce_pqc_handle_t * handle,
                                             uint8_t          * message,
                                             uint32_t           message_length)
{
#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)
#if SCE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(handle);
    FSP_ASSERT(message);
#endif

    if ((NULL == handle) || (NULL == message) || (!r_sce_pqc_is_word_aligned(message)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (!r_sce_pqc_handle_is_active(handle))
    {
        return FSP_ERR_INVALID_STATE;
    }

    st_pqc_data_t pqc_message =
    {
        .len    = message_length,
        .p_data = (uint32_t *) message,
    };

    fsp_err_t const error_code =
        r_sce_pqc_translate_error(R_PQC_MldsaVerifyOperate(&pqc_message, &g_sce_pqc_mldsa_ctx));
    if (FSP_SUCCESS != error_code)
    {
        r_sce_pqc_operation_clear(handle);
    }

    return error_code;
#else
    FSP_PARAMETER_NOT_USED(handle);
    FSP_PARAMETER_NOT_USED(message);
    FSP_PARAMETER_NOT_USED(message_length);

    return FSP_ERR_UNSUPPORTED;
#endif
}

/*******************************************************************************************************************//**
 * Finalizes ML-DSA signature verification.
 *
 * @param[in,out] handle ML-DSA verification handle (work area).
 *
 * @retval FSP_SUCCESS                       Signature verification succeeded.
 * @retval FSP_ERR_ASSERTION                 The handle is NULL.
 * @retval FSP_ERR_INVALID_ARGUMENT          The handle is NULL.
 * @retval FSP_ERR_INVALID_STATE             The handle does not identify the active operation.
 * @retval FSP_ERR_CRYPTO_AUTHENTICATION_FAILED Signature verification failed.
 * @retval FSP_ERR_UNSUPPORTED               ML-DSA is disabled.
 *
 * @return See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 **********************************************************************************************************************/
fsp_err_t R_SCE_MLDSA_SignatureVerifyFinal (sce_pqc_handle_t * handle)
{
#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)
#if SCE_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(handle);
#endif

    if (NULL == handle)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (!r_sce_pqc_handle_is_active(handle))
    {
        return FSP_ERR_INVALID_STATE;
    }

    fsp_err_t const error_code = r_sce_pqc_translate_error(R_PQC_MldsaVerifyFinal(&g_sce_pqc_mldsa_ctx));
    r_sce_pqc_operation_clear(handle);

    return error_code;
#else
    FSP_PARAMETER_NOT_USED(handle);

    return FSP_ERR_UNSUPPORTED;
#endif
}

#if (SCE_CFG_PQC_MLDSA_VERIFY_ENABLED)

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

static fsp_err_t r_sce_pqc_translate_error (pqc_ret_t pqc_error)
{
    if (PQC_RET_OK == pqc_error)
    {
        return FSP_SUCCESS;
    }

    if (PQC_RET_MLDSA_VERIFAIL == pqc_error)
    {
        return FSP_ERR_CRYPTO_AUTHENTICATION_FAILED;
    }

    if (PQC_RET_PARAMERR == pqc_error)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (PQC_RET_STATUSERR == pqc_error)
    {
        return FSP_ERR_INVALID_STATE;
    }

    if ((PQC_RET_DRBGAPIERR == pqc_error) || (PQC_RET_HASHAPIERR == pqc_error))
    {
        return FSP_ERR_CRYPTO_HAL_ERROR;
    }

    return FSP_ERR_CRYPTO_UNKNOWN;
}

static fsp_err_t r_sce_pqc_translate_algorithm (uint32_t       algorithm,
                                                e_pqc_algo_t * p_pqc_algorithm,
                                                uint32_t     * p_signature_length,
                                                uint32_t     * p_public_key_length)
{
    switch (algorithm)
    {
        case SCE_MLDSA_44:
        {
            *p_pqc_algorithm      = PQC_ALGO_MLDSA44;
            *p_signature_length   = SCE_MLDSA_44_SIGNATURE_BYTE_SIZE;
            *p_public_key_length  = SCE_MLDSA_44_PUBLIC_KEY_BYTE_SIZE;
            break;
        }

        case SCE_MLDSA_65:
        {
            *p_pqc_algorithm      = PQC_ALGO_MLDSA65;
            *p_signature_length   = SCE_MLDSA_65_SIGNATURE_BYTE_SIZE;
            *p_public_key_length  = SCE_MLDSA_65_PUBLIC_KEY_BYTE_SIZE;
            break;
        }

        case SCE_MLDSA_87:
        {
            *p_pqc_algorithm      = PQC_ALGO_MLDSA87;
            *p_signature_length   = SCE_MLDSA_87_SIGNATURE_BYTE_SIZE;
            *p_public_key_length  = SCE_MLDSA_87_PUBLIC_KEY_BYTE_SIZE;
            break;
        }

        default:
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    return FSP_SUCCESS;
}

static fsp_err_t r_sce_pqc_translate_hash_algorithm (uint32_t         hash_algorithm,
                                                     st_pqc_data_t ** p_pre_hash_oid)
{
    uint8_t oid_suffix;

    switch (hash_algorithm)
    {
        case SCE_MLDSA_HASH_NONE:
        {
            *p_pre_hash_oid = NULL;
            return FSP_SUCCESS;
        }

        case SCE_MLDSA_HASH_SHA_224:
        {
            oid_suffix = 0x04U;
            break;
        }

        case SCE_MLDSA_HASH_SHA_256:
        {
            oid_suffix = 0x01U;
            break;
        }

        case SCE_MLDSA_HASH_SHA_384:
        {
            oid_suffix = 0x02U;
            break;
        }

        case SCE_MLDSA_HASH_SHA_512:
        {
            oid_suffix = 0x03U;
            break;
        }

        case SCE_MLDSA_HASH_SHA3_224:
        {
            oid_suffix = 0x07U;
            break;
        }

        case SCE_MLDSA_HASH_SHA3_256:
        {
            oid_suffix = 0x08U;
            break;
        }

        case SCE_MLDSA_HASH_SHA3_384:
        {
            oid_suffix = 0x09U;
            break;
        }

        case SCE_MLDSA_HASH_SHA3_512:
        {
            oid_suffix = 0x0AU;
            break;
        }

        case SCE_MLDSA_HASH_SHAKE128:
        {
            oid_suffix = 0x0BU;
            break;
        }

        case SCE_MLDSA_HASH_SHAKE256:
        {
            oid_suffix = 0x0CU;
            break;
        }

        default:
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    static uint8_t const oid_prefix[SCE_PRV_PQC_PRE_HASH_OID_LENGTH - 1U] =
    {
        0x06U, 0x09U, 0x60U, 0x86U, 0x48U, 0x01U, 0x65U, 0x03U, 0x04U, 0x02U
    };

    memcpy(g_sce_pqc_pre_hash_oid_buffer, oid_prefix, sizeof(oid_prefix));
    g_sce_pqc_pre_hash_oid_buffer[SCE_PRV_PQC_PRE_HASH_OID_LENGTH - 1U] = oid_suffix;
    g_sce_pqc_pre_hash_oid.len    = SCE_PRV_PQC_PRE_HASH_OID_LENGTH;
    g_sce_pqc_pre_hash_oid.p_data = (uint32_t *) g_sce_pqc_pre_hash_oid_buffer;
    *p_pre_hash_oid               = &g_sce_pqc_pre_hash_oid;

    return FSP_SUCCESS;
}

static bool r_sce_pqc_is_word_aligned (uint8_t const * p_data)
{
    return 0U == ((uintptr_t) p_data & 0x3U);
}

static bool r_sce_pqc_handle_is_active (sce_pqc_handle_t const * handle)
{
    e_pqc_algo_t pqc_algorithm;
    uint32_t     signature_length;
    uint32_t     public_key_length;

    return (0U != g_sce_pqc_active_id) &&
           (g_sce_pqc_active_id == handle->id) &&
           (FSP_SUCCESS == r_sce_pqc_translate_algorithm(handle->algorithm,
                                                         &pqc_algorithm,
                                                         &signature_length,
                                                         &public_key_length)) &&
           (g_sce_pqc_mldsa_ctx.algo_params == pqc_algorithm);
}

static void r_sce_pqc_context_initialize (e_pqc_algo_t algorithm, st_pqc_data_t * p_pre_hash_oid)
{
    memset(&g_sce_pqc_mldsa_ctx, 0, sizeof(g_sce_pqc_mldsa_ctx));
    memset(&g_sce_pqc_hash_info_shake128, 0, sizeof(g_sce_pqc_hash_info_shake128));
    memset(&g_sce_pqc_hash_info_shake256, 0, sizeof(g_sce_pqc_hash_info_shake256));
    memset(&g_sce_pqc_ctx_sw_shake128, 0, sizeof(g_sce_pqc_ctx_sw_shake128));
    memset(&g_sce_pqc_ctx_sw_shake256, 0, sizeof(g_sce_pqc_ctx_sw_shake256));

    g_sce_pqc_mldsa_ctx_string.len    = 0U;
    g_sce_pqc_mldsa_ctx_string.p_data = NULL;

    g_sce_pqc_ctx_sw_shake128.algo_opt = SHA_ALGO_SHAKE128;
    g_sce_pqc_ctx_sw_shake128.p_buf    = g_sce_pqc_sha_buf_shake128;
    g_sce_pqc_ctx_sw_shake256.algo_opt = SHA_ALGO_SHAKE256;
    g_sce_pqc_ctx_sw_shake256.p_buf    = g_sce_pqc_sha_buf_shake256;

    g_sce_pqc_hash_info_shake128.p_hash_ctx        = &g_sce_pqc_ctx_sw_shake128;
    g_sce_pqc_hash_info_shake128.p_hash_init_api   = r_sce_pqc_sha3_init;
    g_sce_pqc_hash_info_shake128.p_hash_update_api = r_sce_pqc_sha3_update;
    g_sce_pqc_hash_info_shake128.p_hash_final_api  = r_sce_pqc_sha3_final;

    g_sce_pqc_hash_info_shake256.p_hash_ctx        = &g_sce_pqc_ctx_sw_shake256;
    g_sce_pqc_hash_info_shake256.p_hash_init_api   = r_sce_pqc_sha3_init;
    g_sce_pqc_hash_info_shake256.p_hash_update_api = r_sce_pqc_sha3_update;
    g_sce_pqc_hash_info_shake256.p_hash_final_api  = r_sce_pqc_sha3_final;

    g_sce_pqc_mldsa_ctx.p_buf                = g_sce_pqc_work_buffer;
    g_sce_pqc_mldsa_ctx.state                = PQC_STATE_NO_EXEC_OPERATION;
    g_sce_pqc_mldsa_ctx.flow_counter         = 0U;
    g_sce_pqc_mldsa_ctx.is_random_sign       = PQC_BOOL_FALSE;
    g_sce_pqc_mldsa_ctx.algo_params          = algorithm;
    g_sce_pqc_mldsa_ctx.p_mldsa_ctx          = &g_sce_pqc_mldsa_ctx_string;
    g_sce_pqc_mldsa_ctx.p_pre_hash_oid       = p_pre_hash_oid;
    g_sce_pqc_mldsa_ctx.p_hash_info_shake128 = &g_sce_pqc_hash_info_shake128;
    g_sce_pqc_mldsa_ctx.p_hash_info_shake256 = &g_sce_pqc_hash_info_shake256;
    g_sce_pqc_mldsa_ctx.p_drbg_api           = r_sce_pqc_drbg;
}

static void r_sce_pqc_operation_clear (sce_pqc_handle_t * handle)
{
    memset(&g_sce_pqc_mldsa_ctx, 0, sizeof(g_sce_pqc_mldsa_ctx));
    memset(&g_sce_pqc_hash_info_shake128, 0, sizeof(g_sce_pqc_hash_info_shake128));
    memset(&g_sce_pqc_hash_info_shake256, 0, sizeof(g_sce_pqc_hash_info_shake256));
    memset(&g_sce_pqc_ctx_sw_shake128, 0, sizeof(g_sce_pqc_ctx_sw_shake128));
    memset(&g_sce_pqc_ctx_sw_shake256, 0, sizeof(g_sce_pqc_ctx_sw_shake256));
    memset(&g_sce_pqc_pre_hash_oid, 0, sizeof(g_sce_pqc_pre_hash_oid));
    memset(g_sce_pqc_pre_hash_oid_buffer, 0, sizeof(g_sce_pqc_pre_hash_oid_buffer));
    g_sce_pqc_active_id = 0U;

    if (NULL != handle)
    {
        memset(handle, 0, sizeof(*handle));
    }
}

static uint32_t r_sce_pqc_sha3_init (void * const p_hash_ctx)
{
    return R_SHA_Sha3Init((st_sha_ctx_t *) p_hash_ctx);
}

static uint32_t r_sce_pqc_sha3_update (void * const p_hash_ctx,
                                      uint32_t const * const p_data,
                                      uint32_t data_len)
{
    return R_SHA_Sha3Update((st_sha_ctx_t *) p_hash_ctx, p_data, data_len);
}

static uint32_t r_sce_pqc_sha3_final (void * const p_hash_ctx,
                                     uint32_t * const p_md,
                                     uint32_t * const p_md_len)
{
    return R_SHA_Sha3Final((st_sha_ctx_t *) p_hash_ctx, p_md, p_md_len);
}

/* PQC-Lib passes rand_len in bytes (e.g. sizeof(uint32_t) for the LFSR seed), not words. */
static uint32_t r_sce_pqc_drbg (uint32_t rand_len, uint32_t * const p_random)
{
    uint32_t  bytes_remaining = rand_len;
    uint8_t * p_out           = (uint8_t *) p_random;
    uint32_t  random_words[SCE_PRV_PQC_DRBG_WORDS_PER_CALL];
    uint32_t  ret = PQC_RET_OK;

    while (bytes_remaining > 0U)
    {
        if (FSP_SUCCESS != R_SCE_RandomNumberGenerate(random_words))
        {
            ret = PQC_RET_INTERNALERR;
            break;
        }

        uint32_t const copy_bytes = (bytes_remaining < sizeof(random_words)) ? bytes_remaining : sizeof(random_words);
        memcpy(p_out, random_words, copy_bytes);
        p_out           += copy_bytes;
        bytes_remaining -= copy_bytes;
    }

    memset(random_words, 0, sizeof(random_words));

    return ret;
}

#endif
