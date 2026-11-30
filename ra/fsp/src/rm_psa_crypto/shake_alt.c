#include "common.h"

#include "mbedtls/shake.h"
#include "mbedtls/threading.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/error.h"
#include "mbedtls/platform.h"

#if defined(MBEDTLS_SHAKE_ALT)
 #include "hw_sce_ra_private.h"

 #define SHAKE128_BLOCK_BYTE_LEN    (168U)
 #define SHAKE256_BLOCK_BYTE_LEN    (136U)
 #define SHAKE_INIT_LEN             (0xffffffffU)

static uint32_t byte_to_bit_convert_upper (const uint32_t bytes)
{
    return (uint32_t) (bytes >> 29);
}

static uint32_t byte_to_bit_convert_lower (const uint32_t bytes)
{
    return (uint32_t) (bytes << 3);
}

static uint32_t byte_to_word_convert (const uint32_t bytes)
{
    return (bytes + 3) >> 2;
}

/** Helper function to resume SCE when needed
 *
 * \param ctx       Pointer to the SHAKE context structure
 *
 * \return \c 0 on success
 * \return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED
 *         Calls to SCE failed
 */
static int mbedtls_shake_resume_if_needed (mbedtls_shake_context * ctx)
{
    int status = 0;

    if (ctx->sce_suspended)
    {
        uint32_t InData_HashType[1] = {change_endian_long(ctx->shake_type)};

        if (FSP_SUCCESS !=
            HW_SCE_ShakeGenerateMessageDigestResumeSub(InData_HashType, ctx->rsip_internal_state))
        {
            status = MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
        }
        else
        {
            ctx->sce_suspended = false;
        }
    }

    return status;
}

/** Helper function to help process input data with SCE
 *
 * \param ctx       Pointer to the SHAKE context structure
 * \param input     Pointer to input data
 * \param ilen      Length of input data
 *
 * \return \c 0 on success
 * \return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED
 *         Calls to SCE failed
 */
static int mbedtls_shake_update_helper (mbedtls_shake_context * ctx, const uint8_t * input, size_t ilen)
{
    int status = 0;

    status = mbedtls_shake_resume_if_needed(ctx);

    if (status == 0)
    {
        if (FSP_SUCCESS !=
            HW_SCE_ShakeGenerateMessageDigestInputUpdateSub((uint32_t *) input, byte_to_word_convert(ilen)))
        {
            status = MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
        }
    }

    return status;
}

/** Helper function to help transition from SCE_MBEDTLS_SHAKE_OPERATION_STATE_UPDATE
 *  to SCE_MBEDTLS_SHAKE_OPERATION_STATE_OUTPUT.
 *
 *  This involces resuming SCE and then transitioning from taking input data to producing digest data
 *
 * \param ctx       Pointer to the SHAKE context structure
 *
 * \return \c 0 on success
 * \return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED
 *         The buffered_len is 0.
 * \return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED
 *         The ctx->state has unexpected value
 * \return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED
 *         The ctx->sce_suspended has unexpected value
 */
static int mbedtls_shake_transition_helper (mbedtls_shake_context * ctx)
{
    int    status       = 0;
    size_t buffered_len = ctx->buffered_len;

    if ((buffered_len == 0) ||
        (ctx->state != SCE_MBEDTLS_SHAKE_OPERATION_STATE_UPDATE) ||
        (!ctx->sce_suspended))
    {
        return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
    }

    if (status == 0)
    {
        // [50:51] - Input remaining, in bits
        ctx->rsip_internal_state[50] = byte_to_bit_convert_upper(buffered_len);
        ctx->rsip_internal_state[51] = byte_to_bit_convert_lower(buffered_len);
        status = mbedtls_shake_resume_if_needed(ctx);
    }

    if (status == 0)
    {
        if (FSP_SUCCESS !=
            HW_SCE_ShakeGenerateMessageDigestTransitionSub((uint32_t *) ctx->buffer,
                                                           byte_to_word_convert(buffered_len)))
        {
            status = MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
        }

        ctx->buffered_len = 0;
        ctx->state        = SCE_MBEDTLS_SHAKE_OPERATION_STATE_OUTPUT;
    }

    return status;
}

int mbedtls_shake_start (mbedtls_shake_context * ctx, mbedtls_shake_id id)
{
    /* Initialize SHAKE context structure and SCE procedures.
     *
     * Note: HW_SCE_ShakeGenerateMessageDigestInitSub() expects the input and digest lengths at this point.
     * But that is hard to know for a generalized use case, so instead, input the max value SHAKE_INIT_LEN.
     * Can be updated when calling HW_SCE_ShakeGenerateMessageDigestResumeSub().
     */
    if (ctx == NULL)
    {
        return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
    }

    ctx->block_size = (id == MBEDTLS_SHAKE_128) ? SHAKE128_BLOCK_BYTE_LEN : SHAKE256_BLOCK_BYTE_LEN;
    ctx->shake_type = id;
    memset(ctx->rsip_internal_state, 0, sizeof(ctx->rsip_internal_state));
    ctx->state = SCE_MBEDTLS_SHAKE_OPERATION_STATE_INIT;
    memset(ctx->buffer, 0, sizeof(ctx->buffer));
    ctx->buffered_len = 0;

    /* Setup SHAKE operation.
     * Specify the lengths of the input message and output digest, respectively.
     * Since each length is unknown, set the maximum value for each. */
    uint32_t InData_HashType[1]     = {change_endian_long(id)};
    uint32_t InData_MsgLen[2]       = {SHAKE_INIT_LEN, SHAKE_INIT_LEN};
    uint32_t InData_MsgDigestLen[2] = {SHAKE_INIT_LEN, SHAKE_INIT_LEN};
    if (FSP_SUCCESS != HW_SCE_ShakeGenerateMessageDigestInitSub(InData_HashType, InData_MsgLen, InData_MsgDigestLen))
    {
        return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
    }

    if (FSP_SUCCESS != HW_SCE_ShakeGenerateMessageDigestSuspendSub(ctx->rsip_internal_state))
    {
        return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
    }

    ctx->sce_suspended = true;

    return 0;
}

int mbedtls_shake_update (mbedtls_shake_context * ctx, const uint8_t * input, size_t ilen)
{
    /*
     * Buffering is required here due to a few factors:
     * - HW_SCE_ShakeGenerateMessageDigestInputUpdateSub() only accepts block_size chunks of input data
     * - At lease 1 byte must be buffered for HW_SCE_ShakeGenerateMessageDigestTransitionSub() called by mbedtls_shake_output()
     * - mbedtls_shake_update can be called 1 to N times. This means that We don't know if this is the first or last time
     *   data is input.
     *
     * There are three main phases to this function.
     * - Phase 1: Check if there is a partial block already buffered and try to fill it out.
     * - Phase 2: If there is still input data after Phase 1, check if there enough to process full blocks.
     * - Phase 3: Anything leftover should be buffered.
     */
    int             status = 0;
    size_t          block_size;
    size_t          buffered_len;
    uint8_t const * p_input;
    size_t          remaining_input_len;

    if ((ctx == NULL) || ((input == NULL) && (ilen > 0)))
    {
        return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
    }

    if (ilen == 0)
    {
        return 0;
    }

    block_size          = ctx->block_size;
    buffered_len        = ctx->buffered_len;
    p_input             = input;
    remaining_input_len = ilen;

    /*
     * ========================================================================
     * PHASE 1: Complete partially buffered block, if any
     * ========================================================================
     *
     * Goal:
     *   If buffer contains partial data, try to fill it to a full block and
     *   emit it, but only if there is still unprocessed input data.
     *
     * Post-condition:
     *   Either:
     *     buffered_len == 0 (buffer empty)
     *   OR
     *     buffered_len < block_size  (buffer partially full block)
     *   OR
     *     buffered_len == block_size  (buffer contains full block but is being reserved for mbedtls_shake_output())
     */
    if (buffered_len > 0)
    {
        size_t buffer_available = block_size - buffered_len;
        size_t copy_len         =
            (buffer_available < remaining_input_len) ?
            buffer_available :         // Fill the buffer
            remaining_input_len;       // Take all of input, but buffer not full yet

        // Copy some or all of input into the buffer
        memcpy(ctx->buffer + buffered_len, p_input, copy_len);
        buffered_len        += copy_len;
        p_input             += copy_len;
        remaining_input_len -= copy_len;

        // If we have a block's worth of buffer, process it now. But only if there is still more to process,
        // otherwise, save the buffer for the next update() or final() call
        if ((buffered_len == block_size) && (remaining_input_len > 0))
        {
            status = mbedtls_shake_update_helper(ctx, ctx->buffer, block_size);
            if (status == 0)
            {
                buffered_len = 0;
            }
        }
    }

    /*
     * ========================================================================
     * PHASE 2: Process full blocks directly from input if there is enough,
     *          except for the last one
     * ========================================================================
     *
     * Goal:
     *   Process as many full blocks as possible, but retain one block for the
     *   update() call
     */
    if ((status == 0) && (remaining_input_len >= block_size))
    {
        size_t remainder_bytes      = remaining_input_len % block_size;
        size_t num_bytes_to_process = 0;

        if (remainder_bytes == 0)
        {
            // Leave one full block buffered
            num_bytes_to_process = remaining_input_len - block_size;
        }
        else
        {
            // Process all complete blocks
            num_bytes_to_process = remaining_input_len - remainder_bytes;
        }

        if (num_bytes_to_process > 0)
        {
            status = mbedtls_shake_update_helper(ctx, p_input, num_bytes_to_process);
            if (status == 0)
            {
                p_input             += num_bytes_to_process;
                remaining_input_len -= num_bytes_to_process;
                buffered_len         = 0;
            }
        }
    }

    /*
     * ========================================================================
     * PHASE 3: Buffer any remaining bytes
     * ========================================================================
     *
     * Goal:
     *   Copy any remaining bytes into the buffer for the next update() or
     *   final() call
     */
    if (status == 0)
    {
        if (remaining_input_len > 0)
        {
            if (remaining_input_len > block_size)
            {
                status = MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED; /* should never happen */
            }
            else
            {
                memcpy(ctx->buffer, p_input, remaining_input_len);
                buffered_len = remaining_input_len;
            }
        }
    }

    if (status == 0)
    {
        ctx->state        = SCE_MBEDTLS_SHAKE_OPERATION_STATE_UPDATE;
        ctx->buffered_len = buffered_len;
        if (!ctx->sce_suspended)
        {
            if (FSP_SUCCESS != HW_SCE_ShakeGenerateMessageDigestSuspendSub(ctx->rsip_internal_state))
            {
                status = MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
            }
            else
            {
                ctx->sce_suspended = true;
            }
        }
    }

    return status;
}

int mbedtls_shake_output (mbedtls_shake_context * ctx, uint8_t * output, size_t olen)
{
    /* Outputs requested length of digest data. Can be called multiple times for XOF output.
     * Must have transitioned from input state to output state using HW_SCE_ShakeGenerateMessageDigestTransitionSub().
     */

    int status = 0;

    if ((ctx == NULL) || (output == NULL))
    {
        return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
    }

    if ((ctx->state != SCE_MBEDTLS_SHAKE_OPERATION_STATE_UPDATE) &&
        (ctx->state != SCE_MBEDTLS_SHAKE_OPERATION_STATE_OUTPUT))
    {
        return MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
    }

    if (ctx->state == SCE_MBEDTLS_SHAKE_OPERATION_STATE_UPDATE)
    {
        status = mbedtls_shake_transition_helper(ctx);
    }

    if (status == 0)
    {
        if (FSP_SUCCESS !=
            HW_SCE_ShakeGenerateMessageDigestOutputUpdateSub((uint32_t *) output, byte_to_word_convert(olen)))
        {
            status = MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
        }
    }

    return status;
}

int mbedtls_shake_abort (mbedtls_shake_context * ctx)
{
    /* Aborts or finalizes SHAKE operation.
     * Since mbedtls_shake_output can be called many times, HW_SCE_ShakeGenerateMessageDigestFinalSub()
     * needs to be called separately from mbedtls_shake_output(). mbedtls_shake_abort must be called to finalize
     * the SHAKE operation and free up SCE resources.
     */
    int status = 0;

    if (ctx->state == SCE_MBEDTLS_SHAKE_OPERATION_STATE_UPDATE)
    {
        status = mbedtls_shake_transition_helper(ctx);
    }

    if (status == 0)
    {
        if (FSP_SUCCESS != HW_SCE_ShakeGenerateMessageDigestFinalSub())
        {
            status = MBEDTLS_ERR_PLATFORM_HW_ACCEL_FAILED;
        }
    }

    return status;
}

int mbedtls_shake (mbedtls_shake_id id, const uint8_t * input, size_t ilen, uint8_t * output, size_t olen)
{
    int ret = MBEDTLS_ERR_ERROR_CORRUPTION_DETECTED;
    mbedtls_shake_context ctx;

    /* Sanity checks are performed in every mbedtls_shake_xxx() */
    if ((ret = mbedtls_shake_start(&ctx, id)) != 0)
    {
        goto exit;
    }

    if ((ret = mbedtls_shake_update(&ctx, input, ilen)) != 0)
    {
        goto exit;
    }

    if ((ret = mbedtls_shake_output(&ctx, output, olen)) != 0)
    {
        goto exit;
    }

exit:
    mbedtls_shake_abort(&ctx);

    return ret;
}

#endif                                 /* MBEDTLS_SHAKE_ALT */
