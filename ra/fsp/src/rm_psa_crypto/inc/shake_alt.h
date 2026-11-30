/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef MBEDTLS_SHAKE_ALT_H
 #define MBEDTLS_SHAKE_ALT_H

 #include "mbedtls/bignum.h"
 #include "mbedtls/md.h"
 #include "hw_sce_ra_private.h"

 #ifdef __cplusplus
extern "C" {
 #endif

 #if defined(MBEDTLS_SHAKE_ALT)

  #define MBEDTLS_SHAKE_MAX_BUFFER_LEN    (168U) /* This is the largest block size */
  #define INTERNAL_STATE_WORD_LEN         (54U)

typedef enum
{
    MBEDTLS_SHAKE_128 = 0,
    MBEDTLS_SHAKE_256 = 1,
} mbedtls_shake_id;

typedef enum e_sce_mbedtls_shake_operation_state
{
    SCE_MBEDTLS_SHAKE_OPERATION_STATE_INIT = 0,
    SCE_MBEDTLS_SHAKE_OPERATION_STATE_UPDATE,
    SCE_MBEDTLS_SHAKE_OPERATION_STATE_OUTPUT
} sce_mbedtls_shake_operation_state_t;

/**sce_
 * \brief          The SHAKE context structure.
 *
 *                 The structure is used SHAKE checksum calculations.
 */
typedef struct
{
    mbedtls_shake_id shake_type;                                   /*!< Type of SHAKE operation. */
    uint16_t         block_size;                                   /*!< Block size in bytes. */
    uint32_t         rsip_internal_state[INTERNAL_STATE_WORD_LEN]; /*!< RSIP specific state array. */
    sce_mbedtls_shake_operation_state_t state;                     /*!< Current SCE operation state */
    bool          sce_suspended;                                   /*!< Whether the SCE hardware is suspended or not */
    unsigned char buffer[MBEDTLS_SHAKE_MAX_BUFFER_LEN];            /*!< The data block being processed. */
    uint16_t      buffered_len;                                    /*!< Number of buffered bytes to be processed. */
} mbedtls_shake_context;

/**
 * \brief          This function starts a SHAKE checksum
 *                 calculation.
 *
 * \param ctx      The context to use. This must be initialized.
 * \param id       The id of the SHAKE family.
 *
 * \return         \c 0 on success.
 * \return         A negative error code on failure.
 */
int mbedtls_shake_start(mbedtls_shake_context * ctx, mbedtls_shake_id id);

/**
 * \brief          This function feeds an input buffer into an ongoing
 *                 SHAKE checksum calculation.
 *
 * \param ctx      The SHAKE context. This must be initialized
 *                 and have a hash operation started.
 * \param input    The buffer holding the data. This must be a readable
 *                 buffer of length \p ilen Bytes.
 * \param ilen     The length of the input data in Bytes.
 *
 * \return         \c 0 on success.
 * \return         A negative error code on failure.
 */
int mbedtls_shake_update(mbedtls_shake_context * ctx, const uint8_t * input, size_t ilen);

/**
 * \brief          This function outputs SHAKE digest data to the provided
 *                 output buffer.
 *
 * \param ctx      The SHAKE context. This must be initialized
 *                 and have a hash operation started.
 * \param output   The SHAKE checksum result.
 *                 This must be a writable buffer of length \c olen bytes.
 * \param olen     Defines the length of output buffer (in bytes).
 *
 * \return         \c 0 on success.
 * \return         A negative error code on failure.
 */
int mbedtls_shake_output(mbedtls_shake_context * ctx, uint8_t * output, size_t olen);

/**
 * \brief          This function aborts the SHAKE operation.
 *
 * \param ctx      The SHAKE context. This must be initialized
 *                 and have a hash operation started.
 * \return         \c 0 on success.
 * \return         A negative error code on failure.
 */

int mbedtls_shake_abort(mbedtls_shake_context * ctx);

/**
 * \brief          This function calculates the SHAKE
 *                 checksum of a buffer.
 *
 *                 The function allocates the context, performs the
 *                 calculation, and frees the context.
 *
 *                 The SHAKE result is calculated as
 *                 output = SHAKE(id, input buffer, d).
 *
 * \param id       The id of the SHAKE family.
 * \param input    The buffer holding the data. This must be a readable
 *                 buffer of length \p ilen Bytes.
 * \param ilen     The length of the input data in Bytes.
 * \param output   The SHAKE checksum result.
 *                 This must be a writable buffer of length \c olen bytes.
 * \param olen     Defines the length of output buffer (in bytes).
 *
 * \return         \c 0 on success.
 * \return         A negative error code on failure.
 */
int mbedtls_shake(mbedtls_shake_id id, const uint8_t * input, size_t ilen, uint8_t * output, size_t olen);

 #endif                                /* MBEDTLS_SHAKE_ALT */

 #ifdef __cplusplus
}
 #endif

#endif                                 /* MBEDTLS_SHAKE_ALT_H */
