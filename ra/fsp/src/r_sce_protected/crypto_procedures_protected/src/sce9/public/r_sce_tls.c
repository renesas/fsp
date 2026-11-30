/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <string.h>
#include "r_sce_private.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @addtogroup SCE_PROTECTED
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * This API verifies a root CA certificate bundle for use by the TLS cooperation function.
 *
 * @param[in]  public_key_type              Public key type included in certificate. (0: RSA 2048-bit, 2: ECC P-256)
 * @param[in]  certificate                  Root CA certificate bundle. (DER format)
 * @param[in]  certificate_length           Byte length of root CA certificate bundle. (Maximum size is 2^31-1 byte)
 * @param[in]  public_key_n_start_position  Public key start byte position relative to address specified by parameter certificate.
 *                                          (public_key_type 0: n, 2: Qx)
 * @param[in]  public_key_n_end_position    Public key end byte position relative to address specified by parameter certificate.
 *                                          (public_key_type 0: n, 2: Qx)
 * @param[in]  public_key_e_start_position  Public key start byte position relative to address specified by parameter certificate.
 *                                          (public_key_type 0: e, 2: Qy)
 * @param[in]  public_key_e_end_position    Public key end byte position relative to address specified by parameter certificate.
 *                                          (public_key_type 0: e, 2: Qy)
 * @param[in]  signature                    Signature data for root CA certificate bundle. The signature data size is 256 bytes.
 *                                          The signature format is RSA-2048 PSS with SHA-256.
 * @param[out] encrypted_root_public_key    Encrypted ECC P-256 or RSA-2048 public key. Use this value as the
 *                                          encrypted_input_public_key parameter input to R_SCE_TLS_CertificateVerify().
 *                                          (public_key_type 0: 560 bytes, 2: 96 bytes)
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 * @retval FSP_ERR_CRYPTO_SCE_FAIL              An internal error occurred.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_RootCertificateVerify (uint32_t   public_key_type,
                                           uint8_t  * certificate,
                                           uint32_t   certificate_length,
                                           uint32_t   public_key_n_start_position,
                                           uint32_t   public_key_n_end_position,
                                           uint32_t   public_key_e_start_position,
                                           uint32_t   public_key_e_end_position,
                                           uint8_t  * signature,
                                           uint32_t * encrypted_root_public_key)
{
    uint32_t information[4] =
    {
        0
    };
    uint32_t certificate_length_sub  = 0;
    uint32_t certificate_length_sub2 = 0;
    uint32_t public_key_type_sub     = 0;

    public_key_type_sub     = change_endian_long(public_key_type);
    certificate_length_sub  = change_endian_long(certificate_length);
    certificate_length_sub2 = (certificate_length + 3) / 4;
    certificate_length_sub2 = change_endian_long(certificate_length_sub2);

    information[0] = change_endian_long(public_key_n_start_position);
    information[1] = change_endian_long(public_key_n_end_position);
    information[2] = change_endian_long(public_key_e_start_position);
    information[3] = change_endian_long(public_key_e_end_position);

    return R_SCE_TlsRootCertificateVerificationSub(
        /* Casting uint32_t pointer is used for address. */
        /* uint32_t *InData_Sel_PubKeyType,       */ &public_key_type_sub,
        /* uint32_t *InData_Certificates,         */ (uint32_t *) (certificate),
        /* uint32_t *InData_CertificatesLength,   */ &certificate_length_sub,
        /* uint32_t *InData_Signature,            */ (uint32_t *) (signature),
        /* uint32_t *InData_CertificatesInfo,     */ information,
        /* uint32_t length,                       */ certificate_length_sub2,
        /* uint32_t *OutData_PubKey,              */ encrypted_root_public_key);
}

/*******************************************************************************************************************//**
 * This API verifies the signature of a server certificate or intermediate certificate used by the TLS cooperation function.
 *
 * @param[in]  public_key_type             Public key type included in certificate.
 *                                         (0: RSA 2048-bit (for sha256WithRsaEncryption), 2: ECC P-256 (for ecdsa-with-SHA256))
 * @param[in]  encrypted_input_public_key  Encrypted public key. Use the value of encrypted_root_public_key output by
 *                                         R_SCE_TLS_RootCertificateVerify().
 * @param[in]  certificate                 Certificate bundle. (DER format)
 * @param[in]  certificate_length          Byte length of certificate bundle. (Maximum size is 2^31-1 byte)
 * @param[in]  signature                   Signature data for certificate bundle.
 *                                         (public_key_type 0: 256 bytes, 2: 64 bytes "r (256 bits) || s (256 bits)")
 * @param[in]  public_key_n_start_position Public key start byte position relative to address specified by parameter certificate.
 *                                         (public_key_type 0: n, 2: Qx)
 * @param[in]  public_key_n_end_position   Public key end byte position relative to address specified by parameter certificate.
 *                                         (public_key_type 0: n, 2: Qx)
 * @param[in]  public_key_e_start_position Public key start byte position relative to address specified by parameter certificate.
 *                                         (public_key_type 0: e, 2: Qy)
 * @param[in]  public_key_e_end_position   Public key end byte position relative to address specified by parameter certificate.
 *                                         (public_key_type 0: e, 2: Qy)
 * @param[out] encrypted_output_public_key Encrypted public key. Use this value as the encrypted_public_key parameter input to
 *                                         R_SCE_TLS_PreMasterSecretEncryptWithRSA2048() or R_SCE_TLS_ServerKeyExchangeVerify().
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 * @retval FSP_ERR_CRYPTO_SCE_FAIL              An internal error occurred.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_CertificateVerify (uint32_t   public_key_type,
                                       uint32_t * encrypted_input_public_key,
                                       uint8_t  * certificate,
                                       uint32_t   certificate_length,
                                       uint8_t  * signature,
                                       uint32_t   public_key_n_start_position,
                                       uint32_t   public_key_n_end_position,
                                       uint32_t   public_key_e_start_position,
                                       uint32_t   public_key_e_end_position,
                                       uint32_t * encrypted_output_public_key)
{
    uint32_t information[4] =
    {
        0
    };
    uint32_t certificate_length_sub  = 0;
    uint32_t certificate_length_sub2 = 0;
    uint32_t tmp_public_key_type     = 0;

    tmp_public_key_type     = change_endian_long(public_key_type);
    certificate_length_sub  = change_endian_long(certificate_length);
    certificate_length_sub2 = (certificate_length + 3) / 4;
    certificate_length_sub2 = change_endian_long(certificate_length_sub2);

    information[0] = change_endian_long(public_key_n_start_position);
    information[1] = change_endian_long(public_key_n_end_position);
    information[2] = change_endian_long(public_key_e_start_position);
    information[3] = change_endian_long(public_key_e_end_position);

    /* Casting uint32_t pointer is used for address. */
    return R_SCE_TlsCertificateVerificationSub(
        /* uint32_t *InData_Sel_PubKeyType,       */ &tmp_public_key_type,
        /* uint32_t *InData_PubKey,               */ encrypted_input_public_key,
        /* uint32_t *InData_TBSCertificate,       */ (uint32_t *) certificate,
        /* uint32_t *InData_TBSCertificateLength, */ &certificate_length_sub,
        /* uint32_t *InData_Signature,            */ (uint32_t *) signature,
        /* uint32_t *InData_TBSCertificatesInfo,  */ information,
        /* uint32_t length,                       */ certificate_length_sub2,
        /* uint32_t *OutData_PubKey);             */ encrypted_output_public_key);
}

/*******************************************************************************************************************//**
 * This API generates an encrypted ephemeral pre-master secret for use by the TLS cooperation function.
 *
 * @param[out] sce_pre_master_secret   Encrypted ephemeral pre-master secret data. Use this value as the sce_pre_master_secret parameter
 *                                     input to R_SCE_TLS_MasterSecretGenerate() or R_SCE_TLS_PreMasterSecretEncryptWithRSA2048().
 *                                     The data size is 20 words (80 bytes).
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_PreMasterSecretGenerateForRSA2048 (uint32_t * sce_pre_master_secret)
{
    return R_SCE_TlsGeneratePreMasterSecretSub(sce_pre_master_secret);
}

/*******************************************************************************************************************//**
 * This API generates an encrypted master secret for use by the TLS cooperation function.
 *
 * @param[in]     select_cipher_suite    Cipher suite selection.
 *                                       @arg 0: TLS_RSA_WITH_AES_128_CBC_SHA
 *                                       @arg 1: TLS_RSA_WITH_AES_256_CBC_SHA
 *                                       @arg 2: TLS_RSA_WITH_AES_128_CBC_SHA256
 *                                       @arg 3: TLS_RSA_WITH_AES_256_CBC_SHA256
 *                                       @arg 4: TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA256
 *                                       @arg 5: TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256
 *                                       @arg 6: TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256
 *                                       @arg 7: TLS_ECDHE_RSSA_WITH_AES_128_GCM_SHA256
 * @param[in]     sce_pre_master_secret  Encrypted ephemeral pre-master secret data. Use the value of sce_pre_master_secret output by
 *                                       R_SCE_TLS_PreMasterSecretGenerateForRSA2048() or R_SCE_TLS_PreMasterSecretGenerateForECC_secp256r1().
 * @param[in]     client_random          32-byte random number value reported by ClientHello.
 * @param[in]     server_random          32-byte random number value reported by ServerHello.
 * @param[out]    sce_master_secret      Encrypted ephemeral master secret data. Use this value as the sce_master_secret parameter input to
 *                                       R_SCE_TLS_SessionKeyGenerate() or R_SCE_TLS_VerifyDataGenerate().
 *                                       The data size is 20 words (80 bytes).
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 * @retval FSP_ERR_CRYPTO_SCE_FAIL              An internal error occurred.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_MasterSecretGenerate (uint32_t   select_cipher_suite,
                                          uint32_t * sce_pre_master_secret,
                                          uint8_t  * client_random,
                                          uint8_t  * server_random,
                                          uint32_t * sce_master_secret)
{
    uint32_t cipher_suite_sub = 0;

    cipher_suite_sub = change_endian_long(select_cipher_suite);

    return R_SCE_TlsGenerateMasterSecretSub(&cipher_suite_sub,
                                            sce_pre_master_secret,
                                       /* Casting uint32_t pointer is used for address. */
                                            (uint32_t *) (client_random),
                                            (uint32_t *) (server_random),
                                            sce_master_secret);
}

/*******************************************************************************************************************//**
 * This API encrypts a pre-master secret in RSA-2048 mode, using a public key from the input data, for use by the TLS cooperation function.
 *
 * @param[in]     encrypted_public_key        Encrypted public key data. Use the value of encrypted_output_public_key output by
 *                                            R_SCE_TLS_CertificateVerify(). The data size is 140 words (560 bytes).
 * @param[in]     sce_pre_master_secret       Encrypted ephemeral pre-master secret data, output by R_SCE_TLS_PreMasterSecretGenerateForRSA2048().
 * @param[out]    encrypted_pre_master_secret Pre-master secret data that was encrypted in RSA-2048 mode using public_key.
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 * @retval FSP_ERR_CRYPTO_SCE_FAIL              An internal error occurred.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_PreMasterSecretEncryptWithRSA2048 (uint32_t * encrypted_public_key,
                                                       uint32_t * sce_pre_master_secret,
                                                       uint8_t  * encrypted_pre_master_secret)
{
    return R_SCE_TlsEncryptPreMasterSecretSub(encrypted_public_key,
                                              sce_pre_master_secret,
                                       /* Casting uint32_t pointer is used for address. */
                                              (uint32_t *) encrypted_pre_master_secret);
}

/*******************************************************************************************************************//**
 * This API outputs TLS common keys for use by the TLS cooperation function.
 *
 * @param[in]     select_cipher_suite       Cipher suite selection.
 *                                          @arg 0: TLS_RSA_WITH_AES_128_CBC_SHA
 *                                          @arg 1: TLS_RSA_WITH_AES_256_CBC_SHA
 *                                          @arg 2: TLS_RSA_WITH_AES_128_CBC_SHA256
 *                                          @arg 3: TLS_RSA_WITH_AES_256_CBC_SHA256
 *                                          @arg 4: TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA256
 *                                          @arg 5: TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256
 *                                          @arg 6: TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256
 *                                          @arg 7: TLS_ECDHE_RSSA_WITH_AES_128_GCM_SHA256
 * @param[in]     sce_master_secret         Encrypted ephemeral master secret data. Use the value of sce_master_secret
 *                                          output by R_SCE_TLS_MasterSecretGenerate().
 * @param[in]     client_random             32-byte random number value reported by ClientHello.
 * @param[in]     server_random             32-byte random number value reported by ServerHello.
 * @param[in]     nonce_explicit            Nonce used by AES-128 GCM cipher suite. (select_cipher_suite = 6, 7: 8 bytes)
 * @param[out]    client_mac_wrapped_key    MAC wrapped key for client to server communication.
 * @param[out]    server_mac_wrapped_key    MAC wrapped key for server to client communication.
 * @param[out]    client_crypto_wrapped_key AES common wrapped key for client to server communication.
 * @param[out]    server_crypto_wrapped_key AES common wrapped key for server to client communication.
 * @param[in]     client_initial_vector     Nothing is output.
 * @param[in]     server_initial_vector     Nothing is output.
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 * @retval FSP_ERR_CRYPTO_SCE_FAIL              An internal error occurred.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_SessionKeyGenerate (uint32_t                     select_cipher_suite,
                                        uint32_t                   * sce_master_secret,
                                        uint8_t                    * client_random,
                                        uint8_t                    * server_random,
                                        uint8_t                    * nonce_explicit,
                                        sce_hmac_sha_wrapped_key_t * client_mac_wrapped_key,
                                        sce_hmac_sha_wrapped_key_t * server_mac_wrapped_key,
                                        sce_aes_wrapped_key_t      * client_crypto_wrapped_key,
                                        sce_aes_wrapped_key_t      * server_crypto_wrapped_key,
                                        uint8_t                    * client_initial_vector,
                                        uint8_t                    * server_initial_vector)
{
    FSP_PARAMETER_NOT_USED(client_initial_vector);
    FSP_PARAMETER_NOT_USED(server_initial_vector);

    fsp_err_t error_code   = FSP_SUCCESS;
    uint32_t  cipher_suite = 0;

    cipher_suite = change_endian_long(select_cipher_suite);

    /* Casting uint32_t pointer is used for address. */
    error_code = R_SCE_TlsGenerateSessionKeySub(
        /* uint32_t *InData_Sel_CipherSuite,            */ &cipher_suite,
        /* uint32_t *InData_MasterSecret,               */ sce_master_secret,
        /* uint32_t *InData_ClientRandom,               */ (uint32_t *) (client_random),
        /* uint32_t *InData_ServerRandom,               */ (uint32_t *) (server_random),
        /* uint32_t *InData_NonceExplicit,              */ (uint32_t *) (nonce_explicit),
        /* uint32_t *OutData_ClientMACKeyOperationCode, */ (uint32_t *) client_mac_wrapped_key->value,
        /* uint32_t *OutData_ServerMACKeyOperationCode, */ (uint32_t *) server_mac_wrapped_key->value,
        /* uint32_t *OutData_ClientEncKeyOperationCode, */ (uint32_t *) client_crypto_wrapped_key->value,
        /* uint32_t *OutData_ServerEncKeyOperationCode, */ (uint32_t *) server_crypto_wrapped_key->value,
        /* uint32_t OutLen);                            */ 0);

    if (FSP_SUCCESS == error_code)
    {
        if (SCE_TLS_RSA_WITH_AES_128_CBC_SHA == select_cipher_suite)
        {
            client_mac_wrapped_key->type    = SCE_KEY_INDEX_TYPE_HMAC_SHA1_FOR_TLS;
            server_mac_wrapped_key->type    = SCE_KEY_INDEX_TYPE_HMAC_SHA1_FOR_TLS;
            client_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_AES128_FOR_TLS;
            server_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_AES128_FOR_TLS;
        }
        else if (SCE_TLS_RSA_WITH_AES_256_CBC_SHA == select_cipher_suite)
        {
            client_mac_wrapped_key->type    = SCE_KEY_INDEX_TYPE_HMAC_SHA1_FOR_TLS;
            server_mac_wrapped_key->type    = SCE_KEY_INDEX_TYPE_HMAC_SHA1_FOR_TLS;
            client_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_AES256_FOR_TLS;
            server_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_AES256_FOR_TLS;
        }
        else if (SCE_TLS_RSA_WITH_AES_256_CBC_SHA256 == select_cipher_suite)
        {
            client_mac_wrapped_key->type    = SCE_KEY_INDEX_TYPE_HMAC_SHA256_FOR_TLS;
            server_mac_wrapped_key->type    = SCE_KEY_INDEX_TYPE_HMAC_SHA256_FOR_TLS;
            client_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_AES256_FOR_TLS;
            server_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_AES256_FOR_TLS;
        }
        else
        {
            /* These 5 cases are intentionally combined. */
            /* SCE_TLS_RSA_WITH_AES_128_CBC_SHA256 */
            /* SCE_TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA256 */
            /* SCE_TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256 */
            /* SCE_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256 */
            /* SCE_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256 */
            if ((SCE_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256 != select_cipher_suite) &&
                (SCE_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256 != select_cipher_suite))
            {
                /* These 3 cases are intentionally combined. */
                /* SCE_TLS_RSA_WITH_AES_128_CBC_SHA256 */
                /* SCE_TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA256 */
                /* SCE_TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256 */
                client_mac_wrapped_key->type = SCE_KEY_INDEX_TYPE_HMAC_SHA256_FOR_TLS;
                server_mac_wrapped_key->type = SCE_KEY_INDEX_TYPE_HMAC_SHA256_FOR_TLS;
            }

            client_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_AES128_FOR_TLS;
            server_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_AES128_FOR_TLS;
        }
    }
    else
    {
        client_mac_wrapped_key->type    = SCE_KEY_INDEX_TYPE_INVALID;
        server_mac_wrapped_key->type    = SCE_KEY_INDEX_TYPE_INVALID;
        client_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_INVALID;
        server_crypto_wrapped_key->type = SCE_KEY_INDEX_TYPE_INVALID;
    }

    return error_code;
}

/*******************************************************************************************************************//**
 * This API generates verify data for use by the TLS cooperation function.
 *
 * @param[in]     select_verify_data Client/server selection. (0: Generate verify data sent by client, 1: Generate verify data sent by server)
 * @param[in]     sce_master_secret  Encrypted ephemeral master secret data. Use the value of sce_master_secret output by R_SCE_TLS_MasterSecretGenerate().
 * @param[in]     hand_shake_hash    SHA-256 hash value for entire TLS handshake message.
 * @param[out]    verify_data        Verification data for Finished message.
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 * @retval FSP_ERR_CRYPTO_SCE_FAIL              An internal error occurred.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_VerifyDataGenerate (uint32_t   select_verify_data,
                                        uint32_t * sce_master_secret,
                                        uint8_t  * hand_shake_hash,
                                        uint8_t  * verify_data)
{
    uint32_t tmp_select_verify_data = 0;

    tmp_select_verify_data = change_endian_long(select_verify_data);

    /* Casting uint32_t pointer is used for address. */
    return R_SCE_TlsGenerateVerifyDataSub(
        /* uint32_t *InData_Sel_VerifyData, */ &tmp_select_verify_data,
        /* uint32_t *InData_MasterSecret,   */ sce_master_secret,
        /* uint32_t *InData_HandShakeHash,  */ (uint32_t *) (hand_shake_hash),
        /* uint32_t *OutData_VerifyData);   */ (uint32_t *) (verify_data));
}

/*******************************************************************************************************************//**
 * This API verifies a ServerKeyExchange signature, using the input public key data, for use by the TLS cooperation function.
 * If the signature is verified successfully, the ephemeral ECDH public key used by R_SCE_TLS_PreMasterSecretGenerateForECC_secp256r1()
 * is encrypted and output.
 *
 * @param[in]     public_key_type                     Public key type (0: RSA 2048-bit, 2: ECC P-256)
 * @param[in]     client_random                       32-byte random number value reported by ClientHello.
 * @param[in]     server_random                       32-byte random number value reported by ServerHello.
 * @param[in]     server_ephemeral_ecdh_public_key    Ephemeral ECDH public key (uncompressed format) received from server.
 *                                                    (0 padding (24 bits) || 04 (8 bits) || Qx (256 bits) || Qy (256 bits))
 * @param[in]     server_key_exchange_signature       ServerKeyExchange signature data. (public_key_type 0: 256 bytes, 2: 64 bytes)
 * @param[in]     encrypted_public_key                Encrypted public key for signature verification. Use the value of encrypted_output_public_key output by
 *                                                    R_SCE_TLS_CertificateVerify(). (public_key_type 0: 140 words (560 bytes), 2:24 words (96 bytes))
 * @param[out]    encrypted_ephemeral_ecdh_public_key Encrypted ephemeral ECDH public key used by R_SCE_TLS_PreMasterSecretGenerateForECC_secp256r1().
 *                                                    The data size is 24 words (96 bytes).
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 * @retval FSP_ERR_CRYPTO_SCE_FAIL              An internal error occurred.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_ServerKeyExchangeVerify (uint32_t   public_key_type,
                                             uint8_t  * client_random,
                                             uint8_t  * server_random,
                                             uint8_t  * server_ephemeral_ecdh_public_key,
                                             uint8_t  * server_key_exchange_signature,
                                             uint32_t * encrypted_public_key,
                                             uint32_t * encrypted_ephemeral_ecdh_public_key)
{
    uint32_t tmp_public_key_type = 0;
    uint32_t tmp_compless_type   = 0;

    tmp_public_key_type = change_endian_long(public_key_type);

    /* Casting uint32_t pointer is used for address. */
    return R_SCE_TlsServersEphemeralEcdhPublicKeyRetrievesSub(
        /* uint32_t *InData_Sel_PubKeyType,   */ &tmp_public_key_type,
        /* uint32_t *InData_ClientRandom,     */ (uint32_t *) client_random,
        /* uint32_t *InData_ServerRandom,     */ (uint32_t *) server_random,
        /* uint32_t *InData_Sel_CompressType, */ &tmp_compless_type,
        /* uint32_t *InData_SKE_Message,      */ (uint32_t *) server_ephemeral_ecdh_public_key,
        /* uint32_t *InData_SKE_Signature,    */ (uint32_t *) server_key_exchange_signature,
        /* uint32_t *InData_PubKey,           */ encrypted_public_key,
        /* uint32_t *OutData_EphemeralPubKey  */ encrypted_ephemeral_ecdh_public_key);
}

/*******************************************************************************************************************//**
 * This API generates an encrypted pre-master secret, using the input key data, for use by the TLS cooperation function.
 *
 * @param[in]     encrypted_public_key     Ephemeral ECDH public key. Use the value of encrypted_ephemeral_ecdh_public_key output by
 *                                         R_SCE_TLS_ServerKeyExchangeVerify().
 * @param[in]     tls_p256_ecc_wrapped_key Ephemeral ECC secret wrapped key. Use the value of tls_p256_ecc_wrapped_key output by
 *                                         R_SCE_TLS_ECC_secp256r1_EphemeralWrappedKeyPairGenerate().
 * @param[out]    sce_pre_master_secret    Encrypted ephemeral pre-master secret data. 16 words (64 bytes) of data is output.
 *
 * @retval FSP_SUCCESS                          Normal termination
 * @retval FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT A resource conflict occurred because a hardware resource needed
 *                                              by the processing routine was in use by another processing routine.
 * @retval FSP_ERR_CRYPTO_SCE_FAIL              An internal error occurred.
 *
 * @note The pre-run state is SCE Enabled State.
 *       After the function runs the state transitions to SCE Enabled State.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCE_TLS_PreMasterSecretGenerateForECC_secp256r1 (uint32_t                       * encrypted_public_key,
                                                             sce_tls_p256_ecc_wrapped_key_t * tls_p256_ecc_wrapped_key,
                                                             uint32_t                       * sce_pre_master_secret)
{
    return R_SCE_TlsGeneratePreMasterSecretWithEccP256KeySub(
        /* uint32_t *InData_PubKey,               */ encrypted_public_key,
        /* uint32_t *InData_KeyIndex,             */ tls_p256_ecc_wrapped_key->value,
        /* uint32_t *OutData_PreMasterSecretIndex */ sce_pre_master_secret);
}

/*******************************************************************************************************************//**
 * @} (end addtogroup SCE_PROTECTED)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/
