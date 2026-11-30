/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"
#include "r_sci_b_smci.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "SMCB" in ASCII. Used to determine if the control block is open. */
#define SCI_B_SMCI_OPEN                          (0x534D4342U)

#define SCI_B_SMCI_SCI_REG_SIZE                  (R_SCI_B1_BASE - R_SCI_B0_BASE)

/* The bit rate register is 8-bits, so the maximum value is 255. */
#define SCI_B_SMCI_BRR_MAX                       (255U)

/* Number of divisors in input clock calculation. */
#define SCI_B_SMCI_NUM_DIVISORS                  (4U)

#define SCI_B_SMCI_CSR_ERR_MASK                  (R_SCI_B0_CSR_PER_Msk | R_SCI_B0_CSR_ERS_Msk | \
                                                  R_SCI_B0_CSR_ORER_Msk)

/* SCI CFCLR register receiver error clear (parity, overflow, error signal) bits masks. */
#define SCI_B_SMCI_CFCLR_RCVR_ERR_MASK           (R_SCI_B0_CFCLR_PERC_Msk | R_SCI_B0_CFCLR_ORERC_Msk | \
                                                  R_SCI_B0_CFCLR_ERSC_Pos)
#define SCI_B_SMCI_100_PERCENT_X_1000            (100000)

#define SCI_B_SMCI_MAX_BAUD_RATE_ERROR_X_1000    (20000) /* 20 percent Error */

#define SCI_B_SMCI_S_LOOKUP_TABLE_ENTRIES        (8)

/***********************************************************************************************************************
 * Private constants
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef struct st_sci_b_smci_bcp_setting_const_t
{
    uint8_t  bcp : 3;
    uint16_t bit_clock_conversion_number_s; /* Number of base clock cycles S in a 1-bit data transfer,
                                             * referred to as S in HW Manual*/
} sci_b_smci_bcp_setting_const_t;

typedef struct st_sci_b_smci_ffmax_lut_const_t
{
    uint16_t f_value;
    uint32_t freq_max;
} sci_b_smci_ffmax_lut_const_t;

typedef enum e_smci_clock_conversion_ratio_s
{
    SMCI_CLOCK_CONVERSION_RATIO_32          = 0U, ///< 32 base clock cycles for 1-bit period
    SMCI_CLOCK_CONVERSION_RATIO_64          = 1U, ///< 64 base clock cycles for 1-bit period
    SMCI_CLOCK_CONVERSION_RATIO_93          = 2U, ///< 93 base clock cycles for 1-bit period
    SMCI_CLOCK_CONVERSION_RATIO_128         = 3U, ///< 128 base clock cycles for 1-bit period
    SMCI_CLOCK_CONVERSION_RATIO_186         = 4U, ///< 186 base clock cycles for 1-bit period
    SMCI_CLOCK_CONVERSION_RATIO_256         = 5U, ///< 256 base clock cycles for 1-bit period
    SMCI_CLOCK_CONVERSION_RATIO_372         = 6U, ///< 372 base clock cycles for 1-bit period
    SMCI_CLOCK_CONVERSION_RATIO_512         = 7U, ///< 512 base clock cycles for 1-bit period
    SMCI_CLOCK_CONVERSION_RATIO_UNSUPPORTED = 8U, ///< Unsupported Clock Cycles
} smci_clock_conversion_ratio_s_t;

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_sci_b_irqs_cfg(sci_b_smci_instance_ctrl_t * const p_ctrl, smci_cfg_t const * const p_cfg);
static void r_sci_b_smci_config_set(sci_b_smci_instance_ctrl_t * const p_ctrl,
                                    smci_transfer_mode_t             * p_transfer_mode_params);
static fsp_err_t r_sci_b_smci_brr_calculate(smci_speed_params_t const * const p_speed_params,
                                            uint32_t                          baud_rate_error_x_1000,
                                            sci_b_smci_baud_setting_t * const p_baud_setting);
static void r_sci_b_smci_baud_set(R_SCI_B0_Type                         * p_sci_reg,
                                  sci_b_smci_baud_setting_t const * const p_smci_baud_setting);

void sci_b_smci_rxi_isr(void);
void sci_b_smci_txi_isr(void);
void sci_b_smci_eri_isr(void);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/* Base Clock Cycles for 1-bit transfer period information (Smart Card mode) */

/* This is just a lookup table for S (which is different than F)*/

/* Base clock settings for Smart Card Interface mode
 * corresponds to the CCR2.BCP[2:0] bit settings described in the SCI section
 * of the relevant hardware manual. */
static const sci_b_smci_bcp_setting_const_t g_bit_clock_conversion_setting_lut[SCI_B_SMCI_S_LOOKUP_TABLE_ENTRIES] =
{
    {4U, 32 },
    {5U, 64 },
    {0U, 93 },
    {1U, 128},
    {2U, 186},
    {7U, 256},
    {6U, 372},
    {3U, 512}
};

/* This is "Table 7 — Fi and f (max.) Bits" & from ISO/IEC7816-3  Third edition
 * 2006-11-01".. NOTE only the F values that can yield at last one possible supported
 * S value are listed. */
static const sci_b_smci_ffmax_lut_const_t g_f_value_lut[SMCI_CLOCK_CONVERSION_INTEGER_MAX] =
{
    [0]  = {372,  4000000       },
    [1]  = {372,  5000000       },
    [2]  = {0,    0             },     /* there is no value of the associated f value (558) that the SMCI hardware will support*/
    [3]  = {744,  8000000       },
    [4]  = {1116, 1200000       },
    [5]  = {1488, 1600000       },
    [6]  = {1860, 2000000       },
    [7]  = {0,    0             },
    [8]  = {0,    0             },
    [9]  = {512,  5000000       },
    [10] = {768,  7500000       },
    [11] = {1024, 10000000      },
    [12] = {1536, 15000000      },
    [13] = {2048, 20000000      },
    [14] = {0,    0             },
    [15] = {0,    0             }
};

static const uint8_t g_d_value_lut[SMCI_BAUDRATE_ADJUSTMENT_INTEGER_MAX] =
{
    [0]  = 0,
    [1]  = 1,
    [2]  = 2,
    [3]  = 4,
    [4]  = 8,
    [5]  = 16,
    [6]  = 32,
    [7]  = 64,
    [8]  = 12,
    [9]  = 20,
    [10] = 0,
    [11] = 0,
    [12] = 0,
    [13] = 0,
    [14] = 0,
    [15] = 0
};

/* This is the divisor 2^(2n+1) as defined in Table "Relationship between N setting in BRR and bit rate B"
 * in the SCI section of the relevant hardware manual. */
static const uint8_t g_clock_div_setting[SCI_B_SMCI_NUM_DIVISORS] =
{
    2U,
    8U,
    32U,
    128U
};

/* SMCI on SCI_B HAL API mapping for SMCI interface */
const smci_api_t g_smci_on_sci_b =
{
    .open            = R_SCI_B_SMCI_Open,
    .close           = R_SCI_B_SMCI_Close,
    .write           = R_SCI_B_SMCI_Write,
    .read            = R_SCI_B_SMCI_Read,
    .transferModeSet = R_SCI_B_SMCI_TransferModeSet,
    .baudSet         = R_SCI_B_SMCI_BaudSet,
    .statusGet       = R_SCI_B_SMCI_StatusGet,
    .clockControl    = R_SCI_B_SMCI_ClockControl,
    .callbackSet     = R_SCI_B_SMCI_CallbackSet,
};

/*******************************************************************************************************************//**
 * @addtogroup SCI_B_SMCI
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Configures the Smart Card Interface driver based on the input configurations. The interface stays in the clock-off
 * state without enabling reception at the end of this function. ISO7816-3 default communication parameters are used to
 * initialize SMCI port speed and parameters, as the ATR message is always sent in that format. Only if Inverse convention is
 * expected should the transfer mode be changed after reset.  Implements @ref smci_api_t::open
 *
 * @param[in,out]  p_api_ctrl               Pointer to SMCI control block that is to be opened
 * @param[in] p_cfg                        Pointer to the config structure that shall be used to set parameters of the SMCI
 *                                         baud calculations needed to be have done and set into
 *                                         p_cfg->p_extend->p_smci_baud_setting
 *
 * @retval  FSP_SUCCESS                    Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to SMCI control block or configuration structure is NULL.
 * @retval  FSP_ERR_IP_CHANNEL_NOT_PRESENT The requested channel does not exist on this MCU.
 * @retval  FSP_ERR_ALREADY_OPEN           Control block has already been opened or channel is being used by another
 *                                         instance. Call close() then open() to reconfigure.
 *
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                               return codes.
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_Open (smci_ctrl_t * const p_api_ctrl, smci_cfg_t const * const p_cfg)
{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;
    smci_transfer_mode_t         comm_params;
    sci_b_smci_extended_cfg_t  * p_ext;

#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)

    /* Check parameters. */
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_cfg);

    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN != p_ctrl->open, FSP_ERR_ALREADY_OPEN);

    FSP_ASSERT(p_cfg->rxi_irq >= 0);
    FSP_ASSERT(p_cfg->txi_irq >= 0);
    FSP_ASSERT(p_cfg->eri_irq >= 0);
#endif

    p_ext = (sci_b_smci_extended_cfg_t *) p_cfg->p_extend;

#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_cfg->p_callback);
    FSP_ASSERT(p_ext);
    FSP_ASSERT(p_ext->p_smci_baud_setting);

    /* Make sure this channel exists. */
    FSP_ERROR_RETURN(BSP_FEATURE_SCI_CHANNELS_MASK & (1U << p_cfg->channel), FSP_ERR_IP_CHANNEL_NOT_PRESENT);
#endif

    p_ctrl->p_reg = ((R_SCI_B0_Type *) (R_SCI_B0_BASE + (SCI_B_SMCI_SCI_REG_SIZE * p_cfg->channel)));
    p_ctrl->p_cfg = p_cfg;

    p_ctrl->p_callback        = p_cfg->p_callback;
    p_ctrl->p_context         = p_cfg->p_context;
    p_ctrl->p_callback_memory = NULL;

    comm_params.protocol   = SMCI_PROTOCOL_TYPE_T0;
    comm_params.convention = SMCI_CONVENTION_TYPE_DIRECT;
    comm_params.gsm_mode   = false;

    /* Configure the interrupts. */
    r_sci_b_irqs_cfg(p_ctrl, p_cfg);

    /* Enable the SCI channel. */
    R_BSP_MODULE_START(FSP_IP_SCI, p_cfg->channel);

    /* Initialize registers as defined in section "Example flow of SCI initialization in smart card interface mode"
     * in the SCI section of the relevant hardware manual. */
    r_sci_b_smci_config_set(p_ctrl, &comm_params);

    p_ctrl->p_tx_src          = NULL;
    p_ctrl->tx_src_bytes      = 0U;
    p_ctrl->p_rx_dest         = NULL;
    p_ctrl->rx_dest_bytes     = 0;
    p_ctrl->rx_bytes_received = 0;

    /* NOTE: Receiver and its interrupt are enabled at clock out. */
    R_BSP_IrqEnable(p_ctrl->p_cfg->rxi_irq);
    R_BSP_IrqEnable(p_ctrl->p_cfg->eri_irq);

    /* NOTE: Transmitter and its interrupt are enabled in SCI_B_SMCI_Write(). */
    R_BSP_IrqEnable(p_ctrl->p_cfg->txi_irq);

    /* Apply new baud rate register settings. */
    r_sci_b_smci_baud_set(p_ctrl->p_reg, p_ext->p_smci_baud_setting);

    p_ctrl->open       = SCI_B_SMCI_OPEN;
    p_ctrl->smci_state = SMCI_STATE_IDLE_CLOCK_OFF;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Transmits user specified number of bytes from the source buffer pointer. Implements @ref smci_api_t::write
 *
 * @param[in,out]  p_api_ctrl             Pointer to SMCI control block that is to be opened
 * @param[in]     p_src                  Pointer to buffer that will be written out
 * @param[in]     bytes                  Number of bytes to be transferred
 *
 * @retval  FSP_SUCCESS                  Data transmission started successfully.
 * @retval  FSP_ERR_ASSERTION            Pointer to SMCI control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened
 * @retval  FSP_ERR_IN_USE               A SMCI transmission is in progress
 *
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                               return codes.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_Write (smci_ctrl_t * const p_api_ctrl, uint8_t const * const p_src, uint32_t const bytes)
{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;
    uint32_t ccr0;
#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_src);
    FSP_ASSERT(0U != bytes);
    FSP_ERROR_RETURN(0U == p_ctrl->tx_src_bytes, FSP_ERR_IN_USE);
    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    ccr0 = p_ctrl->p_reg->CCR0;

    /* Disable the receiver and enable the receiver. */
    ccr0               &= (uint32_t) ~(R_SCI_B0_CCR0_RE_Msk | R_SCI_B0_CCR0_RIE_Msk);
    ccr0               |= R_SCI_B0_CCR0_TE_Msk;
    p_ctrl->p_reg->CCR0 = ccr0;

    /* The FIFO is not used, so the first write will be done from this function. Subsequent writes will be done
     * from txi_isr */
    p_ctrl->tx_src_bytes = bytes - 1;
    p_ctrl->p_tx_src     = p_src + 1;

    p_ctrl->smci_state = SMCI_STATE_TX_PROGRESSING;

    /* Enable the TX interrupt before putting data in TDR also enable RIE as it enables the error interrupts
     * that may occur. */
    p_ctrl->p_reg->CCR0  |= (uint32_t) (R_SCI_B0_CCR0_TIE_Msk | R_SCI_B0_CCR0_RIE_Msk);
    p_ctrl->p_reg->TDR_BY = (*p_src);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Receives user specified number of bytes into destination buffer pointer. Receiving is done at the isr level as
 *  there is no FIFO.  If 0 is passed in as the length, reception will always invoke the user callback.
 * Implements @ref smci_api_t::read
 *
 * @param[in,out]  p_api_ctrl             Pointer to SMCI control block that is to be opened
 * @param[in,out] p_dest                  Pointer to the buffer top be read into
 * @param[in] bytes                      Number of bytes to copy from the SMCI receive register
 *
 * @retval  FSP_SUCCESS                  Data reception successfully ends.
 * @retval  FSP_ERR_ASSERTION            Pointer to SMCI control block or read buffer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened
 * @retval  FSP_ERR_IN_USE               A previous read operation is still in progress.
 *
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                               return codes.
 *
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_Read (smci_ctrl_t * const p_api_ctrl, uint8_t * const p_dest, uint32_t const bytes)
{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;
#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT((p_dest) || (bytes == 0));
    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((bytes == 0) || (0U == p_ctrl->rx_dest_bytes - p_ctrl->rx_bytes_received), FSP_ERR_IN_USE);
#endif
    if (0 == bytes)                    /* 0 bytes indicate a reset of the read states */
    {
        p_ctrl->smci_state = SMCI_STATE_TX_RX_IDLE;
    }

#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ERROR_RETURN((SMCI_STATE_TX_RX_IDLE == p_ctrl->smci_state), FSP_ERR_IN_USE);
#endif

    /* Transmit and receive interrupts must be disabled to start with */
    /* disable transmit. */
    p_ctrl->p_reg->CCR0 &= (uint32_t) ~(R_SCI_B0_CCR0_TIE_Msk | R_SCI_B0_CCR0_TE_Msk | R_SCI_B0_CCR0_RIE_Msk);

    /* Save the destination address and size for use in rxi_isr. */
    p_ctrl->p_rx_dest         = p_dest;
    p_ctrl->rx_dest_bytes     = bytes;
    p_ctrl->rx_bytes_received = 0;

    /* Enable receiver and its interrupt */
    p_ctrl->p_reg->CCR0 |= (R_SCI_B0_CCR0_RIE_Msk | R_SCI_B0_CCR0_RE_Msk);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the settings of block transfer mode and data transfer convention. The CCR3 and CCR1 registers
 * will be set according to the input arguments of protocol type, data convention type, and mode.
 * Implements @ref smci_api_t::transferModeSet
 *
 * @param[in,out] p_api_ctrl             Pointer to SMCI control block that is to be modified
 * @param[in]    p_transfer_mode_params Pointer to SMCI settings like protocol, convention, and gsm_mode
 *
 * @warning This terminates any in-progress transmission and reception.
 *
 * @retval  FSP_SUCCESS                  Transfer mode and data transfer direction was successfully changed.
 * @retval  FSP_ERR_IN_USE               Unable to change transfer mode as device has clock off or is actively RX or TX
 * @retval  FSP_ERR_ASSERTION            Null pointer was passed as a parameter
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened
 *
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                               return codes.
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_TransferModeSet (smci_ctrl_t * const                p_api_ctrl,
                                        smci_transfer_mode_t const * const p_transfer_mode_params)

{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;

#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)

    /* Check parameters. */
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_transfer_mode_params);

    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    FSP_ERROR_RETURN((SMCI_STATE_IDLE_CLOCK_OFF == p_ctrl->smci_state) ||
                     (SMCI_STATE_TX_RX_IDLE == p_ctrl->smci_state),
                     FSP_ERR_IN_USE);
#endif

    /* Save CCR0 configurations except transmit interrupts. Resuming transmission after reconfiguring transfer mode is
     * not supported. */
    uint32_t preserved_ccr0 = p_ctrl->p_reg->CCR0 &
                              (uint32_t) ~((R_SCI_B0_CCR0_TIE_Msk) | (R_SCI_B0_CCR0_TE_Msk));

    /* If TX and RX arent disable writing to speed and mode registers wont occure according to datasheet. */
    p_ctrl->p_reg->CCR0 = preserved_ccr0 & (uint32_t) ~(R_SCI_B0_CCR0_TE_Msk | R_SCI_B0_CCR0_RE_Msk);
    p_ctrl->p_tx_src    = NULL;

    uint32_t ccr1 = 0;
    uint32_t ccr3 = 0;

    ccr1 = p_ctrl->p_reg->CCR1;
    ccr3 = p_ctrl->p_reg->CCR3;

    /* Enable parity for SMCI mode. */
    ccr1 |= (uint32_t) (R_SCI_B0_CCR1_PE_Msk);

    if (SMCI_PROTOCOL_TYPE_T1 == p_transfer_mode_params->protocol)
    {
        ccr3 |= (uint32_t) (SMCI_PROTOCOL_TYPE_T1 << R_SCI_B0_CCR3_BLK_Pos);
    }
    else
    {
        ccr3 &= (uint32_t) (~(SMCI_PROTOCOL_TYPE_T1 << R_SCI_B0_CCR3_BLK_Pos));
    }

    if (SMCI_CONVENTION_TYPE_DIRECT == p_transfer_mode_params->convention)
    {
        ccr1 &= (uint32_t) (~R_SCI_B0_CCR1_PM_Msk);
        ccr3 &= (uint32_t) (~R_SCI_B0_CCR3_SINV_Msk);
        ccr3 |= R_SCI_B0_CCR3_LSBF_Msk;
    }
    else if (SMCI_CONVENTION_TYPE_INVERSE == p_transfer_mode_params->convention)
    {
        ccr1 |= R_SCI_B0_CCR1_PM_Msk;
        ccr3 |= R_SCI_B0_CCR3_SINV_Msk;
        ccr3 &= (uint32_t) (~R_SCI_B0_CCR3_LSBF_Msk);
    }
    else
    {
        /* Unhandled convention type. */
    }

    /* Save off and set the GSM mode. */
    if (true == p_transfer_mode_params->gsm_mode)
    {
        ccr3 |= (uint32_t) (R_SCI_B0_CCR3_GM_Msk);
    }
    else
    {
        ccr3 &= (uint32_t) (~R_SCI_B0_CCR3_GM_Msk);
    }

    p_ctrl->p_reg->CCR3  = ccr3;
    p_ctrl->p_reg->CCR1  = ccr1;
    p_ctrl->p_reg->CCR1 &= (uint32_t) ~(R_SCI_B0_CCR1_SPB2IO_Msk | R_SCI_B0_CCR1_RINV_Msk | R_SCI_B0_CCR1_TINV_Msk);

    /* Restore all settings except transmit enable interrupts. */
    /* Keep the receiver on, thats the normal idle state. */
    p_ctrl->p_reg->CCR0 = (preserved_ccr0 | R_SCI_B0_CCR0_RE_Msk | R_SCI_B0_CCR0_RIE_Msk);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the baud rate and clock output. p_baud_setting is a pointer to a sci_b_smci_baud_setting_t structure that needs
 * to have already been filled by R_SCI_B_SMCI_BaudCalculate
 * Implements @ref smci_api_t::baudSet
 *
 * @warning This terminates any in-progress transmission.
 *
 * @param[in,out] p_api_ctrl              Pointer to SMCI control block that is to be modified
 * @param[in]    p_baud_setting          Pointer to baud setting information to be written to the SMCI hardware registers
 *
 * @retval  FSP_SUCCESS                  Baud rate was successfully changed.
 * @retval  FSP_ERR_ASSERTION            Pointer to SMCI control block or p_baud_setting is NUL
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened
 * @retval  FSP_ERR_INVALID_ARGUMENT     The p_baud_setting does not seem to be set correctly
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_BaudSet (smci_ctrl_t * const p_api_ctrl, void const * const p_baud_setting)
{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;

#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)

    /* Check parameters. */
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_baud_setting);
    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(((sci_b_smci_baud_setting_t *) p_baud_setting)->ccr2_clock_bits != 0, FSP_ERR_INVALID_ARGUMENT);
#endif

    /* Save SCR configurations except transmit interrupts. Resuming transmission after reconfiguring baud settings is
     * not supported. */
    uint32_t preserved_scr_smci = p_ctrl->p_reg->CCR0 & (uint32_t) ~(R_SCI_B0_CCR0_TIE_Msk);

    /* If TX and RX arent disable writing to speed and mode registers wont occure according to datasheet*/
    p_ctrl->p_reg->CCR0 = preserved_scr_smci & (uint32_t) ~(R_SCI_B0_CCR0_TE_Msk | R_SCI_B0_CCR0_RE_Msk);

    p_ctrl->p_tx_src = NULL;

    /* Apply new baud rate register settings. */
    r_sci_b_smci_baud_set(p_ctrl->p_reg, p_baud_setting);

    /* Restore all settings except transmit enable interrupts. */
    /*  Keep the receiver on, thats the normal idle state */
    p_ctrl->p_reg->CCR0 = (preserved_scr_smci | R_SCI_B0_CCR0_RE_Msk | R_SCI_B0_CCR0_RIE_Msk);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Provides the state of the driver and the # of bytes received since read was called
 * Implements @ref smci_api_t::statusGet
 *
 * @param[in]  p_api_ctrl     Pointer to SMCI control block of this SMCI instance
 * @param[out] p_status       Pointer structure that will be filled in with status info
 *
 * @retval  FSP_SUCCESS                  Information stored in provided p_info.
 * @retval  FSP_ERR_ASSERTION            Pointer to SMCI control block, or info structure is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_StatusGet (smci_ctrl_t * const p_api_ctrl, smci_status_t * const p_status)
{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;

#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)
    FSP_PARAMETER_NOT_USED(p_api_ctrl);
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_status);
    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_status->smci_state = p_ctrl->smci_state;

    /* The number of bytes received. */
    p_status->bytes_recvd = p_ctrl->rx_bytes_received;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enable or disable the clock signal that is provided by interface the baud rate. When the clock is enabled, reception
 * is enabled at the end of this function. Clock output control as defined in "Clock Output Control" of
 * "Operation in Smart Card Interface Mode" in the SCI section of the relevant hardware manual.
 * Implements @ref smci_api_t::clockControl
 *
 * @warning This terminates any in-progress transmission and reception.
 *
 * @param[in,out]  p_api_ctrl             Pointer to SMCI control block
 * @param[in]     clock_enable           true=Enable or false=disable the Smart Card Interface clock
 *
 * @retval  FSP_SUCCESS                  Clock output setting was successfully changed.
 * @retval  FSP_ERR_ASSERTION            Pointer to SMCI control block is NULL
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened
 * @retval  FSP_ERR_INVALID_MODE         Clock cannot be disabled if GSM mode isnt active
 *
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_ClockControl (smci_ctrl_t * const p_api_ctrl, bool clock_enable)
{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;
    uint32_t smci_temp;
#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)

    /* Check parameters. */
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);

    /* Only allow clock off in GSM Mode. */
    if (clock_enable == false)
    {
        FSP_ERROR_RETURN((1 == p_ctrl->p_reg->CCR3_b.GM), FSP_ERR_INVALID_MODE);
    }
#endif
    smci_temp = p_ctrl->p_reg->CCR0;

    /* Clock Enable control bit can be written only when TE=0 and RE=0
     * The setting of RIE and TIE are reset because resuming reception or transmission after clock state change is not supported */
    p_ctrl->p_reg->CCR0 = smci_temp & (uint32_t) ~(R_SCI_B0_CCR0_RE_Msk |
                                                   R_SCI_B0_CCR0_TE_Msk | R_SCI_B0_CCR0_RIE_Msk |
                                                   R_SCI_B0_CCR0_TIE_Msk);

    /* If TCLK is slower than the bus clock, then wait for the internal state to be updated (See
     * "Notes regarding register access when operation clock (TCLK) is slower than bus clock (PCLK)"
     * in the SCI section of the relevant hardware manual.) */
    FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->CESR, 0U);

    if (clock_enable)
    {
        /* Set output clock. */
        p_ctrl->p_reg->CCR3_b.CKE = 1;

        /* Enable received transfer as default */
        p_ctrl->p_reg->CCR0 |= (uint32_t) (R_SCI_B0_CCR0_RIE_Msk | R_SCI_B0_CCR0_RE_Msk);
        p_ctrl->p_reg->CCR0 &= (uint32_t) ~(R_SCI_B0_CCR0_TIE_Msk | R_SCI_B0_CCR0_TE_Msk);

        /* Wait until interanl state of RE is 1 as it takes some time for the state to be reflected internally after
         * rewriting the control register. See "CESR : Communication Enable Status Register" description
         * in the SCI section of the relevant hardware manual. */
        FSP_HARDWARE_REGISTER_WAIT(p_ctrl->p_reg->CESR_b.RIST, 1U);

        /* Indicate we are ready to transmit. */
        p_ctrl->smci_state = SMCI_STATE_TX_RX_IDLE;
    }
    else
    {
        /* Stop the clock. */
        p_ctrl->p_reg->CCR3_b.CKE = 0;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 * Implements smci_api_t::callbackSet
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_NO_CALLBACK_MEMORY   p_callback is non-secure and p_callback_memory is either secure or NULL.
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_CallbackSet (smci_ctrl_t * const          p_api_ctrl,
                                    void (                     * p_callback)(smci_callback_args_t *),
                                    void * const                 p_context,
                                    smci_callback_args_t * const p_callback_memory)
{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;

#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_callback);
    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

#if BSP_TZ_SECURE_BUILD

    /* Get security state of p_callback */
    bool callback_is_secure =
        (NULL == cmse_check_address_range((void *) p_callback, sizeof(void *), CMSE_AU_NONSECURE));

 #if SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE

    /* In secure projects, p_callback_memory must be provided in non-secure space if p_callback is non-secure */
    smci_callback_args_t * const p_callback_memory_checked = cmse_check_pointed_object(p_callback_memory,
                                                                                       CMSE_AU_NONSECURE);
    FSP_ERROR_RETURN(callback_is_secure || (NULL != p_callback_memory_checked), FSP_ERR_NO_CALLBACK_MEMORY);
 #endif
#endif

    /* Store callback and context */
#if BSP_TZ_SECURE_BUILD
    p_ctrl->p_callback = callback_is_secure ? p_callback :
                         (void (*)(smci_callback_args_t *))cmse_nsfptr_create(p_callback);
#else
    p_ctrl->p_callback = p_callback;
#endif
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Aborts any in progress transfers. Disables interrupts, receiver, and transmitter.
 * Implements @ref smci_api_t::close
 *
 * @param[in]  p_api_ctrl            Pointer to SMCI control block that is reqested to close
 *
 * @retval  FSP_SUCCESS              Channel successfully closed.
 * @retval  FSP_ERR_ASSERTION        Pointer to SMCI control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_Close (smci_ctrl_t * const p_api_ctrl)
{
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) p_api_ctrl;
#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ERROR_RETURN(SCI_B_SMCI_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Mark the channel not open so other APIs cannot use it. */
    p_ctrl->open = 0U;

    /* Disable interrupts, receiver, and transmitter. Disable baud clock output.*/
    p_ctrl->p_reg->CCR0 = 0U;

    /* Disable reception irqs. */
    R_BSP_IrqDisable(p_ctrl->p_cfg->rxi_irq);
    R_BSP_IrqDisable(p_ctrl->p_cfg->eri_irq);

    /* Disable transmission irqs. */
    R_BSP_IrqDisable(p_ctrl->p_cfg->txi_irq);

    /* Enter module stop mode. */
    R_BSP_MODULE_STOP(FSP_IP_SCI, p_ctrl->p_cfg->channel);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Calculates baud rate register settings. Evaluates and determines the best possible settings set to the baud rate
 * related registers. And then updates the SCI registers.
 *
 * @param[in]  p_speed_params            structure including speed defining paramets, baud, F, D, and max frequency
 * @param[in]  baud_rate_error_x_1000    &lt;baud_rate_percent_error&gt; x 1000 required for module to function.
 *                                       Absolute max baud_rate_error is 20000 (20%) according to the ISO spec.
 * @param[out] p_baud_setting            Baud setting information stored here if successful
 *
 * @retval     FSP_SUCCESS               Baud rate setting calculation successful
 * @retval     FSP_ERR_ASSERTION         p_speed params or p_baud is a null pointer
 * @retval     FSP_ERR_INVALID_ARGUMENT  Baud rate is '0', freq is '0', or error in
 *                                       calculated baud rate is larger than 20%.
 **********************************************************************************************************************/
fsp_err_t R_SCI_B_SMCI_BaudCalculate (smci_speed_params_t const * const p_speed_params,
                                      uint32_t                          baud_rate_error_x_1000,
                                      void * const                      p_baud_setting)
{
    sci_b_smci_baud_setting_t * p_baud = (sci_b_smci_baud_setting_t *) p_baud_setting;

#if (SCI_B_SMCI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_speed_params);
    FSP_ERROR_RETURN((0U != p_speed_params->baudrate), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((0U != g_f_value_lut[p_speed_params->fi].freq_max), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(SCI_B_SMCI_MAX_BAUD_RATE_ERROR_X_1000 > baud_rate_error_x_1000, FSP_ERR_INVALID_ARGUMENT);
    FSP_ASSERT(p_baud);
#endif

    fsp_err_t err;

    /* Update the SCI baudrate registers configuration. The TE, RE should be set to 0 prior to this step. */
    err = r_sci_b_smci_brr_calculate(p_speed_params, baud_rate_error_x_1000, p_baud);

    if (FSP_SUCCESS != err)
    {
        p_baud->computed_baud_rate = 0;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup SCI_B_SMCI)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Sets interrupt priority and initializes vector info for all interrupts.
 *
 * @param[in]  p_ctrl                    Pointer to SMCI control block
 * @param[in]  p_cfg                     Pointer to SMCI specific configuration structure
 **********************************************************************************************************************/
static void r_sci_b_irqs_cfg (sci_b_smci_instance_ctrl_t * const p_ctrl, smci_cfg_t const * const p_cfg)
{
    R_BSP_IrqCfg(p_cfg->eri_irq, p_cfg->eri_ipl, p_ctrl);
    R_BSP_IrqCfg(p_cfg->rxi_irq, p_cfg->rxi_ipl, p_ctrl);
    R_BSP_IrqCfg(p_cfg->txi_irq, p_cfg->txi_ipl, p_ctrl);
}

/*******************************************************************************************************************//**
 * computes the brr register value required for the given input params
 * @param[in] p_speed_params              Pointer to structure containing etu definition params
 * @param[in] baud_rate_error_x_1000      Allowable baud rate error
 * @param[out] p_baud_setting              Pointer to structure containing computed values to achieve baud/error rate
 *
 * @retval  FSP_SUCCESS                  Register settings updated in provided p_baud_setting
 * @retval  FSP_ERR_INVALID_ARGUMENT     Cant achieve output etu/freq with given params
 **********************************************************************************************************************/
static fsp_err_t r_sci_b_smci_brr_calculate (smci_speed_params_t const * const p_speed_params,
                                             uint32_t                          baud_rate_error_x_1000,
                                             sci_b_smci_baud_setting_t * const p_baud_setting)
{
    uint32_t max_baudrate    = 0U;
    uint32_t actual_baudrate = 0U;
    int32_t  hit_bit_err     = SCI_B_SMCI_100_PERCENT_X_1000;
    uint32_t divisor         = 0U;
    uint32_t f_value         = 0U;
    uint32_t freq_hz;
#if BSP_FEATURE_SCI_HAS_CLOCK
    freq_hz = R_FSP_SciClockHzGet();
#else
    freq_hz = R_FSP_SystemClockHzGet(BSP_FEATURE_SCI_CLOCK);
#endif
    int32_t  err_divisor     = 0;
    int32_t  bit_err         = 0;
    uint32_t temp_brr        = 0;
    uint32_t s_value         = 0U;
    uint32_t s_index         = 0;
    uint32_t target_baudrate = 0U;

    target_baudrate = p_speed_params->baudrate;

    /* Find the best BRR (bit rate register) value in Smart Card mode */

    /* First determine if we can get to the spec'd baudrate withe params given */
    f_value = (uint32_t) g_f_value_lut[p_speed_params->fi].f_value;

    max_baudrate = (g_d_value_lut[p_speed_params->di] * g_f_value_lut[p_speed_params->fi].freq_max) / f_value;

    s_value = f_value / g_d_value_lut[p_speed_params->di];
    if (target_baudrate > max_baudrate)
    {
        /* Error out if the parameters supplied will not allow the baud rate generated to be within error range */
        FSP_ERROR_RETURN(((((target_baudrate - max_baudrate) * 100000) / max_baudrate) < baud_rate_error_x_1000),
                         FSP_ERR_INVALID_ARGUMENT);
        target_baudrate = max_baudrate;
    }

    /* Validate that a S value for the  given F and D exists on the SMCI hardware */
    /* find the S value that corresponds, from our look up table */
    while ((s_index < SCI_B_SMCI_S_LOOKUP_TABLE_ENTRIES) &&
           (s_value != g_bit_clock_conversion_setting_lut[s_index].bit_clock_conversion_number_s))
    {
        s_index++;
    }

    FSP_ERROR_RETURN((s_index != SCI_B_SMCI_S_LOOKUP_TABLE_ENTRIES), FSP_ERR_INVALID_ARGUMENT);

    for (uint32_t cks_value = 0U;
         cks_value < (SCI_B_SMCI_NUM_DIVISORS) && (hit_bit_err > ((int32_t) baud_rate_error_x_1000));
         cks_value++)
    {
        /* This is the based on smci brr setting as defined in "Relationship between N setting in BRR and bit rate B"
         * in the SCI section of the relevant hardware manual */
        divisor = (uint32_t) g_clock_div_setting[cks_value] * target_baudrate *
                  s_value;
        temp_brr = freq_hz / divisor;

        if (temp_brr <= (SCI_B_SMCI_BRR_MAX + 1U))
        {
            if (temp_brr > 0U)
            {
                temp_brr -= 1U;

                /* Calculate the bit rate error. The formula is as follows:
                 *  bit rate error[%] = {(PCLK / (baud * div_coefficient * (BRR + 1)) - 1} x 100
                 *  calculates bit rate error[%] to three decimal places
                 */
                err_divisor = (int32_t) (divisor * (temp_brr + 1U));

                /* Promoting to 64 bits for calculation, but the final value can never be more than 32 bits, as
                 * described below, so this cast is safe.
                 *    1. (temp_brr + 1) can be off by an upper limit of 1 due to rounding from the calculation:
                 *       freq_hz / divisor, or:
                 *       freq_hz / divisor <= (temp_brr + 1) < (freq_hz / divisor) + 1
                 *    2. Solving for err_divisor:
                 *       freq_hz <= err_divisor < freq_hz + divisor
                 *    3. Solving for bit_err:
                 *       0 >= bit_err >= (freq_hz * 100000 / (freq_hz + divisor)) - 100000
                 *    4. freq_hz >= divisor (or temp_brr would be -1 and we would never enter this while loop), so:
                 *       0 >= bit_err >= 100000 / freq_hz - 100000
                 *    5. Larger frequencies yield larger bit errors (absolute value).  As the frequency grows,
                 *       the bit_err approaches -100000, so:
                 *       0 >= bit_err >= -100000
                 *    6. bit_err is between -100000 and 0.  This entire range fits in an int32_t type, so the cast
                 *       to (int32_t) is safe.
                 */
                bit_err = (int32_t) (((((int64_t) freq_hz) * SCI_B_SMCI_100_PERCENT_X_1000) /
                                      err_divisor) - SCI_B_SMCI_100_PERCENT_X_1000);

                /* Bit error will always be > 0 because we are effectively rouding down brr, so we dont need to
                 *  do absolute value */

                actual_baudrate =
                    (uint32_t) (freq_hz /
                                (g_clock_div_setting[cks_value] * s_value *
                                 (temp_brr + 1U)));

                /* If the absolute value of the bit rate error is less than the previous lowest absolute value of
                 * bit rate error, then store these settings as the best value.
                 */
                if (bit_err < hit_bit_err)
                {
                    /* Look up the settings based on the s_index we found above. */
                    {
                        p_baud_setting->ccr2_clock_bits_b.bcp = g_bit_clock_conversion_setting_lut[s_index].bcp;
                        p_baud_setting->ccr2_clock_bits_b.cks = (uint32_t) (cks_value & 3);
                        p_baud_setting->ccr2_clock_bits_b.brr = (uint8_t) temp_brr;
                        hit_bit_err = bit_err;
                    }
                }
            }
        }
    }

    p_baud_setting->computed_baud_rate = actual_baudrate;
    FSP_ERROR_RETURN((p_baud_setting->ccr2_clock_bits_b.brr > 0), FSP_ERR_INVALID_ARGUMENT);

    /* Return an error if the percent error is larger than the maximum percent error allowed for this instance */
    FSP_ERROR_RETURN((hit_bit_err <= (int32_t) baud_rate_error_x_1000), FSP_ERR_INVALID_ARGUMENT);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Changes baud rate based on predetermined register settings.
 *
 * @param[in]  p_sci_reg       Base pointer for SCI registers
 * @param[in]  p_smci_baud_setting  Pointer to other divisor related settings
 *
 * @note       The transmitter and receiver (TE and RE bits in SCR) must be disabled prior to calling this function.
 **********************************************************************************************************************/
static void r_sci_b_smci_baud_set (R_SCI_B0_Type                         * p_sci_reg,
                                   sci_b_smci_baud_setting_t const * const p_smci_baud_setting)
{
    uint32_t ccr2 =
        (p_sci_reg->CCR2) & (uint32_t)
        ~((R_SCI_B0_CCR2_CKS_Msk | R_SCI_B0_CCR2_BRME_Msk | R_SCI_B0_CCR2_BRR_Msk | R_SCI_B0_CCR2_BCP_Msk));

    /* Write the clock divider, BRR, and BCP settings to CCR2 */
    ccr2 |= (uint32_t) (p_smci_baud_setting->ccr2_clock_bits_b.cks << R_SCI_B0_CCR2_CKS_Pos);
    ccr2 |= (uint32_t) (p_smci_baud_setting->ccr2_clock_bits_b.brr << R_SCI_B0_CCR2_BRR_Pos);
    ccr2 |= (uint32_t) (p_smci_baud_setting->ccr2_clock_bits_b.bcp << R_SCI_B0_CCR2_BCP_Pos);

    p_sci_reg->CCR2 = ccr2;
}

/*******************************************************************************************************************//**
 * Configures SCI related registers for Smart Card mode.
 *
 * @param[in]     p_ctrl  Pointer to SMCI control structure
 * @param[in]     p_transfer_mode_params   Pointer to SMCI specific comm parameters
 **********************************************************************************************************************/
static void r_sci_b_smci_config_set (sci_b_smci_instance_ctrl_t * const p_ctrl,
                                     smci_transfer_mode_t             * p_transfer_mode_params)
{
    sci_b_smci_extended_cfg_t * pextend = (sci_b_smci_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    /* Set TEIE, TIE, RIE, TE, and RE to 0. */
    p_ctrl->p_reg->CCR0 = 0U;

    /* Write settings to CCR3:
     * - Set clock source.
     * - Set Character Length to 8-Bit.
     * - Set to smart card interface mode.
     * - Set the transmission or reception format - Set CCR3.CPHA, CPOL
     */
    uint32_t ccr3 = 2U << R_SCI_B0_CCR3_CHR_Pos;
    ccr3               |= (uint32_t) pextend->clock_source << R_SCI_B0_CCR3_BPEN_Pos;
    ccr3               |= 1U << R_SCI_B0_CCR3_MOD_Pos;
    ccr3               |= 1U << R_SCI_B0_CCR3_CPHA_Pos;
    ccr3               |= 1U << R_SCI_B0_CCR3_CPOL_Pos;
    p_ctrl->p_reg->CCR3 = ccr3;

    /* Write settings to CCR1:
     * - Write the Noise filter setting.
     * - Set NFEN, PE, CTSE to 0 and set PE to 1.
     */
    p_ctrl->p_reg->CCR1 &= ~R_SCI_B0_CCR1_NFCS_Msk;
    p_ctrl->p_reg->CCR1 &= (uint32_t) ~(R_SCI_B0_CCR1_NFEN_Msk | R_SCI_B0_CCR1_PE_Msk |
                                        R_SCI_B0_CCR1_CTSE_Msk | R_SCI_B0_CCR1_PE_Msk);

    /* Set the operation mode and the transmission or reception format in CCR1. */
    uint32_t ccr1 = p_ctrl->p_reg->CCR1;

    /* Enable parity for SMCI mode */
    ccr1 |= (uint32_t) (R_SCI_B0_CCR1_PE_Msk);

    if (true == p_transfer_mode_params->gsm_mode)
    {
        ccr3 |= (uint32_t) (R_SCI_B0_CCR3_GM_Msk);
    }
    else
    {
        ccr3 &= (uint32_t) (~R_SCI_B0_CCR3_GM_Msk);
    }

    if (SMCI_PROTOCOL_TYPE_T1 == p_transfer_mode_params->protocol)
    {
        ccr3 |= (uint32_t) (SMCI_PROTOCOL_TYPE_T1 << R_SCI_B0_CCR3_BLK_Pos);
    }
    else
    {
        ccr3 &= (uint32_t) (~(SMCI_PROTOCOL_TYPE_T1 << R_SCI_B0_CCR3_BLK_Pos));
    }

    if (SMCI_CONVENTION_TYPE_DIRECT == p_transfer_mode_params->convention)
    {
        ccr1 &= (uint32_t) (~R_SCI_B0_CCR1_PM_Msk);
        ccr3 &= (uint32_t) (~R_SCI_B0_CCR3_SINV_Msk);
        ccr3 |= R_SCI_B0_CCR3_LSBF_Msk;
    }
    else if (SMCI_CONVENTION_TYPE_INVERSE == p_transfer_mode_params->convention)
    {
        ccr1 |= R_SCI_B0_CCR1_PM_Msk;
        ccr3 |= R_SCI_B0_CCR3_SINV_Msk;
        ccr3 &= (uint32_t) (~R_SCI_B0_CCR3_LSBF_Msk);
    }
    else
    {
        /* Unhandled convention type */
    }

    p_ctrl->p_reg->CCR3  = ccr3;
    p_ctrl->p_reg->CCR1  = ccr1;
    p_ctrl->p_reg->CCR1 &=
        (uint32_t) ~(R_SCI_B0_CCR1_SPB2IO_Msk | R_SCI_B0_CCR1_SPB2DT_Msk | R_SCI_B0_CCR1_RINV_Msk |
                     R_SCI_B0_CCR1_TINV_Msk);

    /* Clear status flags. */
    p_ctrl->p_reg->CFCLR = (R_SCI_B0_CFCLR_RDRFC_Msk |
                            R_SCI_B0_CFCLR_FERC_Msk |
                            R_SCI_B0_CFCLR_PERC_Msk |
                            R_SCI_B0_CFCLR_MFFC_Msk |
                            R_SCI_B0_CFCLR_ORERC_Msk |
                            R_SCI_B0_CFCLR_DPERC_Msk |
                            R_SCI_B0_CFCLR_DCMFC_Msk |
                            R_SCI_B0_CFCLR_ERSC_Msk);
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl     Pointer to SMCI instance control block
 * @param[in]     data       See smci_callback_args_t in r_smci_api.h
 * @param[in]     event      Event code
 **********************************************************************************************************************/
static void r_sci_b_smci_call_callback (sci_b_smci_instance_ctrl_t * p_ctrl, uint8_t data, smci_event_t event)
{
    smci_callback_args_t args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    smci_callback_args_t * p_args = p_ctrl->p_callback_memory;
    if (NULL == p_args)
    {
        /* Store on stack */
        p_args = &args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args;
    }

    p_args->channel   = p_ctrl->p_cfg->channel;
    p_args->data      = data;
    p_args->event     = event;
    p_args->p_context = p_ctrl->p_context;

#if BSP_TZ_SECURE_BUILD

    /* p_callback can point to a secure function or a non-secure function. */
    if (!cmse_is_nsfptr(p_ctrl->p_callback))
    {
        /* If p_callback is secure, then the project does not need to change security state. */
        p_ctrl->p_callback(p_args);
    }
    else
    {
        /* If p_callback is Non-secure, then the project must change to Non-secure state in order to call the callback. */
        sci_b_smci_prv_ns_callback p_callback = (sci_b_smci_prv_ns_callback) (p_ctrl->p_callback);
        p_callback(p_args);
    }

#else

    /* If the project is not Trustzone Secure, then it will never need to change security state in order to call the callback. */
    p_ctrl->p_callback(p_args);
#endif
    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Receiver ISR receives data into the receive buffer or initiates user callback.
 *
 **********************************************************************************************************************/
void sci_b_smci_rxi_isr (void)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    uint8_t data;

    data = p_ctrl->p_reg->RDR_BY;

    if (0 == (p_ctrl->rx_dest_bytes - p_ctrl->rx_bytes_received))
    {
        /* Call user callback with the data. */
        r_sci_b_smci_call_callback(p_ctrl, data, SMCI_EVENT_RX_CHAR);
    }
    else
    {
        *p_ctrl->p_rx_dest         = data;
        p_ctrl->p_rx_dest         += 1;
        p_ctrl->rx_bytes_received += 1;
        p_ctrl->smci_state         = SMCI_STATE_RX_PROGRESSING;
        if (0 == p_ctrl->rx_dest_bytes - p_ctrl->rx_bytes_received)
        {
            p_ctrl->smci_state = SMCI_STATE_TX_RX_IDLE;
            r_sci_b_smci_call_callback(p_ctrl, 0U, SMCI_EVENT_RX_COMPLETE);
        }
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE;
}

/*******************************************************************************************************************//**
 * Transmit ISR, loads the transmit register from the transmit buffer, until all data is sent
 * after which callback is initiated
 *
 **********************************************************************************************************************/
void sci_b_smci_txi_isr (void)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    /* Recover ISR context saved in open. */
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    if (0U != p_ctrl->tx_src_bytes)
    {
        /* Write 1byte (uint8_t) data to (uint8_t) data register */
        p_ctrl->p_reg->TDR_BY = *(p_ctrl->p_tx_src);

        /* Update pointer to the next data and number of remaining bytes in the control block. */
        p_ctrl->tx_src_bytes -= 1;
        p_ctrl->p_tx_src     += 1;
    }
    else
    {
        p_ctrl->p_tx_src   = NULL;
        p_ctrl->smci_state = SMCI_STATE_TX_RX_IDLE;

        uint32_t scr_temp = p_ctrl->p_reg->CCR0;
        scr_temp           &= (uint32_t) ~(R_SCI_B0_CCR0_TIE_Msk | R_SCI_B0_CCR0_TE_Msk);
        scr_temp           |= (R_SCI_B0_CCR0_RE_Msk);
        p_ctrl->p_reg->CCR0 = scr_temp;

        r_sci_b_smci_call_callback(p_ctrl, 0U, SMCI_EVENT_TX_COMPLETE);
    }

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE;
}

/*******************************************************************************************************************//**
 * Error ISR, clears all three error Error Signal Status, Parity Error Flag, and Overrun Error Flag, then initiates
 * the callback with an event code
 **********************************************************************************************************************/

void sci_b_smci_eri_isr (void)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE;

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Recover ISR context saved in open. */
    sci_b_smci_instance_ctrl_t * p_ctrl = (sci_b_smci_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    uint8_t      data = 0U;
    smci_event_t event;

    /* Disables receiver, transmitter and transmit end IRQ. */
    p_ctrl->p_reg->CCR0 &= (uint32_t) ~(R_SCI_B0_CCR0_TIE_Msk | R_SCI_B0_CCR0_RIE_Msk | R_SCI_B0_CCR0_TEIE_Msk);

    /* Read data. */
    data = p_ctrl->p_reg->RDR_BY;

    /* Determine cause of error. */
    uint32_t csr = p_ctrl->p_reg->CSR;
    event = (smci_event_t) ((((csr & R_SCI_B0_CSR_ORER_Msk) == R_SCI_B0_CSR_ORER_Msk) << 5U) |
                            (((csr & R_SCI_B0_CSR_ERS_Msk) == R_SCI_B0_CSR_ERS_Msk) << 4U) |
                            (((csr & R_SCI_B0_CSR_PER_Msk) == R_SCI_B0_CSR_PER_Msk) << 3U));

    /* Clear the error status flags. */
    p_ctrl->p_reg->CFCLR = SCI_B_SMCI_CFCLR_RCVR_ERR_MASK;

    /* Call callback. */
    r_sci_b_smci_call_callback(p_ctrl, data, event);

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */
    R_BSP_IrqStatusClear(irq);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE;
}
