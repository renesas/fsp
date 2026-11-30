/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_rmac_cfg.h"
#include "r_rmac.h"
#include "r_layer3_switch.h"
#include "r_rmac_phy.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define LAYER3_SWITCH_REGISTER_SIZE                  (32)
#define LAYER3_SWITCH_INTERRUPT_REGISTER_OFFSET      (0x10)
#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1
 #define LAYER3_SWITCH_TX_DESCRIPTOR_IPV_BIT_MASK    (0x07)
#endif

#define RMAC_OPEN                                    (('R' << 24U) | ('M' << 16U) | ('A' << 8U) | ('C' << 0U))

#define RMAC_ETHA_REG_SIZE                           (R_ETHA1_BASE - R_ETHA0_BASE)
#define RMAC_RMAC_REG_SIZE                           (R_RMAC1_BASE - R_RMAC0_BASE)
#define RMAC_REGISTER_SIZE                           (32)
#define RMAC_FWPBFC_REGISTER_OFFSET                  (0x10)
#define RMAC_INTERRUPT_REGISTER_OFFSET               (0x10)

/* Register values */
#define RMAC_REG_MRAFC_PROMISCUOUS_VALUE             (R_RMAC0_MRAFC_UCENE_Msk | R_RMAC0_MRAFC_MCENE_Msk |    \
                                                      R_RMAC0_MRAFC_BCENE_Msk | R_RMAC0_MRAFC_BCACE_Msk |    \
                                                      R_RMAC0_MRAFC_NDAREE_Msk | R_RMAC0_MRAFC_SDSFREE_Msk | \
                                                      R_RMAC0_MRAFC_NSAREE_Msk | R_RMAC0_MRAFC_UCENP_Msk |   \
                                                      R_RMAC0_MRAFC_MCENP_Msk | R_RMAC0_MRAFC_BCENP_Msk |    \
                                                      R_RMAC0_MRAFC_BCACP_Msk | R_RMAC0_MRAFC_NDAREP_Msk |   \
                                                      R_RMAC0_MRAFC_SDSFREP_Msk | R_RMAC0_MRAFC_NSAREP_Msk)
#define R_MFWD_FWPBFC0_PBDV_P2_Msk                   (0x4UL)

/* For descriptor fields */
#define RMAC_DESCRIPTOR_FIELD_DS_UPPER_MASK          (0xF00)
#define RMAC_DESCRIPTOR_FIELD_DS_LOWER_MASK          (0x00FF)
#define RMAC_DESCRIPTOR_FIELD_DS_UPPER_POSITION      (0x8)
#define RMAC_DESCRIPTOR_FIELD_DV_MASK                (0x7F)
#define RMAC_DESCRIPTOR_FIELD_PTR_UPPER_MASK         (0xFF00000000)
#define RMAC_DESCRIPTOR_FIELD_PTR_LOWER_MASK         (0xFFFFFFFF)
#define RMAC_DESCRIPTOR_FIELD_PTR_UPPER_POSITION     (32)

#define RMAC_NO_RX_PORT_INDICATE                     (0xFFU)

/* Invalid value that mean all queue is not running or not available. */
#define RMAC_INVALID_QUEUE_INDEX                     (0xFFFFFFFF)

/* Increments a index and wraps around to 0 if it exceeds the maximum value */
#define RMAC_INCREMENT_DESCRIPTOR_QUEUE_INDEX(x, max)    (x = (x + 1) % max)

/* TX Timestamp feature. */
#define RMAC_WRITE_CFG_TX_TIMESTAMP_ENABLE    (1)
#define RMAC_GET_TX_TIMESTAMP_WAIT_TIME       (10000)

/* Timestamp sequence number mask. */
#define RMAC_TS_CHANNEL_MASK                  (0x03)
#define RMAC_TS_SEQUENCE_NUMBER_MASK          (0x3F)
#define RMAC_TS_SEQUENCE_NUMBER_POS           (6U)

/***********************************************************************************************************************
 * Typedef definitions
 ***********************************************************************************************************************/
#if defined(__ARMCC_VERSION) || defined(__ICCARM__)
typedef void (BSP_CMSE_NONSECURE_CALL * ether_prv_ns_callback)(ether_callback_args_t * p_args);
#elif defined(__GNUC__)
typedef BSP_CMSE_NONSECURE_CALL void (*volatile ether_prv_ns_callback)(ether_callback_args_t * p_args);
#endif

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
static fsp_err_t rmac_open_param_check(rmac_instance_ctrl_t const * const p_instance_ctrl,
                                       ether_cfg_t const * const          p_cfg);

#endif

static void      rmac_init_descriptors(rmac_instance_ctrl_t * const p_instance_ctrl);
static fsp_err_t rmac_init_descriptor_queues(rmac_instance_ctrl_t * const p_instance_ctrl);
static void      rmac_init_buffers(rmac_instance_ctrl_t * const p_instance_ctrl);

static void      rmac_configure_reception_filter(rmac_instance_ctrl_t const * const p_instance_ctrl);
static fsp_err_t rmac_do_link(rmac_instance_ctrl_t * const                 p_instance_ctrl,
                              const layer3_switch_magic_packet_detection_t mode);
static fsp_err_t rmac_link_status_check(rmac_instance_ctrl_t * const p_instance_ctrl);

static void rmac_call_callback(rmac_instance_ctrl_t  * p_instance_ctrl,
                               ether_callback_args_t * p_callback_args);
static void                 r_rmac_switch_interrupt_callback(ether_switch_callback_args_t * p_args);
static void                 r_rmac_disable_reception(rmac_instance_ctrl_t * p_instance_ctrl);
static rmac_buffer_node_t * r_rmac_buffer_dequeue(rmac_buffer_queue_t * p_queue);
static void                 r_rmac_buffer_enqueue(rmac_buffer_queue_t * p_queue,
                                                  rmac_buffer_node_t  * p_node);
static layer3_switch_tx_descriptor_t * r_rmac_get_next_tx_descriptor_in_ring_queue(
    layer3_switch_tx_descriptor_t * p_current_tx_descriptor,
    layer3_switch_tx_descriptor_t * p_begin_tx_descriptor,
    layer3_switch_tx_descriptor_t * p_terminal_linkfix_tx_descriptor);
static layer3_switch_rx_descriptor_t * r_rmac_get_next_rx_descriptor_in_ring_queue(
    layer3_switch_rx_descriptor_t * p_current_rx_descriptor,
    layer3_switch_rx_descriptor_t * p_begin_rx_descriptor,
    layer3_switch_rx_descriptor_t * p_terminal_linkfix_rx_descriptor);
static void r_rmac_layer3_switch_stop_rx_descriptor_queue(ether_ctrl_t * p_ctrl);
static void r_rmac_set_received_frame_to_node(rmac_buffer_node_t                  * p_node,
                                              layer3_switch_rx_descriptor_t const * p_descriptor);
static bool r_rmac_is_rx_ring_full(
    layer3_switch_rx_descriptor_t const * p_reading_descriptor,
    layer3_switch_rx_descriptor_t const * p_begin_rx_descriptor,
    layer3_switch_rx_descriptor_t const * p_terminal_linkfix_rx_descriptor);
static void r_rmac_set_tx_descriptor(rmac_instance_ctrl_t          * p_instance_ctrl,
                                     layer3_switch_tx_descriptor_t * p_descriptor,
                                     void                          * p_buffer,
                                     uint32_t                        size,
                                     uint8_t                         ddfw_request,
                                     uint8_t                         tx_port);
static layer3_switch_tx_descriptor_t * r_rmac_get_hw_current_tx_descriptor(rmac_instance_ctrl_t * p_instance_ctrl);

#if LAYER3_SWITCH_CFG_GPTP_ENABLE
static fsp_err_t r_rmac_get_tx_timestamp(rmac_instance_ctrl_t * p_instance_ctrl);

#endif

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
void rmac_rmpi_isr(void);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/* RMAC implementation of ether interface  */
const ether_api_t g_ether_on_rmac =
{
    .open            = R_RMAC_Open,
    .close           = R_RMAC_Close,
    .bufferRelease   = R_RMAC_BufferRelease,
    .rxBufferUpdate  = R_RMAC_RxBufferUpdate,
    .linkProcess     = R_RMAC_LinkProcess,
    .wakeOnLANEnable = R_RMAC_WakeOnLANEnable,
    .read            = R_RMAC_Read,
    .write           = R_RMAC_Write,
    .txStatusGet     = R_RMAC_TxStatusGet,
    .callbackSet     = R_RMAC_CallbackSet,
};

/*******************************************************************************************************************//**
 * @addtogroup RMAC
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the ether module and applies configurations. Implements @ref ether_api_t::open.
 *
 * @brief After RMAC, Switch and PHY-LSI are reset in software, an auto negotiation of PHY-LSI is begun.
 * Afterwards, the link signal change interrupt is permitted. Implements @ref ether_api_t::open.
 *
 * @retval  FSP_SUCCESS                             Channel opened successfully.
 * @retval  FSP_ERR_ASSERTION                       Pointer to ETHER control block or configuration structure is NULL.
 * @retval  FSP_ERR_ALREADY_OPEN                    Control block has already been opened or channel is being used by another
 *                                                  instance. Call close() then open() to reconfigure.
 * @retval  FSP_ERR_INVALID_CHANNEL                 Invalid channel number is given.
 * @retval  FSP_ERR_INVALID_POINTER                 Pointer to extend config structure or MAC address is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT                Buffers are not set in non zero-copy mode.
 * @retval  FSP_ERR_UNSUPPORTED                     Padding is not supported. Padding must be disabled.
 * @return                                          See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                                                  return codes. This function calls:
 *                                                      * @ref ether_switch_api_t::open
 *                                                      * @ref R_LAYER3_SWITCH_CreateDescriptorQueue
 **********************************************************************************************************************/
fsp_err_t R_RMAC_Open (ether_ctrl_t * const p_ctrl, ether_cfg_t const * const p_cfg)
{
    fsp_err_t                       err             = FSP_SUCCESS;
    rmac_instance_ctrl_t          * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;
    rmac_extended_cfg_t           * p_rmac_extended_cfg;
    const ether_switch_instance_t * p_ether_switch;

#if (RMAC_CFG_PARAM_CHECKING_ENABLE)

    /** Check parameters. */
    err = rmac_open_param_check(p_instance_ctrl, p_cfg); /** check arguments */
    FSP_ERROR_RETURN((FSP_SUCCESS == err), err);
#endif
    FSP_ERROR_RETURN((RMAC_OPEN != p_instance_ctrl->open), FSP_ERR_ALREADY_OPEN);

    p_rmac_extended_cfg = (rmac_extended_cfg_t *) p_cfg->p_extend;
    p_ether_switch      = p_rmac_extended_cfg->p_ether_switch;

    /* Store register addresses. */
    p_instance_ctrl->p_reg_rmac = (R_RMAC0_Type *) (R_RMAC0_BASE + (RMAC_RMAC_REG_SIZE * p_cfg->channel));
    p_instance_ctrl->p_reg_etha =
        (R_ETHA0_Type *) (R_ETHA0_BASE + (RMAC_ETHA_REG_SIZE * p_cfg->channel));

    /* Initialize the flags */
    p_instance_ctrl->link_establish_status = ETHER_LINK_ESTABLISH_STATUS_DOWN;
    p_instance_ctrl->link_change           = ETHER_LINK_CHANGE_NO_CHANGE;
    p_instance_ctrl->previous_link_status  = ETHER_PREVIOUS_LINK_STATUS_DOWN;
    p_instance_ctrl->wake_on_lan           = ETHER_WAKE_ON_LAN_DISABLE;

    /* Initialize the next reading index for the RX Ring descriptor queue */
    p_instance_ctrl->next_isr_read_descriptor_index = 0;
    p_instance_ctrl->rx_initialized_buffer_num      = 0;
    p_instance_ctrl->p_rx_descriptor_src_port       = NULL;

    p_instance_ctrl->p_next_reclaim_tx_descriptor = NULL;
    p_instance_ctrl->p_last_tx_descriptor         = NULL;
    p_instance_ctrl->p_tx_descriptor_dst_port     = NULL;

    /* Initialize configuration of Ethernet module. */
    p_instance_ctrl->p_cfg = p_cfg;

    /* Initialize configuration of timestamp. */
    p_instance_ctrl->p_rx_timestamp                = NULL;
    p_instance_ctrl->tx_timestamp.ns               = 0;
    p_instance_ctrl->tx_timestamp.sec_lower        = 0;
    p_instance_ctrl->tx_timestamp.sec_upper        = 0;
    p_instance_ctrl->tx_timestamp_seq_num          = 0;
    p_instance_ctrl->write_cfg.tx_timestamp_enable = 0;

    /* Set callback and context pointers, if configured */
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_callback_memory = NULL;

    for (uint8_t i = 0; i <= ((BSP_FEATURE_ETHER_NUM_CHANNELS - 1) / (sizeof(uint32_t) * 8)); i++)
    {
        p_instance_ctrl->current_link_up_ports.link_status[i] = 0;
        p_instance_ctrl->last_link_up_ports.link_status[i]    = 0;
    }

    /* Open ethernet switch module.  */
    fsp_err_t switch_err = p_ether_switch->p_api->open(p_ether_switch->p_ctrl, p_ether_switch->p_cfg);

    /* Already open is acceptable because switch module is common for each RMAC port. */
    if ((FSP_SUCCESS == switch_err) || (FSP_ERR_ALREADY_OPEN == switch_err))
    {
        /* Initialize the Ethernet buffer */
        rmac_init_buffers(p_instance_ctrl);

        /* Create descriptor queues. */
        err = rmac_init_descriptor_queues(p_instance_ctrl);
    }
    else
    {
        err = switch_err;
    }

    /*
     * Port-based forwarding to CPU is not enabled here even if the switch is already open (the 2nd channel or reopen)
     * because it should be enabled after the RX descriptor queue is started. It is enabled by
     * R_LAYER3_SWITCH_StartDescriptorQueue() according to the port configuration of r_layer3_switch.
     */
    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->open = RMAC_OPEN;
    }

    return err;
}

/********************************************************************************************************************//**
 * @brief Disables interrupts. Removes power and releases hardware lock. Implements @ref ether_api_t::close.
 *
 * @retval  FSP_SUCCESS                                 Channel successfully closed.
 * @retval  FSP_ERR_ASSERTION                           Pointer to ETHER control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN                            The control block has not been opened
 *
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_Close (ether_ctrl_t * const p_ctrl)
{
    fsp_err_t                err             = FSP_SUCCESS;
    rmac_instance_ctrl_t   * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;
    rmac_extended_cfg_t    * p_extend;
    layer3_switch_port_cfg_t port_cfg = {0};

#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_extend = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    /* Disable port-based forwarding of the ports of the RX queue and RX data interrupt, and Reset RX queue. */
    r_rmac_disable_reception(p_instance_ctrl);

    /* Reset port configuration to disable IRQ on the switch. */
    port_cfg.p_callback = NULL;
    R_LAYER3_SWITCH_ConfigurePort(p_extend->p_ether_switch->p_ctrl, p_instance_ctrl->p_cfg->channel, &port_cfg);

    /* Disable IRQ. */
    p_instance_ctrl->p_reg_rmac->MMID2_b.MPDID = 1;

    /* The magic packet detection interrupt is optional. FSP_INVALID_VECTOR (negative) is set when it is not used, and it
     * must not be used as the index of the ISR context array. */
    if (0 <= p_extend->rmpi_irq)
    {
        NVIC_DisableIRQ(p_extend->rmpi_irq);
        R_FSP_IsrContextSet(p_extend->rmpi_irq, NULL);
    }

    /* Initialize the flags */
    p_instance_ctrl->link_establish_status = ETHER_LINK_ESTABLISH_STATUS_DOWN;
    p_instance_ctrl->link_change           = ETHER_LINK_CHANGE_NO_CHANGE;
    p_instance_ctrl->previous_link_status  = ETHER_PREVIOUS_LINK_STATUS_DOWN;

    /** Clear configure block parameters. */
    p_instance_ctrl->p_cfg = NULL;

    /** Mark the channel not open so other APIs cannot use it. */
    p_instance_ctrl->open = 0U;

    return err;
}                                      /* End of function R_RMAC_Close() */

/********************************************************************************************************************//**
 * @brief Move to the next buffer in the receive buffer list. Implements @ref ether_api_t::bufferRelease.
 *
 * @retval  FSP_SUCCESS                             Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION                       Pointer to ETHER control block or internal buffers is NULL.
 * @retval  FSP_ERR_NOT_OPEN                        The control block has not been opened
 * @retval  FSP_ERR_ETHER_ERROR_LINK                Auto-negotiation is not completed, and reception is not enabled.
 * @retval  FSP_ERR_BUFFER_EMPTY                    There is no available internal RX buffer.
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_BufferRelease (ether_ctrl_t * const p_ctrl)
{
    fsp_err_t              err             = FSP_SUCCESS;
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;

    rmac_buffer_node_t * p_read_buffer_node; /* Buffer location controlled by the Ethernet driver */

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(p_instance_ctrl->p_cfg->pp_ether_buffers != NULL, FSP_ERR_ASSERTION);
#endif

    /* When the Link up processing is not completed, return error */
    FSP_ERROR_RETURN(ETHER_LINK_ESTABLISH_STATUS_UP == p_instance_ctrl->link_establish_status,
                     FSP_ERR_ETHER_ERROR_LINK);

    /* When the zerocopy mode, dequeue a unreleased buffer. */
    p_read_buffer_node = r_rmac_buffer_dequeue(&p_instance_ctrl->rx_unreleased_buffer_queue);

    if (NULL != p_read_buffer_node)
    {
        /* Return to rx_empty_buffer_queue for reuse */
        r_rmac_buffer_enqueue(&p_instance_ctrl->rx_empty_buffer_queue, p_read_buffer_node);
    }
    else
    {
        err = FSP_ERR_BUFFER_EMPTY;
    }

    return err;
}                                      /* End of function R_RMAC_BufferRelease() */

/********************************************************************************************************************//**
 * @brief Change the buffer pointer of the current rx buffer descriptor. Implements @ref ether_api_t::rxBufferUpdate.
 *
 * @retval  FSP_SUCCESS                             Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION                       A pointer argument is NULL.
 * @retval  FSP_ERR_NOT_OPEN                        The control block has not been opened.
 * @retval  FSP_ERR_INVALID_POINTER                 The pointer of buffer is NULL.
 * @retval  FSP_ERR_INVALID_MODE                    Driver is configured to non zero copy mode.
 * @retval  FSP_ERR_ETHER_RECEIVE_BUFFER_ACTIVE     There are no buffers to update.
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_RxBufferUpdate (ether_ctrl_t * const p_ctrl, void * const p_buffer)
{
    fsp_err_t              err             = FSP_SUCCESS;
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(NULL != p_buffer, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(ETHER_ZEROCOPY_ENABLE == p_instance_ctrl->p_cfg->zerocopy, FSP_ERR_INVALID_MODE);
    FSP_ERROR_RETURN(p_instance_ctrl->p_cfg->pp_ether_buffers == NULL, FSP_ERR_ASSERTION);
#endif

    rmac_extended_cfg_t           * p_extend               = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    layer3_switch_instance_ctrl_t * p_switch_instance_ctrl = p_extend->p_ether_switch->p_ctrl;
    layer3_switch_rx_descriptor_t   rx_descriptor          = {0};
    layer3_switch_rx_descriptor_t * p_updating_descriptor  =
        (layer3_switch_rx_descriptor_t *) p_extend->p_rx_queue_list[0].queue_cfg.p_descriptor_array;

    /* Set the buffer when buffers are not set to descriptors in rmac_init_descriptors. */
    if (p_instance_ctrl->rx_initialized_buffer_num < p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1)
    {
        FSP_CRITICAL_SECTION_DEFINE;
        FSP_CRITICAL_SECTION_ENTER;

        /* Disable port-based forwarding of the ports of the RX queue and RX data interrupt. */
        r_rmac_layer3_switch_stop_rx_descriptor_queue(p_ctrl);

        for (uint32_t j = 0; j < p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1; j++)
        {
            /* Increase the size of the ring descriptor queue with each call */
            if ((LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY == p_updating_descriptor->basic.dt) ||
                (LAYER3_SWITCH_DESCRIPTOR_TYPE_LINKFIX == p_updating_descriptor->basic.dt))
            {
                rx_descriptor.basic.ds_h = (RMAC_DESCRIPTOR_FIELD_DS_UPPER_MASK & RMAC_MAXIMUM_FRAME_SIZE) >>
                                           RMAC_DESCRIPTOR_FIELD_DS_UPPER_POSITION;
                rx_descriptor.basic.ds_l  = RMAC_DESCRIPTOR_FIELD_DS_LOWER_MASK & RMAC_MAXIMUM_FRAME_SIZE;
                rx_descriptor.basic.dt    = LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY;
                rx_descriptor.basic.die   = 1;
                rx_descriptor.basic.ptr_h =
                    (RMAC_DESCRIPTOR_FIELD_PTR_UPPER_MASK &
                     (uint64_t) (uintptr_t) p_buffer) >>
                    RMAC_DESCRIPTOR_FIELD_PTR_UPPER_POSITION;
                rx_descriptor.basic.ptr_l = RMAC_DESCRIPTOR_FIELD_PTR_LOWER_MASK &
                                            (uintptr_t) p_buffer;
                memcpy(p_updating_descriptor, &rx_descriptor, sizeof(layer3_switch_rx_descriptor_t));
                p_instance_ctrl->rx_initialized_buffer_num++;
                break;
            }

            p_updating_descriptor++;
        }

        /* Set LINKFIX to the terminal descriptor for the ring descriptor queue */
        layer3_switch_rx_descriptor_t * p_target_rx_descriptor_queue =
            (layer3_switch_rx_descriptor_t *) p_extend->p_rx_queue_list[0].queue_cfg.p_descriptor_array;
        layer3_switch_rx_descriptor_t * p_terminal_linkfix_descriptor =
            &(p_target_rx_descriptor_queue[p_instance_ctrl->rx_initialized_buffer_num]);
        layer3_switch_rx_descriptor_t * p_start_descriptor = &(p_target_rx_descriptor_queue[0]);
        rx_descriptor.basic.ptr_h =
            (RMAC_DESCRIPTOR_FIELD_PTR_UPPER_MASK &
             (uint64_t) (uintptr_t) p_start_descriptor) >>
            RMAC_DESCRIPTOR_FIELD_PTR_UPPER_POSITION;
        rx_descriptor.basic.ptr_l = RMAC_DESCRIPTOR_FIELD_PTR_LOWER_MASK &
                                    (uintptr_t) p_start_descriptor;
        rx_descriptor.basic.dt   = LAYER3_SWITCH_DESCRIPTOR_TYPE_LINKFIX;
        rx_descriptor.basic.ds_h = 0;
        rx_descriptor.basic.ds_l = 0;
        rx_descriptor.basic.die  = 0;
        memcpy(p_terminal_linkfix_descriptor, &rx_descriptor, sizeof(layer3_switch_rx_descriptor_t));

        /* Enable rx_queue_ready */
        p_switch_instance_ctrl->p_queues_status[p_extend->p_rx_queue_list[0].index].rx_available = true;

        /* Reload RX queue. */
        err =
            R_LAYER3_SWITCH_StartDescriptorQueue(p_extend->p_ether_switch->p_ctrl, p_extend->p_rx_queue_list[0].index);
        if (FSP_SUCCESS == err)
        {
            p_instance_ctrl->next_isr_read_descriptor_index = 0;
        }

        FSP_CRITICAL_SECTION_EXIT;
    }
    /* Add the buffer to rx_empty_buffer_queue when all descriptors has been initialized. */
    else
    {
        rmac_buffer_node_t * p_buffer_node = r_rmac_buffer_dequeue(&p_instance_ctrl->buffer_node_pool);
        if (NULL != p_buffer_node)
        {
            p_buffer_node->p_buffer = p_buffer;
            r_rmac_buffer_enqueue(&p_instance_ctrl->rx_empty_buffer_queue, p_buffer_node);
            err = FSP_SUCCESS;
        }
        else
        {
            err = FSP_ERR_ETHER_RECEIVE_BUFFER_ACTIVE;
        }
    }

    return err;
}

/********************************************************************************************************************//**
 * @brief The Link up processing, the Link down processing, and the magic packet detection processing are executed.
 *  Implements @ref ether_api_t::linkProcess.
 *
 * @retval  FSP_SUCCESS                                 Link is up.
 * @retval  FSP_ERR_ASSERTION                           Pointer to ETHER control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN                            The control block has not been opened.
 * @retval  FSP_ERR_ETHER_ERROR_LINK                    Link is down.
 * @return                                              See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                                                      return codes. This function calls:
 *                                                          * @ref ether_phy_api_t::linkPartnerAbilityGet
 *                                                          * @ref R_LAYER3_SWITCH_LinkStatusCheck
 *                                                          * @ref R_LAYER3_SWITCH_StartDescriptorQueue
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_LinkProcess (ether_ctrl_t * const p_ctrl)
{
    fsp_err_t              err             = FSP_SUCCESS;
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;
    ether_callback_args_t  callback_arg;

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    err = rmac_link_status_check(p_instance_ctrl);

    /* The state of the link status in PHY-LSI is confirmed and Link Up/Down is judged. */
    if (FSP_SUCCESS == err)
    {
        /* When becoming Link up */
        if (ETHER_PREVIOUS_LINK_STATUS_DOWN == p_instance_ctrl->previous_link_status)
        {
            p_instance_ctrl->link_change = ETHER_LINK_CHANGE_LINK_UP;

            /* Update Link status */
            p_instance_ctrl->previous_link_status = ETHER_PREVIOUS_LINK_STATUS_UP;
        }
    }
    else
    {
        /* When becoming Link down */
        if (ETHER_PREVIOUS_LINK_STATUS_UP == p_instance_ctrl->previous_link_status)
        {
            p_instance_ctrl->link_change = ETHER_LINK_CHANGE_LINK_DOWN;

            /* Update Link status */
            p_instance_ctrl->previous_link_status = ETHER_PREVIOUS_LINK_STATUS_DOWN;
        }
    }

    /* When the link is up */
    if (ETHER_LINK_CHANGE_LINK_UP == p_instance_ctrl->link_change)
    {
        p_instance_ctrl->link_change           = ETHER_LINK_CHANGE_NO_CHANGE;
        p_instance_ctrl->link_establish_status = ETHER_LINK_ESTABLISH_STATUS_UP;

        /* Initialize the Ethernet buffer */
        rmac_init_buffers(p_instance_ctrl);

        /* Initialize receive and transmit descriptors.
         * Data interrupt and port-bassed forwarding are enabled after link up. */
        rmac_init_descriptors(p_instance_ctrl);

        /* Configure reception filters. */
        rmac_configure_reception_filter(p_instance_ctrl);

        err = rmac_do_link(p_instance_ctrl, LAYER3_SWITCH_MAGIC_PACKET_DETECTION_DISABLE);

        if (FSP_SUCCESS == err)
        {
            /* If a callback is provided, then call it with callback argument. */
            if (NULL != p_instance_ctrl->p_callback)
            {
                callback_arg.channel   = p_instance_ctrl->p_cfg->channel;
                callback_arg.event     = ETHER_EVENT_LINK_ON;
                callback_arg.p_context = p_instance_ctrl->p_cfg->p_context;
                rmac_call_callback(p_instance_ctrl, &callback_arg);
            }
        }
        else
        {
            /* When PHY auto-negotiation is not completed */
            p_instance_ctrl->link_establish_status = ETHER_LINK_ESTABLISH_STATUS_DOWN;
            p_instance_ctrl->link_change           = ETHER_LINK_CHANGE_LINK_UP;
        }
    }
    /* When the link is down */
    else if (ETHER_LINK_CHANGE_LINK_DOWN == p_instance_ctrl->link_change)
    {
        p_instance_ctrl->link_change           = ETHER_LINK_CHANGE_NO_CHANGE;
        p_instance_ctrl->link_establish_status = ETHER_LINK_ESTABLISH_STATUS_DOWN;

        /* Disable reception. */
        r_rmac_disable_reception(p_instance_ctrl);

        /* If a callback is provided, then call it with callback argument. */
        if (NULL != p_instance_ctrl->p_callback)
        {
            callback_arg.channel   = p_instance_ctrl->p_cfg->channel;
            callback_arg.event     = ETHER_EVENT_LINK_OFF;
            callback_arg.p_context = p_instance_ctrl->p_cfg->p_context;
            rmac_call_callback(p_instance_ctrl, &callback_arg);
        }
    }
    else
    {
        /* no operation */
    }

    return err;
}                                      /* End of function R_RMAC_LinkProcess() */

/********************************************************************************************************************//**
 * @brief The setting of RMAC is changed from normal sending and receiving mode to magic packet detection mode.
 * Implements @ref ether_api_t::wakeOnLANEnable.
 *
 * @retval  FSP_SUCCESS                                 Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION                           Pointer to ETHER control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN                            The control block has not been opened.
 * @retval  FSP_ERR_ETHER_ERROR_LINK                    Auto-negotiation is not completed, and reception is not enabled.
 * @retval  FSP_ERR_INVALID_ARGUMENT                    The magic packet detection interrupt is not enabled.
 * @return                                              See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *                                                      This function calls:
 *                                                          * @ref R_LAYER3_SWITCH_LinkStatusCheck
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_WakeOnLANEnable (ether_ctrl_t * const p_ctrl)
{
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;
    fsp_err_t              err             = FSP_SUCCESS;

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* When the Link up processing is not completed, return error */
    FSP_ERROR_RETURN(ETHER_LINK_ESTABLISH_STATUS_UP == p_instance_ctrl->link_establish_status,
                     FSP_ERR_ETHER_ERROR_LINK);

    /* The magic packet detection interrupt must be enabled in the configuration. FSP_INVALID_VECTOR (negative) is set
     * when it is not used, and it must not be passed to the IRQ functions. This is checked regardless of the parameter
     * checking because the IRQ functions write the memory by using the IRQ number as the index. */
    rmac_extended_cfg_t const * p_extend = (rmac_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    FSP_ERROR_RETURN(0 <= p_extend->rmpi_irq, FSP_ERR_INVALID_ARGUMENT);

    /* When the Link up processing is completed */
    /* Change to the magic packet detection mode. */
    rmac_do_link(p_instance_ctrl, LAYER3_SWITCH_MAGIC_PACKET_DETECTION_ENABLE);

    /* It is confirmed not to become Link down while changing the setting. */
    err = rmac_link_status_check(p_instance_ctrl);

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->wake_on_lan = ETHER_WAKE_ON_LAN_ENABLE;
    }
    else
    {
        err = FSP_ERR_ETHER_ERROR_LINK;
    }

    return err;
}                                      /* End of function R_RMAC_WakeOnLANEnable() */

/********************************************************************************************************************//**
 * @brief Receive Ethernet frame. Receives data to the location specified by the pointer to the receive buffer.
 * In zero copy mode, the address of the receive buffer is returned.
 * In non zero copy mode, the received data in the internal buffer is copied to the pointer passed by the argument.
 * Implements @ref ether_api_t::read.
 *
 * @retval  FSP_SUCCESS                                 Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION                           Pointer to ETHER control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN                            The control block has not been opened.
 * @retval  FSP_ERR_ETHER_ERROR_NO_DATA                 There is no data in receive buffer.
 * @retval  FSP_ERR_ETHER_ERROR_LINK                    Auto-negotiation is not completed, and reception is not enabled.
 * @retval  FSP_ERR_INVALID_POINTER                     Value of the pointer is NULL.
 * @retval  FSP_ERR_INVALID_SIZE                        The buffer size is smaller than  @ref ether_cfg_t::ether_buffer_size.
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_Read (ether_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t * const length_bytes)
{
    fsp_err_t              err                = FSP_SUCCESS;
    rmac_instance_ctrl_t * p_instance_ctrl    = (rmac_instance_ctrl_t *) p_ctrl;
    rmac_buffer_node_t   * p_read_buffer_node = NULL; /* Buffer location controlled by the Ethernet driver */
    uint32_t               received_size      = RMAC_NO_DATA;
    uint8_t              * p_read_buffer      = NULL;
    uint8_t                rx_port            = RMAC_NO_RX_PORT_INDICATE;

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(NULL != p_buffer, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(NULL != length_bytes, FSP_ERR_INVALID_POINTER);
 #if (RMAC_CFG_READ_BUFFER_SIZE_CHECK)
    FSP_ERROR_RETURN(p_instance_ctrl->p_cfg->ether_buffer_size <= *length_bytes, FSP_ERR_INVALID_SIZE);
 #endif
#endif

    uint8_t ** pp_read_buffer   = (uint8_t **) p_buffer;
    uint16_t * p_rx_port_number = p_instance_ctrl->p_rx_descriptor_src_port;
#if LAYER3_SWITCH_CFG_GPTP_ENABLE
    rmac_timestamp_t * p_rx_timestamp = p_instance_ctrl->p_rx_timestamp;
#endif
    p_instance_ctrl->p_rx_descriptor_src_port = NULL;
    p_instance_ctrl->p_rx_timestamp           = NULL;

    /* (1) Retrieve the receive buffer location controlled by the descriptor. */
    /* When the Link up processing is not completed, return error */
    FSP_ERROR_RETURN(ETHER_LINK_ESTABLISH_STATUS_UP == p_instance_ctrl->link_establish_status,
                     FSP_ERR_ETHER_ERROR_LINK);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    p_read_buffer_node = r_rmac_buffer_dequeue(&p_instance_ctrl->rx_completed_buffer_queue);
    if (NULL != p_read_buffer_node)
    {
        p_read_buffer = p_read_buffer_node->p_buffer;
        received_size = p_read_buffer_node->size;
        rx_port       = p_read_buffer_node->rx_port;
    }

    /* When there is data to receive */
    if (received_size > RMAC_NO_DATA)
    {
#if LAYER3_SWITCH_CFG_GPTP_ENABLE

        /* Get timestamp. */
        if (NULL != p_rx_timestamp)
        {
            p_rx_timestamp->ns        = p_read_buffer_node->timestamp.ns;
            p_rx_timestamp->sec_lower = p_read_buffer_node->timestamp.sec_lower;
        }
#endif

        /* Get the port number on which the buffer has been received. */
        if (NULL != p_rx_port_number)
        {
            *p_rx_port_number = rx_port;
        }

        if (ETHER_ZEROCOPY_DISABLE == p_instance_ctrl->p_cfg->zerocopy)
        {
            /* (2) Copy the data read from the receive buffer which is controlled
             *     by the descriptor to the buffer which is specified by the user (up to 1024 bytes). */
            memcpy(p_buffer, p_read_buffer, received_size);

            /* (3) Read the receive data from the receive buffer controlled by the descriptor,
             * and then release the receive buffer. */

            /* Initialize the read buffer and that size */
            memset(p_read_buffer, 0x00, received_size);
            p_read_buffer_node->size = 0;

            /* Return to rx_empty_buffer_queue for reuse */
            r_rmac_buffer_enqueue(&p_instance_ctrl->rx_empty_buffer_queue, p_read_buffer_node);
        }
        else
        {
            *pp_read_buffer = p_read_buffer;

            if (p_instance_ctrl->p_cfg->pp_ether_buffers != NULL)
            {
                /* Add this buffer to the buffer pool. It becomes reusable after being released via the BufferRelease API. */
                r_rmac_buffer_enqueue(&p_instance_ctrl->rx_unreleased_buffer_queue, p_read_buffer_node);
            }
            else
            {
                /* Don't reuse the buffer when buffers are allocated by the upper module, because they should be freed by that module. */
                p_read_buffer_node->p_buffer = NULL;
                p_read_buffer_node->size     = 0;
                r_rmac_buffer_enqueue(&p_instance_ctrl->buffer_node_pool, p_read_buffer_node);
            }
        }

        *length_bytes = received_size;
    }
    /* When there is no data to receive */
    else
    {
        err = FSP_ERR_ETHER_ERROR_NO_DATA;
    }

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}                                      /* End of function R_RMAC_Read() */

/********************************************************************************************************************//**
 * @brief Transmit Ethernet frame. Transmits data from the location specified by the pointer to the transmit
 *  buffer, with the data size equal to the specified frame length.
 *  In the non zero copy mode, transmits data after being copied to the internal buffer.
 *  Implements @ref ether_api_t::write.
 *
 * @retval  FSP_SUCCESS                                 Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION                           Pointer to ETHER control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN                            The control block has not been opened.
 * @retval  FSP_ERR_ETHER_ERROR_LINK                    Auto-negotiation is not completed, and reception is not enabled.
 * @retval  FSP_ERR_ETHER_ERROR_TRANSMIT_BUFFER_FULL    Transmit buffer is not empty.
 * @retval  FSP_ERR_INVALID_POINTER                     Value of the pointer is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT                    Value of the send frame size is out of range.
 * @retval  FSP_ERR_OVERFLOW                            Descriptor queue is full.
 * @return                                              See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *                                                      This function calls:
 *                                                          * @ref R_LAYER3_SWITCH_SetDescriptor
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_Write (ether_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t const frame_length)
{
    fsp_err_t              err             = FSP_SUCCESS;
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;
    rmac_extended_cfg_t  * p_extend;

    void               * p_write_buffer;
    rmac_buffer_node_t * p_write_buffer_node = NULL;
    uint8_t              ddfw_tx_port_number = BSP_FEATURE_ETHER_NUM_CHANNELS;

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1
    rmac_send_ctrl_tag_t   send_ctrl   = {0};
    rmac_send_ctrl_tag_t * p_send_ctrl = NULL;
#endif

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(NULL != p_buffer, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN((RMAC_MINIMUM_FRAME_SIZE <= frame_length) && (RMAC_MAXIMUM_FRAME_SIZE >= frame_length),
                     FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(p_instance_ctrl->p_cfg->ether_buffer_size >= frame_length, FSP_ERR_OVERFLOW);
#endif

    /* p_tx_descriptor_dst_port must be set for each call to this Write function even when the previous call was failed. */
    if (NULL != p_instance_ctrl->p_tx_descriptor_dst_port)
    {
        ddfw_tx_port_number = *p_instance_ctrl->p_tx_descriptor_dst_port;
        p_instance_ctrl->p_tx_descriptor_dst_port = NULL;
        if (BSP_FEATURE_ETHER_NUM_CHANNELS <= ddfw_tx_port_number)
        {
            return FSP_ERR_INVALID_ARGUMENT;
        }
    }

    p_extend = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    layer3_switch_instance_ctrl_t * p_switch_instance_ctrl =
        (layer3_switch_instance_ctrl_t *) p_extend->p_ether_switch->p_ctrl;

    /* When the Link up processing is not completed, return error */
    FSP_ERROR_RETURN(ETHER_LINK_ESTABLISH_STATUS_UP == p_instance_ctrl->link_establish_status,
                     FSP_ERR_ETHER_ERROR_LINK);

    volatile uint32_t * p_gwca_gwtrc_reg;

    /* Get a pointer to GWTRCi register. Use GWTRC0 register for queue 0-31, GWTRC1 register for queue 32-63. */
    p_gwca_gwtrc_reg = &(p_switch_instance_ctrl->p_gwca_reg->GWTRC0) +
                       ((p_extend->p_tx_queue_list[0].index) / LAYER3_SWITCH_REGISTER_SIZE);

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Get TX buffer. */
    if (ETHER_ZEROCOPY_DISABLE == p_instance_ctrl->p_cfg->zerocopy)
    {
        p_write_buffer_node = r_rmac_buffer_dequeue(&p_instance_ctrl->tx_empty_buffer_queue);
        if (NULL == p_write_buffer_node)
        {
            FSP_CRITICAL_SECTION_EXIT;

            return FSP_ERR_ETHER_ERROR_TRANSMIT_BUFFER_FULL;
        }

        p_write_buffer_node->size = frame_length;

        /* Get a buffer from internal buffers. */
        p_write_buffer = p_write_buffer_node->p_buffer;

        /* Copy data to the transmit buffer. */
        memcpy(p_write_buffer, p_buffer, frame_length);

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1

        /* Extract the tags used for transmission control. */
        memcpy(&send_ctrl, &p_buffer[RMAC_SEND_CTRL_TAG_POS], sizeof(rmac_send_ctrl_tag_t));
        p_send_ctrl = &send_ctrl;
#endif
    }
    else
    {
        /* In zerocopy mode, use a passed buffer. */
        p_write_buffer = p_buffer;

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1

        /* Extract the tags used for transmission control. */
        p_send_ctrl = (rmac_send_ctrl_tag_t *) &p_buffer[RMAC_SEND_CTRL_TAG_POS];
#endif
    }

    /* Set the buffer to the pending TX buffer node. */
    if (NULL == p_write_buffer_node)
    {
        p_write_buffer_node = r_rmac_buffer_dequeue(&p_instance_ctrl->buffer_node_pool);

        /* In zerocopy mode, R_RMAC_TxStatusGet must be executed after TX complete interrupts to free a completed buffers.
         * Because TX buffers must be freed by the upper module. */
        if (NULL == p_write_buffer_node)
        {
            FSP_CRITICAL_SECTION_EXIT;

            return FSP_ERR_ETHER_ERROR_TRANSMIT_BUFFER_FULL;
        }

        /* Set the buffer to got node. */
        p_write_buffer_node->p_buffer = p_write_buffer;
        p_write_buffer_node->size     = frame_length;
    }

    if (BSP_FEATURE_ETHER_NUM_CHANNELS > ddfw_tx_port_number)
    {
        p_write_buffer_node->request_tx_ddfw = 1U;
        p_write_buffer_node->tx_port         = ddfw_tx_port_number;
    }
    else
    {
        p_write_buffer_node->request_tx_ddfw = 0U;
        p_write_buffer_node->tx_port         = 0U;
    }

    /* Send the oldest data first. */
    r_rmac_buffer_enqueue(&p_instance_ctrl->tx_pending_buffer_queue, p_write_buffer_node);

    /* Get the descriptor that the hardware uses now. */
    layer3_switch_tx_descriptor_t * p_hw_current_descriptor =
        r_rmac_get_hw_current_tx_descriptor(p_instance_ctrl);

    layer3_switch_tx_descriptor_t * p_target_tx_descriptor_queue =
        (layer3_switch_tx_descriptor_t *) p_extend->p_tx_queue_list[0].queue_cfg.p_descriptor_array;

    layer3_switch_tx_descriptor_t * p_terminal_linkfix_descriptor =
        &(p_target_tx_descriptor_queue[p_extend->p_tx_queue_list[0].queue_cfg.array_length - 1]);

    layer3_switch_tx_descriptor_t * p_setting_descriptor = p_hw_current_descriptor;
    layer3_switch_tx_descriptor_t * p_sent_descriptor    = NULL;

    /* Check hardware to finish sending data */
    if (!((*p_gwca_gwtrc_reg) & (1 << (p_extend->p_tx_queue_list[0].index))))
    {
        /* Set pending buffers to TX descriptors as much as possible, or Retrieve empty buffers. */
        for (uint32_t i = 0; i < (p_extend->p_tx_queue_list[0].queue_cfg.array_length - 1); i++)
        {
            void   * p_sending_buffer    = NULL;
            uint32_t sending_buffer_size = 0;
            uint8_t  ddfw_request        = 0;
            uint8_t  sending_tx_port     = 0;

            /* buffers maybe set in Write. */
            if (LAYER3_SWITCH_DESCRIPTOR_TYPE_FSINGLE == p_setting_descriptor->basic.dt)
            {
                /* Skip this descriptor because this has sending data. */
                /* Set next descriptor pointer with considering back to top. */
                p_setting_descriptor = r_rmac_get_next_tx_descriptor_in_ring_queue(p_setting_descriptor,
                                                                                   p_target_tx_descriptor_queue,
                                                                                   p_terminal_linkfix_descriptor);
                continue;
            }

            /* Retrieve the oldest TX pending buffer. */
            rmac_buffer_node_t * p_sending_buffer_node =
                r_rmac_buffer_dequeue(&p_instance_ctrl->tx_pending_buffer_queue);
            if (NULL != p_sending_buffer_node)
            {
                p_sending_buffer    = p_sending_buffer_node->p_buffer;
                sending_buffer_size = p_sending_buffer_node->size;
                ddfw_request        = p_sending_buffer_node->request_tx_ddfw;
                sending_tx_port     = p_sending_buffer_node->tx_port;
            }
            else
            {
                break;
            }

            /* Each FEMPTY descriptors include a empty buffer. */
            if (LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY == p_setting_descriptor->basic.dt)
            {
                if (NULL != p_sending_buffer_node)
                {
                    /* Reuse the pending_buffer_node and the buffer */
                    p_sending_buffer_node->p_buffer = (void *) p_setting_descriptor->basic.ptr_l;
                    r_rmac_buffer_enqueue(&p_instance_ctrl->tx_empty_buffer_queue, p_sending_buffer_node);
                    p_sending_buffer_node = NULL;

                    /* Reset the descriptor */
                    p_setting_descriptor->basic.ptr_l = (uintptr_t) NULL;
                    p_setting_descriptor->basic.dt    = LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY;
                }
            }

            /* Return the buffer_node to pool. */
            if (NULL != p_sending_buffer_node)
            {
                r_rmac_buffer_enqueue(&p_instance_ctrl->buffer_node_pool, p_sending_buffer_node);
            }

            /* Send the pending buffer when it exists */
            if ((NULL != p_sending_buffer) && (LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY == p_setting_descriptor->basic.dt))
            {
                /* Set the frame to the descriptor. The descriptor type is set at the end of the function. */
                p_sent_descriptor = p_setting_descriptor;
                r_rmac_set_tx_descriptor(p_instance_ctrl,
                                         p_setting_descriptor,
                                         p_sending_buffer,
                                         sending_buffer_size,
                                         ddfw_request,
                                         sending_tx_port);

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1
                if (p_send_ctrl->ipv_enable)
                {
                    p_setting_descriptor->info1_tx.ipv =
                        (uint8_t) (p_send_ctrl->ipv & LAYER3_SWITCH_TX_DESCRIPTOR_IPV_BIT_MASK);
                }
#endif
            }

            /* Set next descriptor pointer with considering back to top. */
            p_setting_descriptor = r_rmac_get_next_tx_descriptor_in_ring_queue(p_setting_descriptor,
                                                                               p_target_tx_descriptor_queue,
                                                                               p_terminal_linkfix_descriptor);
        }

        if (NULL == p_sent_descriptor)
        {
            p_instance_ctrl->p_last_tx_descriptor = p_hw_current_descriptor;
        }
        else
        {
            p_instance_ctrl->p_last_tx_descriptor = p_sent_descriptor;
        }

        /* Request to Send */
        *p_gwca_gwtrc_reg = (*p_gwca_gwtrc_reg) |
                            (1 << ((p_extend->p_tx_queue_list[0].index) % LAYER3_SWITCH_REGISTER_SIZE));
    }

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}                                      /* End of function R_RMAC_Write() */

/**********************************************************************************************************************//**
 * Provides status of Ethernet driver in the user provided pointer. Implements @ref ether_api_t::txStatusGet.
 *
 * @retval  FSP_SUCCESS                  Transmit buffer address is stored in provided p_buffer_address.
 * @retval  FSP_ERR_ASSERTION            Pointer to ETHER control block is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_INVALID_POINTER      p_status is NULL.
 * @retval  FSP_ERR_NOT_FOUND            Transmit buffer address has been overwritten in transmit descriptor.
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_TxStatusGet (ether_ctrl_t * const p_ctrl, void * const p_buffer_address)
{
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;
    fsp_err_t              err;

#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN(NULL != p_buffer_address, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(ETHER_ZEROCOPY_ENABLE == p_instance_ctrl->p_cfg->zerocopy, FSP_ERR_INVALID_MODE);
#endif

    uint8_t ** p_sent_buffer_address = (uint8_t **) p_buffer_address;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* The Buffer which had included a sending data is retrieved from FEMPTY descriptor in ISR callback or Write function. */
    rmac_buffer_node_t * p_last_sended_buffer_node = r_rmac_buffer_dequeue(&p_instance_ctrl->tx_empty_buffer_queue);
    if (NULL != p_last_sended_buffer_node)
    {
        *p_sent_buffer_address              = p_last_sended_buffer_node->p_buffer;
        p_last_sended_buffer_node->p_buffer = NULL;
        p_last_sended_buffer_node->size     = 0;
        r_rmac_buffer_enqueue(&p_instance_ctrl->buffer_node_pool, p_last_sended_buffer_node);
        err = FSP_SUCCESS;
    }
    else
    {
        /* No descriptors have been sent. */
        err = FSP_ERR_NOT_FOUND;
    }

    FSP_CRITICAL_SECTION_EXIT;

    return err;
}                                      /* End of function R_RMAC_TxStatusGet() */

/*******************************************************************************************************************//**
 * Updates the user callback with the option to provide memory for the callback argument structure.
 * Implements @ref ether_api_t::callbackSet.
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            A required pointer is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 * @retval  FSP_ERR_NO_CALLBACK_MEMORY   p_callback is non-secure and p_callback_memory is either secure or NULL.
 **********************************************************************************************************************/
fsp_err_t R_RMAC_CallbackSet (ether_ctrl_t * const          p_api_ctrl,
                              void (                      * p_callback)(ether_callback_args_t *),
                              void * const                  p_context,
                              ether_callback_args_t * const p_callback_memory)
{
    rmac_instance_ctrl_t * p_ctrl = (rmac_instance_ctrl_t *) p_api_ctrl;

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_callback);
    FSP_ERROR_RETURN(RMAC_OPEN == p_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

#if BSP_TZ_SECURE_BUILD && BSP_FEATURE_ETHER_SUPPORTS_TZ_SECURE

    /* Get security state of p_callback */
    bool callback_is_secure =
        (NULL == cmse_check_address_range((void *) p_callback, sizeof(void *), CMSE_AU_NONSECURE));

 #if RMAC_CFG_PARAM_CHECKING_ENABLE

    /* In secure projects, p_callback_memory must be provided in non-secure space if p_callback is non-secure */
    ether_callback_args_t * const p_callback_memory_checked = cmse_check_pointed_object(p_callback_memory,
                                                                                        CMSE_AU_NONSECURE);
    FSP_ERROR_RETURN(callback_is_secure || (NULL != p_callback_memory_checked), FSP_ERR_NO_CALLBACK_MEMORY);
 #endif
#endif

    /* Store callback and context */
#if BSP_TZ_SECURE_BUILD && BSP_FEATURE_ETHER_SUPPORTS_TZ_SECURE
    p_ctrl->p_callback = callback_is_secure ? p_callback :
                         (void (*)(ether_callback_args_t *))cmse_nsfptr_create(p_callback);
#else
    p_ctrl->p_callback = p_callback;
#endif
    p_ctrl->p_context         = p_context;
    p_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/********************************************************************************************************************//**
 * @brief Set configuration for tx frame. This API must call before @ref ether_api_t::write.
 *
 * @retval  FSP_SUCCESS                             Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION                       A pointer argument is NULL.
 * @retval  FSP_ERR_NOT_OPEN                        The control block has not been opened.
 * @retval  FSP_ERR_INVALID_POINTER                 Pointer to an argument is NULL.
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_SetWriteConfig (ether_ctrl_t * const p_ctrl, rmac_write_cfg_t * const p_write_cfg)
{
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(NULL != p_write_cfg, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->write_cfg.tx_timestamp_enable = p_write_cfg->tx_timestamp_enable;

    return FSP_SUCCESS;
}

/********************************************************************************************************************//**
 * @brief Get timestamp of transmitted frame. This API must call after @ref ether_api_t::write.
 *
 * @retval  FSP_SUCCESS                             Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION                       A pointer argument is NULL.
 * @retval  FSP_ERR_NOT_OPEN                        The control block has not been opened.
 * @retval  FSP_ERR_INVALID_POINTER                 Pointer to an argument is NULL.
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_GetTxTimestamp (ether_ctrl_t * const p_ctrl, rmac_timestamp_t * const p_timestamp)
{
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(NULL != p_timestamp, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    p_timestamp->ns        = p_instance_ctrl->tx_timestamp.ns;
    p_timestamp->sec_lower = p_instance_ctrl->tx_timestamp.sec_lower;

    /* Clear timestamp */
    p_instance_ctrl->tx_timestamp.ns        = 0;
    p_instance_ctrl->tx_timestamp.sec_lower = 0;

    FSP_CRITICAL_SECTION_EXIT;

    return FSP_SUCCESS;
}

/********************************************************************************************************************//**
 * @brief Get timestamp of received frame. This API must call before @ref ether_api_t::read.
 *
 * @retval  FSP_SUCCESS                             Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION                       A pointer argument is NULL.
 * @retval  FSP_ERR_NOT_OPEN                        The control block has not been opened.
 * @retval  FSP_ERR_INVALID_POINTER                 Pointer to an argument is NULL.
 ***********************************************************************************************************************/
fsp_err_t R_RMAC_GetRxTimestamp (ether_ctrl_t * const p_ctrl, rmac_timestamp_t * const p_timestamp)
{
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_ctrl;

    /* Check argument */
#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(NULL != p_timestamp, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->p_rx_timestamp = p_timestamp;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RMAC)
 **********************************************************************************************************************/

#if (RMAC_CFG_PARAM_CHECKING_ENABLE)

/*******************************************************************************************************************//**
 * @brief Parameter error check function for open.
 *
 * @param[in] p_instance_ctrl   Pointer to the control block for the channel
 * @param[in] p_cfg             Pointer to the configuration structure specific to UART mode
 *
 * @retval  FSP_SUCCESS                  No parameter error found
 * @retval  FSP_ERR_ASSERTION            Pointer to RMAC control block or configuration structure is NULL
 * @retval  FSP_ERR_INVALID_CHANNEL      Invalid channel number is given.
 * @retval  FSP_ERR_INVALID_POINTER      Pointer to MAC address is NULL.
 * @retval  FSP_ERR_INVALID_ARGUMENT     Buffers are not set in non zero-copy mode.
 * @retval  FSP_ERR_UNSUPPORTED          Padding is not supported. Padding must be disabled.
 **********************************************************************************************************************/
static fsp_err_t rmac_open_param_check (rmac_instance_ctrl_t const * const p_instance_ctrl,
                                        ether_cfg_t const * const          p_cfg)
{
    rmac_extended_cfg_t * p_rmac_extended_cfg;
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(NULL != p_cfg, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(NULL != p_cfg->p_mac_address, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(NULL != p_cfg->p_extend, FSP_ERR_INVALID_POINTER);
    FSP_ERROR_RETURN(BSP_FEATURE_ETHER_NUM_CHANNELS > p_cfg->channel, FSP_ERR_INVALID_CHANNEL);

    if (p_cfg->zerocopy == ETHER_ZEROCOPY_DISABLE)
    {
        FSP_ERROR_RETURN((p_cfg->pp_ether_buffers != NULL), FSP_ERR_INVALID_ARGUMENT);
    }

    /* RMAC does not support padding feature. */
    FSP_ERROR_RETURN(p_cfg->padding == ETHER_PADDING_DISABLE, FSP_ERR_UNSUPPORTED);

    p_rmac_extended_cfg = (rmac_extended_cfg_t *) p_cfg->p_extend;
    FSP_ERROR_RETURN(((NULL != p_rmac_extended_cfg->p_link_monitored_ports) ||
                      (p_rmac_extended_cfg->link_detection == RMAC_LINK_DETECTION_DEFAULT_PORTS_UP)),
                     FSP_ERR_INVALID_POINTER);

    return FSP_SUCCESS;
}

#endif

/***********************************************************************************************************************
 * Function Name: rmac_configure_reception_filter
 * Description  : Configure the ETHA and RMAC feature.
 * Arguments    : channel -
 *                    RMAC channel number
 * Return Value : none
 ***********************************************************************************************************************/
static void rmac_configure_reception_filter (rmac_instance_ctrl_t const * const p_instance_ctrl)
{
    uint32_t mrafc = p_instance_ctrl->p_reg_rmac->MRAFC;

    if (ETHER_PROMISCUOUS_ENABLE == p_instance_ctrl->p_cfg->promiscuous)
    {
        /* Enable promiscuous reception. */
        mrafc = RMAC_REG_MRAFC_PROMISCUOUS_VALUE;
    }
    else
    {
        /* Configure multicast reception features. */
        if (ETHER_MULTICAST_ENABLE == p_instance_ctrl->p_cfg->multicast)
        {
            /* Enable multicast reception. */
            mrafc |= R_RMAC0_MRAFC_MCENE_Msk | R_RMAC0_MRAFC_MCENP_Msk;
        }
        else
        {
            mrafc &= ~(R_RMAC0_MRAFC_MCENE_Msk | R_RMAC0_MRAFC_MCENP_Msk);
        }

        /* Enable broadcast reception. */
        mrafc |= R_RMAC0_MRAFC_BCENE_Msk | R_RMAC0_MRAFC_BCENP_Msk;
    }

    /* Set the broadcast storm filter regardless of the promiscuous mode configuration. */
    if (0 < p_instance_ctrl->p_cfg->broadcast_filter)
    {
        /* Enable the broadcast storm filter */
        mrafc |= R_RMAC0_MRAFC_BCACE_Msk | R_RMAC0_MRAFC_BSTENE_Msk |
                 R_RMAC0_MRAFC_BSTENP_Msk | R_RMAC0_MRAFC_BCACP_Msk;

        /*  Configure how many broadcast frames can be received consecutively. */
        p_instance_ctrl->p_reg_rmac->MRSCE_b.CBFE = (R_RMAC0_MRSCE_CBFE_Msk >> R_RMAC0_MRSCE_CBFE_Pos) &
                                                    (p_instance_ctrl->p_cfg->broadcast_filter - 1);
    }
    else
    {
        mrafc &= ~(R_RMAC0_MRAFC_BSTENE_Msk | R_RMAC0_MRAFC_BSTENP_Msk);
    }

    p_instance_ctrl->p_reg_rmac->MRAFC = mrafc;
}                                      /* End of function rmac_configure_reception_filter() */

/********************************************************************************************************************//**
 * @brief Determines the partner PHY capability through auto-negotiation process. The link abilities
 *        are handled to determine duplex, speed and flow control (PAUSE frames).
 *
 * @param[in] p_instance_ctrl           Pointer to the control block for the channel
 * @param[in] mode                      The operational mode is specified.
 *                                      NO_USE_MAGIC_PACKET_DETECT (0) - Communicate mode usually
 *                                      USE_MAGIC_PACKET_DETECT    (1) - Magic packet detection mode
 * @retval  FSP_SUCCESS                 Processing completed successfully.
 * @retval  FSP_ERR_ASSERTION           Pointer to ETHER control block or configuration structure is NULL.
 * @retval  FSP_ERR_NOT_OPEN            The control block has not been opened.
 * @retval  FSP_ERR_ETHER_ERROR_LINK    Auto-negotiation of PHY-LSI is not completed
 *                                      or result of Auto-negotiation is abnormal.
 *
 * @return                                              See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *                                                      This function calls:
 *                                                          * @ref R_LAYER3_SWITCH_StartDescriptorQueue
 ***********************************************************************************************************************/
static fsp_err_t rmac_do_link (rmac_instance_ctrl_t * const                 p_instance_ctrl,
                               const layer3_switch_magic_packet_detection_t mode)
{
    fsp_err_t err = FSP_SUCCESS;

    rmac_extended_cfg_t          * p_rmac_extended_cfg;
    layer3_switch_extended_cfg_t * p_switch_extended_cfg;
    const ether_phy_instance_t   * p_phy_instance;
    volatile uint32_t            * p_gwca_gwdid_reg;

    layer3_switch_port_cfg_t port_cfg = {0};
    uint32_t                 line_speed_duplex;
    uint32_t                 local_pause;
    uint32_t                 partner_pause;
    fsp_err_t                link_result = FSP_SUCCESS;

#if (RMAC_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl);
    FSP_ERROR_RETURN(RMAC_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_rmac_extended_cfg   = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    p_switch_extended_cfg = (layer3_switch_extended_cfg_t *) p_rmac_extended_cfg->p_ether_switch->p_cfg->p_extend;
    const layer3_switch_instance_ctrl_t * p_ether_switch_ctrl = p_rmac_extended_cfg->p_ether_switch->p_ctrl;

    for (uint8_t j = 0;
         (j <= ((BSP_FEATURE_ETHER_NUM_CHANNELS - 1) / (sizeof(uint32_t) * 8))) && (FSP_SUCCESS == link_result);
         j++)
    {
        /* The ports that have become link up and whose link speed has not been configured yet. */
        uint32_t pending_ports = p_instance_ctrl->last_link_up_ports.link_status[j];

        for (uint8_t i = 0; (pending_ports >= (1U << i)) && (FSP_SUCCESS == link_result); i++)
        {
            if (pending_ports & (1U << i))
            {
                p_phy_instance =
                    (ether_phy_instance_t *) p_switch_extended_cfg->p_ether_phy_instances[i +
                                                                                          (j * (sizeof(uint32_t) * 8))];

                /* Change targets PHY LSI */
                R_RMAC_PHY_ChipSelect(p_phy_instance->p_ctrl, (uint8_t) (i + (j * (sizeof(uint32_t) * 8))));

                /* Call LinkPartnerAbilityGet to configure link speed. */
                link_result = p_phy_instance->p_api->linkPartnerAbilityGet(p_phy_instance->p_ctrl,
                                                                           &line_speed_duplex,
                                                                           &local_pause,
                                                                           &partner_pause);

                if (FSP_SUCCESS == link_result)
                {
                    /* The link speed of this port has been configured. The ports that failed are kept so that they are
                     * configured when this function is called again. */
                    p_instance_ctrl->last_link_up_ports.link_status[j] &= ~(1U << i);
                }
            }
        }
    }

    if (FSP_SUCCESS == link_result)
    {
        /* Set MAC address. */
        port_cfg.p_mac_address = p_instance_ctrl->p_cfg->p_mac_address;

        if (LAYER3_SWITCH_MAGIC_PACKET_DETECTION_DISABLE == mode)
        {
            /*
             * To prevent reception from starting at an invalid descriptor, the queue must be reloaded first.
             * Until then, reception is kept disabled.
             */
            port_cfg.forwarding_to_cpu_enable = false;

            /* Set callback for switch data interrupt. */
            port_cfg.p_callback        = r_rmac_switch_interrupt_callback;
            port_cfg.p_context         = p_instance_ctrl;
            port_cfg.p_callback_memory = NULL;
            R_LAYER3_SWITCH_ConfigurePort(p_rmac_extended_cfg->p_ether_switch->p_ctrl,
                                          p_instance_ctrl->p_cfg->channel,
                                          &port_cfg);

            /* Disable GWCA data interrupts for the RX queues used by this port */
            p_gwca_gwdid_reg = (uint32_t *) ((uintptr_t) &(p_ether_switch_ctrl->p_gwca_reg->GWDID0) +
                                             ((p_rmac_extended_cfg->p_rx_queue_list[0].index / RMAC_REGISTER_SIZE) *
                                              RMAC_INTERRUPT_REGISTER_OFFSET));

            /* Set bit field of this queue. */
            *p_gwca_gwdid_reg = (*p_gwca_gwdid_reg) |
                                (1 << (p_rmac_extended_cfg->p_rx_queue_list[0].index % RMAC_REGISTER_SIZE));

            /* Reload RX queue. */
            if (NULL != p_instance_ctrl->p_cfg->pp_ether_buffers)
            {
                err = R_LAYER3_SWITCH_StartDescriptorQueue(p_rmac_extended_cfg->p_ether_switch->p_ctrl,
                                                           p_rmac_extended_cfg->p_rx_queue_list[0].index);
            }
        }
        else
        {
            /* Disable reception. */
            r_rmac_disable_reception(p_instance_ctrl);

            /* Enable a magic packet interrupt. */
            R_BSP_IrqCfgEnable(p_rmac_extended_cfg->rmpi_irq, p_rmac_extended_cfg->rmpi_ipl, p_instance_ctrl);
            p_instance_ctrl->p_reg_rmac->MMIE2_b.MPDIE = 1;
        }
    }
    else
    {
        err = FSP_ERR_ETHER_ERROR_LINK;
    }

    return err;
}                                      /* End of function rmac_do_link() */

/*******************************************************************************************************************//**
 * @brief Verifies the Ethernet link is up or not.
 *
 * @param[in] p_instance_ctrl   Pointer to the control block for the channel
 *
 * @retval  FSP_SUCCESS:                  Link is up
 * @retval  FSP_ERR_ETHER_ERROR_LINK:     Link is down
 * @return                                              See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *                                                      This function calls:
 *                                                          * @ref R_LAYER3_SWITCH_LinkStatusCheck
 **********************************************************************************************************************/
static fsp_err_t rmac_link_status_check (rmac_instance_ctrl_t * const p_instance_ctrl)
{
    fsp_err_t                             err;
    rmac_extended_cfg_t                 * p_rmac_extended_cfg;
    ether_switch_ctrl_t                 * p_ether_switch_ctrl;
    ether_switch_link_status_bitmaps_t    link_status = {0};
    layer3_switch_target_port_bitmaps_t   default_ports;
    layer3_switch_target_port_bitmaps_t * p_check_ports;

    p_rmac_extended_cfg = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    p_ether_switch_ctrl = p_rmac_extended_cfg->p_ether_switch->p_ctrl;

    if (p_rmac_extended_cfg->link_detection == RMAC_LINK_DETECTION_DEFAULT_PORTS_UP)
    {
        default_ports.ports[p_instance_ctrl->p_cfg->channel / (sizeof(uint32_t) * 8)] =
            (1U << (p_instance_ctrl->p_cfg->channel % (sizeof(uint32_t) * 8)));
        p_check_ports = &default_ports;
    }
    else
    {
        p_check_ports = p_rmac_extended_cfg->p_link_monitored_ports;
    }

    err = R_LAYER3_SWITCH_LinkStatusCheck(p_ether_switch_ctrl, p_check_ports, &link_status);

    if (err == FSP_SUCCESS)
    {
        if (RMAC_LINK_DETECTION_ANY_MONITORED_PORT_UP == p_rmac_extended_cfg->link_detection)
        {
            /* Any monitored port must be link up */
            err = FSP_ERR_ETHER_ERROR_LINK;

            for (uint8_t i = 0; i <= ((BSP_FEATURE_ETHER_NUM_CHANNELS - 1) / (sizeof(uint32_t) * 8)); i++)
            {
                if (0 != (p_check_ports->ports[i] & link_status.link_status[i]))
                {
                    err = FSP_SUCCESS;
                    break;
                }
            }
        }
        else if ((RMAC_LINK_DETECTION_DEFAULT_PORTS_UP == p_rmac_extended_cfg->link_detection) ||
                 (RMAC_LINK_DETECTION_ALL_MONITORED_PORTS_UP == p_rmac_extended_cfg->link_detection))
        {
            /* Default port / all monitored ports must be link up */
            for (uint8_t i = 0; i <= ((BSP_FEATURE_ETHER_NUM_CHANNELS - 1) / (sizeof(uint32_t) * 8)); i++)
            {
                if (p_check_ports->ports[i] != (p_check_ports->ports[i] & link_status.link_status[i]))
                {
                    err = FSP_ERR_ETHER_ERROR_LINK;
                    break;
                }
            }
        }
        else
        {
            ;
        }
    }

    for (uint8_t i = 0; i <= ((BSP_FEATURE_ETHER_NUM_CHANNELS - 1) / (sizeof(uint32_t) * 8)); i++)
    {
        /* Save ports that have just transitioned to link up. The ports whose link speed has not been configured yet
         * (rmac_do_link() failed or the link was not established as a whole) are kept, and the ports that became link
         * down are removed. */
        p_instance_ctrl->last_link_up_ports.link_status[i] =
            (p_instance_ctrl->last_link_up_ports.link_status[i] |
             (link_status.link_status[i] & ~p_instance_ctrl->current_link_up_ports.link_status[i])) &
            link_status.link_status[i];
    }

    /* Update current link up ports for next comparison */
    p_instance_ctrl->current_link_up_ports = link_status;

    return err;
}                                      /* End of function rmac_link_status_check() */

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_instance_ctrl      Pointer to ether instance control block
 * @param[in]     p_callback_args      Pointer to callback args
 **********************************************************************************************************************/
static void rmac_call_callback (rmac_instance_ctrl_t * p_instance_ctrl, ether_callback_args_t * p_callback_args)
{
    ether_callback_args_t args;

    /* Store callback arguments in memory provided by user if available.  This allows callback arguments to be
     * stored in non-secure memory so they can be accessed by a non-secure callback function. */
    ether_callback_args_t * p_args = p_instance_ctrl->p_callback_memory;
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

    p_args->event     = p_callback_args->event;
    p_args->channel   = p_instance_ctrl->p_cfg->channel;
    p_args->p_context = p_instance_ctrl->p_context;

#if BSP_TZ_SECURE_BUILD && BSP_FEATURE_ETHER_SUPPORTS_TZ_SECURE

    /* p_callback can point to a secure function or a non-secure function. */
    if (!cmse_is_nsfptr(p_instance_ctrl->p_callback))
    {
        /* If p_callback is secure, then the project does not need to change security state. */
        p_instance_ctrl->p_callback(p_args);
    }
    else
    {
        /* If p_callback is Non-secure, then the project must change to Non-secure state in order to call the callback. */
        ether_prv_ns_callback p_callback = (ether_prv_ns_callback) (p_instance_ctrl->p_callback);
        p_callback(p_args);
    }

#else

    /* If the project is not Trustzone Secure, then it will never need to change security state in order to call the callback. */
    p_instance_ctrl->p_callback(p_args);
#endif

    if (NULL != p_instance_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_instance_ctrl->p_callback_memory = args;
    }
}

/***********************************************************************************************************************
 * Function Name: rmac_init_descriptors
 * Description  : Initialize descriptors and set buffers to these.
 * Arguments    : channel -
 *                    RMAC channel number
 * Return Value : none
 ***********************************************************************************************************************/
static void rmac_init_descriptors (rmac_instance_ctrl_t * const p_instance_ctrl)
{
    layer3_switch_rx_descriptor_t rx_descriptor = {0};

    rmac_extended_cfg_t * p_extend      = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    uint32_t              buffers_index = 0;
    uint32_t              nodes_index   = 0;
    rmac_buffer_node_t  * p_buffer_node;

    /* Initialize common buffer pool. */
    p_instance_ctrl->buffer_node_pool.p_head      = NULL;
    p_instance_ctrl->buffer_node_pool.p_tail      = NULL;
    p_instance_ctrl->tx_empty_buffer_queue.p_head = NULL;
    p_instance_ctrl->tx_empty_buffer_queue.p_tail = NULL;
    p_instance_ctrl->rx_empty_buffer_queue.p_head = NULL;
    p_instance_ctrl->rx_empty_buffer_queue.p_tail = NULL;

    /* Enable Data interrupt for RX descriptor. */
    rx_descriptor.basic.die = 1;

    /* Initialize variables that used for RX. */
    p_instance_ctrl->next_isr_read_descriptor_index    = 0;
    p_instance_ctrl->rx_completed_buffer_queue.p_head  = NULL;
    p_instance_ctrl->rx_completed_buffer_queue.p_tail  = NULL;
    p_instance_ctrl->rx_unreleased_buffer_queue.p_head = NULL;
    p_instance_ctrl->rx_unreleased_buffer_queue.p_tail = NULL;

    if (NULL != p_instance_ctrl->p_cfg->pp_ether_buffers)
    {
        /* Set initializing buffer count. */
        p_instance_ctrl->rx_initialized_buffer_num = p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1;

        /* Settings for RX descriptors */
        rx_descriptor.basic.ds_h = (RMAC_DESCRIPTOR_FIELD_DS_UPPER_MASK & RMAC_MAXIMUM_FRAME_SIZE) >>
                                   RMAC_DESCRIPTOR_FIELD_DS_UPPER_POSITION;
        rx_descriptor.basic.ds_l = RMAC_DESCRIPTOR_FIELD_DS_LOWER_MASK & RMAC_MAXIMUM_FRAME_SIZE;
        rx_descriptor.basic.dt   = LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY;
    }
    else
    {
        /* Zero-copy: RxBufferUpdate() supplies the buffers again after every link-up. */
        p_instance_ctrl->rx_initialized_buffer_num = 0;
    }

    /* Initialize descriptors of the RX ring queue if buffers are allocated by configuration. */
    for (uint32_t j = 0; j < p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1; j++)
    {
        /* Get a node without buffer. */
        p_buffer_node           = &p_extend->p_buffer_node_list[nodes_index];
        p_buffer_node->p_buffer = NULL;
        nodes_index++;

        if (NULL != p_instance_ctrl->p_cfg->pp_ether_buffers)
        {
            rx_descriptor.basic.ptr_h =
                (RMAC_DESCRIPTOR_FIELD_PTR_UPPER_MASK &
                 (uint64_t) (uintptr_t) p_instance_ctrl->p_cfg->pp_ether_buffers[buffers_index]) >>
                RMAC_DESCRIPTOR_FIELD_PTR_UPPER_POSITION;
            rx_descriptor.basic.ptr_l = RMAC_DESCRIPTOR_FIELD_PTR_LOWER_MASK &
                                        (uintptr_t) p_instance_ctrl->p_cfg->pp_ether_buffers[buffers_index];

            /* Set data to descriptor. */
            R_LAYER3_SWITCH_SetDescriptor(p_extend->p_ether_switch->p_ctrl,
                                          p_extend->p_rx_queue_list[0].index,
                                          (void *) &rx_descriptor);

            /* Add to RX buffer pool without a buffer. */
            r_rmac_buffer_enqueue(&p_instance_ctrl->buffer_node_pool, p_buffer_node);
            buffers_index++;
        }
        else
        {
            /* Add to buffer_node_pool because this node has no buffer. */
            r_rmac_buffer_enqueue(&p_instance_ctrl->buffer_node_pool, p_buffer_node);
        }
    }

    /* Set LINKFIX to the terminal descriptor for the ring descriptor queue */
    uint32_t terminal_descriptor_index = p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1;
    layer3_switch_rx_descriptor_t * p_target_rx_descriptor_queue =
        (layer3_switch_rx_descriptor_t *) p_extend->p_rx_queue_list[0].queue_cfg.p_descriptor_array;
    layer3_switch_rx_descriptor_t * p_terminal_linkfix_rx_descriptor =
        &(p_target_rx_descriptor_queue[terminal_descriptor_index]);
    layer3_switch_rx_descriptor_t * p_start_rx_descriptor = &(p_target_rx_descriptor_queue[0]);
    rx_descriptor.basic.ptr_h =
        (RMAC_DESCRIPTOR_FIELD_PTR_UPPER_MASK &
         (uint64_t) (uintptr_t) p_start_rx_descriptor) >>
        RMAC_DESCRIPTOR_FIELD_PTR_UPPER_POSITION;
    rx_descriptor.basic.ptr_l = RMAC_DESCRIPTOR_FIELD_PTR_LOWER_MASK &
                                (uintptr_t) p_start_rx_descriptor;
    rx_descriptor.basic.dt   = LAYER3_SWITCH_DESCRIPTOR_TYPE_LINKFIX;
    rx_descriptor.basic.ds_h = 0;
    rx_descriptor.basic.ds_l = 0;
    rx_descriptor.basic.die  = 0;
    memcpy(p_terminal_linkfix_rx_descriptor, &rx_descriptor, sizeof(layer3_switch_rx_descriptor_t));

    /* Save the remaining reception buffers as reserves. */
    if (NULL != p_instance_ctrl->p_cfg->pp_ether_buffers)
    {
        while (nodes_index < p_instance_ctrl->p_cfg->num_rx_descriptors)
        {
            p_buffer_node           = &p_extend->p_buffer_node_list[nodes_index];
            p_buffer_node->p_buffer = p_instance_ctrl->p_cfg->pp_ether_buffers[buffers_index];
            r_rmac_buffer_enqueue(&p_instance_ctrl->rx_empty_buffer_queue, p_buffer_node);
            nodes_index++;
            buffers_index++;
        }
    }

    /* Settings for TX descriptors.*/
    layer3_switch_tx_descriptor_t tx_descriptor = {0};

    /* Initialize variables that used for TX. */
    p_instance_ctrl->p_next_reclaim_tx_descriptor   = NULL;
    p_instance_ctrl->p_last_tx_descriptor           = NULL;
    p_instance_ctrl->tx_pending_buffer_queue.p_head = NULL;
    p_instance_ctrl->tx_pending_buffer_queue.p_tail = NULL;

    /* Set descriptor type as terminate descriptor. TX descriptors will be set actual buffer in Write() API. */
    tx_descriptor.basic.dt    = LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY;
    tx_descriptor.basic.ptr_h = 0;
    tx_descriptor.basic.ptr_l = (uintptr_t) NULL;
    tx_descriptor.basic.ds_h  = 0;
    tx_descriptor.basic.ds_l  = 0;
    tx_descriptor.basic.die   = 0;
    tx_descriptor.basic.ds_l  = 0;

    /* Initialize descriptors of the TX ring queue */
    for (uint32_t j = 0; j < p_extend->p_tx_queue_list[0].queue_cfg.array_length - 1; j++)
    {
        /* Set data to descriptor. */
        R_LAYER3_SWITCH_SetDescriptor(p_extend->p_ether_switch->p_ctrl,
                                      p_extend->p_tx_queue_list[0].index,
                                      (void *) &tx_descriptor);
    }

    /* Set LINKFIX to the terminal descriptor for the ring descriptor queue */
    terminal_descriptor_index = p_extend->p_tx_queue_list[0].queue_cfg.array_length - 1;
    layer3_switch_tx_descriptor_t * p_target_tx_descriptor_queue =
        (layer3_switch_tx_descriptor_t *) p_extend->p_tx_queue_list[0].queue_cfg.p_descriptor_array;
    layer3_switch_tx_descriptor_t * p_terminal_linkfix_tx_descriptor =
        &(p_target_tx_descriptor_queue[terminal_descriptor_index]);
    layer3_switch_tx_descriptor_t * p_start_tx_descriptor = &(p_target_tx_descriptor_queue[0]);
    tx_descriptor.basic.ptr_h =
        (RMAC_DESCRIPTOR_FIELD_PTR_UPPER_MASK &
         (uint64_t) (uintptr_t) p_start_tx_descriptor) >>
        RMAC_DESCRIPTOR_FIELD_PTR_UPPER_POSITION;
    tx_descriptor.basic.ptr_l = RMAC_DESCRIPTOR_FIELD_PTR_LOWER_MASK &
                                (uintptr_t) p_start_tx_descriptor;
    tx_descriptor.basic.dt   = LAYER3_SWITCH_DESCRIPTOR_TYPE_LINKFIX;
    tx_descriptor.basic.ds_h = 0;
    tx_descriptor.basic.ds_l = 0;
    tx_descriptor.basic.die  = 0;
    memcpy(p_terminal_linkfix_tx_descriptor, &tx_descriptor, sizeof(layer3_switch_tx_descriptor_t));

    /* Performing a null transmission to initialize the TX queue.  */
    R_LAYER3_SWITCH_StartDescriptorQueue(p_extend->p_ether_switch->p_ctrl, p_extend->p_tx_queue_list[0].index);

    /* Save the remaining transmit buffers as reserves. */
    while (nodes_index < p_extend->buffer_node_num)
    {
        p_buffer_node = &p_extend->p_buffer_node_list[nodes_index];
        nodes_index++;
        if ((p_instance_ctrl->p_cfg->pp_ether_buffers != NULL) &&
            (ETHER_ZEROCOPY_DISABLE == p_instance_ctrl->p_cfg->zerocopy) &&
            (buffers_index < (p_instance_ctrl->p_cfg->num_tx_descriptors + p_instance_ctrl->p_cfg->num_rx_descriptors)))
        {
            p_buffer_node->p_buffer = p_instance_ctrl->p_cfg->pp_ether_buffers[buffers_index];
            r_rmac_buffer_enqueue(&p_instance_ctrl->tx_empty_buffer_queue, p_buffer_node);
            buffers_index++;
        }
        else
        {
            r_rmac_buffer_enqueue(&p_instance_ctrl->buffer_node_pool, p_buffer_node);
        }
    }
}                                      /* End of function ether_init_descriptors() */

/***********************************************************************************************************************
 * Function Name: rmac_init_buffers
 * Description  : The driver buffers are initialized.
 * Arguments    : p_instance_ctrl -
 *                    RMAC control block.
 * Return Value : none
 ***********************************************************************************************************************/
static void rmac_init_buffers (rmac_instance_ctrl_t * const p_instance_ctrl)
{
    uint32_t i;
    uint32_t buffer_num;

    if (NULL != p_instance_ctrl->p_cfg->pp_ether_buffers)
    {
        if (ETHER_ZEROCOPY_DISABLE == p_instance_ctrl->p_cfg->zerocopy)
        {
            buffer_num =
                (uint32_t) (p_instance_ctrl->p_cfg->num_tx_descriptors +
                            p_instance_ctrl->p_cfg->num_rx_descriptors);
        }
        else
        {
            buffer_num = (uint32_t) p_instance_ctrl->p_cfg->num_rx_descriptors;
        }

        for (i = 0; i < buffer_num; i++)
        {
            memset(p_instance_ctrl->p_cfg->pp_ether_buffers[i], 0x00, p_instance_ctrl->p_cfg->ether_buffer_size);
        }
    }
}                                      /* End of function rmac_init_buffers() */

/*******************************************************************************************************************//**
 * @brief Creates the TX and RX descriptor queues in the layer 3 switch.
 *
 * @retval  FSP_SUCCESS                         Processing completed successfully.
 * @return                                              See @ref RENESAS_ERROR_CODES or functions called by this function for other possible return codes.
 *                                                      This function calls:
 *                                                          * @ref R_LAYER3_SWITCH_CreateDescriptorQueue
 **********************************************************************************************************************/
static fsp_err_t rmac_init_descriptor_queues (rmac_instance_ctrl_t * const p_instance_ctrl)
{
    rmac_extended_cfg_t * p_extend = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    fsp_err_t             err      = FSP_SUCCESS;

    /* Initialize TX queues. */
    err = R_LAYER3_SWITCH_CreateDescriptorQueue(p_extend->p_ether_switch->p_ctrl,
                                                &p_extend->p_tx_queue_list[0].index,
                                                &p_extend->p_tx_queue_list[0].queue_cfg);

#if LAYER3_SWITCH_CFG_GPTP_ENABLE
    if (FSP_SUCCESS == err)
    {
        /* Initialize TS queues. */
        err = R_LAYER3_SWITCH_CreateDescriptorQueue(p_extend->p_ether_switch->p_ctrl,
                                                    &p_extend->p_ts_queue->index,
                                                    &p_extend->p_ts_queue->queue_cfg);
    }
#endif

    if (FSP_SUCCESS == err)
    {
        /* Initialize RX queues. */
        err = R_LAYER3_SWITCH_CreateDescriptorQueue(p_extend->p_ether_switch->p_ctrl,
                                                    &p_extend->p_rx_queue_list[0].index,
                                                    &p_extend->p_rx_queue_list[0].queue_cfg);
    }

    return err;
}

/*******************************************************************************************************************
 * Disable reception on this port.
 **********************************************************************************************************************/
static void r_rmac_disable_reception (rmac_instance_ctrl_t * p_instance_ctrl)
{
    rmac_extended_cfg_t * p_extend =
        (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    layer3_switch_instance_ctrl_t * p_ether_switch_ctrl = p_extend->p_ether_switch->p_ctrl;
    layer3_switch_rx_descriptor_t   rx_descriptor       = {0};

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Disable port-based forwarding of the ports of the RX queue and RX data interrupt. */
    r_rmac_layer3_switch_stop_rx_descriptor_queue((ether_ctrl_t *) p_instance_ctrl);

    /* Reset queue status to execute R_LAYER3_SWITCH_SetDescriptor. */
    uint32_t rx_ring_queue_index = p_extend->p_rx_queue_list[0].index;
    p_ether_switch_ctrl->p_queues_status[rx_ring_queue_index].rx_available = false;
    p_ether_switch_ctrl->p_queues_status[rx_ring_queue_index].head         = 0;
    p_ether_switch_ctrl->p_queues_status[rx_ring_queue_index].tail         = 0;

    /* Set the all RX descriptors to stop state. */
    rx_descriptor.basic.dt = LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY;

    for (uint32_t i = 0; i < p_extend->p_rx_queue_list[0].queue_cfg.array_length; i++)
    {
        R_LAYER3_SWITCH_SetDescriptor(p_extend->p_ether_switch->p_ctrl,
                                      p_extend->p_rx_queue_list[0].index,
                                      (void *) &rx_descriptor);
    }

    /* Reset queue status to set descriptors when executing R_LAYER3_SWITCH_SetDescriptor again. */
    p_ether_switch_ctrl->p_queues_status[rx_ring_queue_index].rx_available = false;
    p_ether_switch_ctrl->p_queues_status[rx_ring_queue_index].head         = 0;
    p_ether_switch_ctrl->p_queues_status[rx_ring_queue_index].tail         = 0;

    FSP_CRITICAL_SECTION_EXIT;
}

/** Get the node from head of the queue and remove it. */
static rmac_buffer_node_t * r_rmac_buffer_dequeue (rmac_buffer_queue_t * p_queue)
{
    /* Use critical section to prevent concurrent access to the queue. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    rmac_buffer_node_t * p_node = p_queue->p_head;
    if (NULL != p_node)
    {
        p_queue->p_head = p_node->p_next;
        if (NULL == p_queue->p_head)
        {
            /* If the queue become empty, set the tail to the empty. */
            p_queue->p_tail = NULL;
        }

        p_node->p_next = NULL;
    }

    FSP_CRITICAL_SECTION_EXIT;

    return p_node;
}

/** Add the node to tail of the queue.  */
static void r_rmac_buffer_enqueue (rmac_buffer_queue_t * p_queue, rmac_buffer_node_t * p_node)
{
    /* Use critical section to prevent concurrent access to the queue. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* To add as a terminal node, set the next node to NULL. */
    if (NULL != p_node)
    {
        p_node->p_next = NULL;

        if (NULL != p_queue->p_tail)
        {
            p_queue->p_tail->p_next = p_node;
        }
        else
        {
            /* If the queue is empty, set the node also to the head. */
            p_queue->p_head = p_node;
        }

        p_queue->p_tail = p_node;
    }

    FSP_CRITICAL_SECTION_EXIT;
}

/*
 * Get the pointer of next TX descriptor in the ring queue. The hardware may point to the terminal LINKFIX descriptor
 * (GWAARSR1), and the next one of it is the first descriptor.
 */
static layer3_switch_tx_descriptor_t * r_rmac_get_next_tx_descriptor_in_ring_queue (
    layer3_switch_tx_descriptor_t * p_current_tx_descriptor,
    layer3_switch_tx_descriptor_t * p_begin_tx_descriptor,
    layer3_switch_tx_descriptor_t * p_terminal_linkfix_tx_descriptor)
{
    layer3_switch_tx_descriptor_t * p_checking_descriptor = p_begin_tx_descriptor;

    if (p_current_tx_descriptor != p_terminal_linkfix_tx_descriptor)
    {
        p_checking_descriptor = (p_current_tx_descriptor + 1);
        if (p_checking_descriptor == p_terminal_linkfix_tx_descriptor)
        {
            p_checking_descriptor = p_begin_tx_descriptor;
        }
    }

    return p_checking_descriptor;
}

/*
 * Get the pointer of next RX descriptor in the ring queue. The next one of the terminal LINKFIX descriptor is the first
 * descriptor in the same way as the TX descriptors.
 */
static layer3_switch_rx_descriptor_t * r_rmac_get_next_rx_descriptor_in_ring_queue (
    layer3_switch_rx_descriptor_t * p_current_rx_descriptor,
    layer3_switch_rx_descriptor_t * p_begin_rx_descriptor,
    layer3_switch_rx_descriptor_t * p_terminal_linkfix_rx_descriptor)
{
    layer3_switch_rx_descriptor_t * p_checking_descriptor = p_begin_rx_descriptor;

    if (p_current_rx_descriptor != p_terminal_linkfix_rx_descriptor)
    {
        p_checking_descriptor = (p_current_rx_descriptor + 1);
        if (p_checking_descriptor == p_terminal_linkfix_rx_descriptor)
        {
            p_checking_descriptor = p_begin_rx_descriptor;
        }
    }

    return p_checking_descriptor;
}

/* Store the information of the received frame in the RX descriptor to the buffer node. */
static void r_rmac_set_received_frame_to_node (rmac_buffer_node_t                  * p_node,
                                               layer3_switch_rx_descriptor_t const * p_descriptor)
{
    p_node->p_buffer = (void *) (uintptr_t) p_descriptor->basic.ptr_l;
    p_node->size     = (uint32_t) ((p_descriptor->basic.ds_h << RMAC_DESCRIPTOR_FIELD_DS_UPPER_POSITION) +
                                   p_descriptor->basic.ds_l);
    p_node->rx_port = (uint8_t) p_descriptor->info1_rx.spn;
#if LAYER3_SWITCH_CFG_GPTP_ENABLE

    /* Get timestamp. */
    if (1 == p_descriptor->reception_ethernet_descriptor.tsv)
    {
        p_node->timestamp.ns        = p_descriptor->reception_ethernet_descriptor.tsns;
        p_node->timestamp.sec_lower = p_descriptor->reception_ethernet_descriptor.tss;
    }
    else
    {
        p_node->timestamp.ns        = 0;
        p_node->timestamp.sec_lower = 0;
    }
#endif
}

/*
 * Get the TX descriptor that the hardware is working on, or processes next (GWAARSR1). The hardware may point to the
 * terminal LINKFIX descriptor. It processes the first descriptor next, and the LINKFIX descriptor must not be
 * overwritten by a frame.
 */
static layer3_switch_tx_descriptor_t * r_rmac_get_hw_current_tx_descriptor (rmac_instance_ctrl_t * p_instance_ctrl)
{
    rmac_extended_cfg_t           * p_extend               = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    layer3_switch_instance_ctrl_t * p_switch_instance_ctrl = p_extend->p_ether_switch->p_ctrl;
    layer3_switch_tx_descriptor_t * p_begin_descriptor     =
        (layer3_switch_tx_descriptor_t *) p_extend->p_tx_queue_list[0].queue_cfg.p_descriptor_array;
    layer3_switch_tx_descriptor_t * p_terminal_descriptor =
        &(p_begin_descriptor[p_extend->p_tx_queue_list[0].queue_cfg.array_length - 1]);

    /* Set dummy value to clear AXI searching address. */
    p_switch_instance_ctrl->p_gwca_reg->GWAARSS_b.AARA = R_GWCA0_GWAARSS_AARA_Msk &
                                                         ((p_extend->p_tx_queue_list[0].index) + 1);
    FSP_HARDWARE_REGISTER_WAIT(p_switch_instance_ctrl->p_gwca_reg->GWAARSR0_b.AARS, 0);

    /* Get descriptor address that hardware use now. */
    p_switch_instance_ctrl->p_gwca_reg->GWAARSS_b.AARA = R_GWCA0_GWAARSS_AARA_Msk &
                                                         (p_extend->p_tx_queue_list[0].index);
    FSP_HARDWARE_REGISTER_WAIT(p_switch_instance_ctrl->p_gwca_reg->GWAARSR0_b.AARS, 0);

    layer3_switch_tx_descriptor_t * p_hw_current_descriptor =
        (layer3_switch_tx_descriptor_t *) p_switch_instance_ctrl->p_gwca_reg->GWAARSR1;

    if (p_hw_current_descriptor == p_terminal_descriptor)
    {
        p_hw_current_descriptor = p_begin_descriptor;
    }

    return p_hw_current_descriptor;
}

/*
 * Set the frame to the TX descriptor. The hardware may be processing the descriptors before this one while the queue is
 * running (the TX interrupt handler adds the descriptor), and it takes the descriptor as valid as soon as the
 * descriptor type is changed from LEMPTY to FSINGLE. So the descriptor type is written last, after the other fields
 * are completed.
 */
static void r_rmac_set_tx_descriptor (rmac_instance_ctrl_t          * p_instance_ctrl,
                                      layer3_switch_tx_descriptor_t * p_descriptor,
                                      void                          * p_buffer,
                                      uint32_t                        size,
                                      uint8_t                         ddfw_request,
                                      uint8_t                         tx_port)
{
    rmac_extended_cfg_t          * p_extend               = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    layer3_switch_extended_cfg_t * p_layer3_switch_extend =
        (layer3_switch_extended_cfg_t *) p_extend->p_ether_switch->p_cfg->p_extend;

    /* Set the buffer address to the descriptor. */
    p_descriptor->basic.ptr_h =
        (RMAC_DESCRIPTOR_FIELD_PTR_UPPER_MASK & (uint64_t) (uintptr_t) (p_buffer)) >>
        RMAC_DESCRIPTOR_FIELD_PTR_UPPER_POSITION;
    p_descriptor->basic.ptr_l = RMAC_DESCRIPTOR_FIELD_PTR_LOWER_MASK & (uintptr_t) (p_buffer);

    /* Configure transmission descriptor. */
    p_descriptor->basic.ds_h = (RMAC_DESCRIPTOR_FIELD_DS_UPPER_MASK & (size)) >>
                               RMAC_DESCRIPTOR_FIELD_DS_UPPER_POSITION;
    p_descriptor->basic.ds_l = RMAC_DESCRIPTOR_FIELD_DS_LOWER_MASK & (size);
    p_descriptor->basic.die  = 1;

    /* Configure the direct descriptor forwarding. */
    if (ddfw_request)
    {
        /* Requests for each buffer are given superior priority. */
        p_descriptor->info1_tx.fmt = RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_DIRECT;
        p_descriptor->info1_tx.dv  = RMAC_DESCRIPTOR_FIELD_DV_MASK & (1 << tx_port);
    }
    else if ((p_extend->transmission_descriptor_format & 0x1))
    {
        /* This is being left in place to maintain compatibility. */
        p_descriptor->info1_tx.fmt = (uint8_t) (p_extend->transmission_descriptor_format & 0x1);
        p_descriptor->info1_tx.dv  = RMAC_DESCRIPTOR_FIELD_DV_MASK & (1 << p_instance_ctrl->p_cfg->channel);
    }
    else
    {
        p_descriptor->info1_tx.fmt = RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_ETHERNET;
        p_descriptor->info1_tx.dv  = 0;
    }

    if (RMAC_WRITE_CFG_TX_TIMESTAMP_ENABLE == p_instance_ctrl->write_cfg.tx_timestamp_enable)
    {
        p_descriptor->info1_tx.txc = 1;
        p_descriptor->info1_tx.tn  =
            (uint8_t) (p_layer3_switch_extend->gptp_timer_numbers[p_instance_ctrl->p_cfg->channel] & 0x1);
        p_descriptor->info1_tx.tsun =
            ((uint8_t) ((p_instance_ctrl->p_cfg->channel & RMAC_TS_CHANNEL_MASK) << RMAC_TS_SEQUENCE_NUMBER_POS) |
             (uint8_t) ((p_instance_ctrl->tx_timestamp_seq_num) & RMAC_TS_SEQUENCE_NUMBER_MASK));

        p_instance_ctrl->tx_timestamp_seq_num = (p_instance_ctrl->tx_timestamp_seq_num + 1) &
                                                RMAC_TS_SEQUENCE_NUMBER_MASK;
    }
    else
    {
        p_descriptor->info1_tx.txc  = 0;
        p_descriptor->info1_tx.tn   = 0;
        p_descriptor->info1_tx.tsun = 0;
    }

    /* The hardware uses the descriptor when the descriptor type is changed. Complete the other fields before it, and
     * make the descriptor visible to the hardware before the caller requests to send. */
    FSP_DSB();
    p_descriptor->basic.dt = LAYER3_SWITCH_DESCRIPTOR_TYPE_FSINGLE;
    FSP_DSB();
}

/*
 * Check whether all the descriptors of the ring hold the received frames. The descriptor before the oldest unread one is
 * the newest one, so it holds a frame only when the received frames occupy the whole ring.
 */
static bool r_rmac_is_rx_ring_full (layer3_switch_rx_descriptor_t const * p_reading_descriptor,
                                    layer3_switch_rx_descriptor_t const * p_begin_rx_descriptor,
                                    layer3_switch_rx_descriptor_t const * p_terminal_linkfix_rx_descriptor)
{
    bool full = false;

    if (p_terminal_linkfix_rx_descriptor != p_begin_rx_descriptor)
    {
        layer3_switch_rx_descriptor_t const * p_newest_descriptor =
            (p_reading_descriptor == p_begin_rx_descriptor) ? (p_terminal_linkfix_rx_descriptor - 1) :
            (p_reading_descriptor - 1);

        full = (LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY != p_newest_descriptor->basic.dt) &&
               (LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY != p_newest_descriptor->basic.dt) &&
               (LAYER3_SWITCH_DESCRIPTOR_TYPE_LINKFIX != p_newest_descriptor->basic.dt);
    }

    return full;
}

/* Stop the ring RX descriptor queue. */
static void r_rmac_layer3_switch_stop_rx_descriptor_queue (ether_ctrl_t * p_ctrl)
{
    rmac_instance_ctrl_t          * p_instance_ctrl        = (rmac_instance_ctrl_t *) p_ctrl;
    rmac_extended_cfg_t           * p_extend               = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    layer3_switch_instance_ctrl_t * p_switch_instance_ctrl = p_extend->p_ether_switch->p_ctrl;
    volatile uint32_t             * p_mfwd_fwpbfc_reg;

    /*
     * Disable port-based forwarding to prevent AXI error before disabling data interrupts.
     * The RX queue receives the frames of all the ports in the ports of the queue (port-based forwarding for
     * reception), so the forwarding of all of them is disabled, not only the forwarding of the port of this channel.
     */
    uint32_t stopping_ports = p_extend->p_rx_queue_list[0].queue_cfg.ports | (1U << p_instance_ctrl->p_cfg->channel);
    for (uint32_t port = 0; port < BSP_FEATURE_ETHER_NUM_CHANNELS; port++)
    {
        if (0U != (stopping_ports & (1U << port)))
        {
            p_mfwd_fwpbfc_reg =
                (uint32_t *) ((uintptr_t) &(R_MFWD->FWPBFC0) + (port * RMAC_FWPBFC_REGISTER_OFFSET));
            *p_mfwd_fwpbfc_reg &= ~R_MFWD_FWPBFC0_PBDV_P2_Msk;
        }
    }

    /* Disable GWCA data interrupts for the RX queues used by this port */
    volatile uint32_t * p_gwca_gwdid_reg;
    p_gwca_gwdid_reg = (uint32_t *) ((uintptr_t) &(p_switch_instance_ctrl->p_gwca_reg->GWDID0) +
                                     ((p_extend->p_rx_queue_list[0].index / RMAC_REGISTER_SIZE) *
                                      RMAC_INTERRUPT_REGISTER_OFFSET));

    /* Set bit field of this queue. */
    *p_gwca_gwdid_reg = (*p_gwca_gwdid_reg) | (1 << (p_extend->p_rx_queue_list[0].index % RMAC_REGISTER_SIZE));
}

#if LAYER3_SWITCH_CFG_GPTP_ENABLE
static fsp_err_t r_rmac_get_tx_timestamp (rmac_instance_ctrl_t * p_instance_ctrl)
{
    fsp_err_t             err                 = FSP_ERR_NOT_FOUND;
    rmac_extended_cfg_t * p_rmac_extended_cfg = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    err = R_LAYER3_SWITCH_GetTxTimestamp(p_rmac_extended_cfg->p_ether_switch->p_ctrl,
                                         p_rmac_extended_cfg->p_ts_queue->index,
                                         ((uint32_t) (p_instance_ctrl->p_cfg->channel << RMAC_TS_SEQUENCE_NUMBER_POS) |
                                          ((p_instance_ctrl->tx_timestamp_seq_num - 1) & RMAC_TS_SEQUENCE_NUMBER_MASK)),
                                         (layer3_switch_timestamp_t *) &p_instance_ctrl->tx_timestamp);

    return err;
}

#endif

/***********************************************************************************************************************
 * Function Name: r_rmac_switch_interrupt_callback
 * Description  : Callback for RX/TX data interrupts. This function set to switch module callback.
 *                The user callback is notified of the event that corresponds to the interrupt.
 ***********************************************************************************************************************/
static void r_rmac_switch_interrupt_callback (ether_switch_callback_args_t * p_args)
{
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) p_args->p_context;
    rmac_extended_cfg_t  * p_extend        = (rmac_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    /* The event is set at the head of each case. If it were left 0, ETHER_EVENT_WAKEON_LAN would be notified. */
    ether_callback_args_t callback_args = {0};
    rmac_buffer_node_t  * p_buffer_node = NULL;

    switch (p_args->event)
    {
        case ETHER_SWITCH_EVENT_TX_COMPLETE:
        {
            layer3_switch_tx_descriptor_t * p_target_tx_descriptor_queue =
                (layer3_switch_tx_descriptor_t *) p_extend->p_tx_queue_list[0].queue_cfg.p_descriptor_array;
            layer3_switch_tx_descriptor_t * p_terminal_linkfix_descriptor =
                &(p_target_tx_descriptor_queue[p_extend->p_tx_queue_list[0].queue_cfg.array_length - 1]);

            /* Notify TX_COMPLETE for every TX interrupt even when there is nothing to reclaim. */
            callback_args.event = ETHER_EVENT_TX_COMPLETE;

            /* Reclaim finished buffers. The descriptors from the oldest one that has not been reclaimed to the one
             * before the descriptor that the hardware is working on have been sent. Several descriptors are
             * reclaimed at once when the TX interrupts are merged. */
            layer3_switch_tx_descriptor_t * p_checking_finished_descriptor =
                p_instance_ctrl->p_next_reclaim_tx_descriptor;
            if (NULL == p_instance_ctrl->p_next_reclaim_tx_descriptor)
            {
                if (NULL != p_instance_ctrl->p_last_tx_descriptor)
                {
                    p_checking_finished_descriptor = p_instance_ctrl->p_last_tx_descriptor;
                }
                else
                {
                    break;
                }
            }

            layer3_switch_tx_descriptor_t * p_reclaim_end_descriptor =
                r_rmac_get_hw_current_tx_descriptor(p_instance_ctrl);

            for (uint32_t i = 0; i < (p_extend->p_tx_queue_list[0].queue_cfg.array_length - 1); i++)
            {
                if (p_checking_finished_descriptor == p_reclaim_end_descriptor)
                {
                    /* The hardware is working on this descriptor, or processes it next. */
                    break;
                }

                if (LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY == p_checking_finished_descriptor->basic.dt)
                {
                    if (p_checking_finished_descriptor->info1_tx.txc & 0x1)
                    {
#if LAYER3_SWITCH_CFG_GPTP_ENABLE

                        /* Get TX time-stamp */
                        for (uint32_t k = 0; k < RMAC_GET_TX_TIMESTAMP_WAIT_TIME; k++)
                        {
                            /* If found tx timestamp, break from wait time. */
                            if (FSP_SUCCESS == r_rmac_get_tx_timestamp(p_instance_ctrl))
                            {
                                /* Don't do duplicated search */
                                p_checking_finished_descriptor->info1_tx.txc = 0;
                                break;
                            }
                        }

                        /* Clear write configuration for next write */
                        p_instance_ctrl->write_cfg.tx_timestamp_enable = 0;
#endif
                    }

                    rmac_buffer_node_t * p_finished_buffer_node = r_rmac_buffer_dequeue(
                        &p_instance_ctrl->buffer_node_pool);
                    if (NULL != p_finished_buffer_node)
                    {
                        /* Reuse the pending_buffer_node and the buffer */
                        p_finished_buffer_node->p_buffer = (void *) p_checking_finished_descriptor->basic.ptr_l;
                        r_rmac_buffer_enqueue(&p_instance_ctrl->tx_empty_buffer_queue, p_finished_buffer_node);
                        p_finished_buffer_node = NULL;

                        /* Reset the descriptor. */
                        p_checking_finished_descriptor->basic.ptr_l = (uintptr_t) NULL;
                        p_checking_finished_descriptor->basic.dt    = LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY;
                    }
                    else
                    {
                        /* Buffer_node shortage. Retry from this descriptor after. */
                        break;
                    }
                }
                else if (LAYER3_SWITCH_DESCRIPTOR_TYPE_FSINGLE == p_checking_finished_descriptor->basic.dt)
                {
                    /* This descriptor is being sent. The following descriptors are not finished yet. */
                    break;
                }
                else
                {
                    /* LEMPTY: This descriptor has already been reclaimed. */
                }

                p_checking_finished_descriptor =
                    r_rmac_get_next_tx_descriptor_in_ring_queue(p_checking_finished_descriptor,
                                                                p_target_tx_descriptor_queue,
                                                                p_terminal_linkfix_descriptor);
            }

            /* The oldest descriptor that has not been reclaimed. The next interrupt starts from here. */
            p_instance_ctrl->p_next_reclaim_tx_descriptor = p_checking_finished_descriptor;

            /* Get the descriptor that the hardware uses now. */
            layer3_switch_instance_ctrl_t * p_switch_instance_ctrl  = p_extend->p_ether_switch->p_ctrl;
            layer3_switch_tx_descriptor_t * p_hw_current_descriptor =
                r_rmac_get_hw_current_tx_descriptor(p_instance_ctrl);

            layer3_switch_tx_descriptor_t * p_setting_descriptor = p_hw_current_descriptor;
            layer3_switch_tx_descriptor_t * p_sent_descriptor    = NULL;

            /* Send pending buffers. */
            for (uint32_t i = 0; i < (p_extend->p_tx_queue_list[0].queue_cfg.array_length - 1); i++)
            {
                void   * p_sending_buffer    = NULL;
                uint32_t sending_buffer_size = 0;
                uint8_t  ddfw_request        = 0;
                uint8_t  sending_tx_port     = 0;

                /* buffers maybe set in Write. */
                if (LAYER3_SWITCH_DESCRIPTOR_TYPE_FSINGLE == p_setting_descriptor->basic.dt)
                {
                    /* Skip this descriptor because this has sending data. */
                    p_setting_descriptor = r_rmac_get_next_tx_descriptor_in_ring_queue(p_setting_descriptor,
                                                                                       p_target_tx_descriptor_queue,
                                                                                       p_terminal_linkfix_descriptor);
                    continue;
                }

                /* Retrieve the oldest TX pending buffer. */
                rmac_buffer_node_t * p_sending_buffer_node = r_rmac_buffer_dequeue(
                    &p_instance_ctrl->tx_pending_buffer_queue);
                if (NULL != p_sending_buffer_node)
                {
                    p_sending_buffer    = p_sending_buffer_node->p_buffer;
                    sending_buffer_size = p_sending_buffer_node->size;
                    ddfw_request        = p_sending_buffer_node->request_tx_ddfw;
                    sending_tx_port     = p_sending_buffer_node->tx_port;
                }
                else
                {
                    break;
                }

                /* Each FEMPTY descriptors include a empty buffer. */
                if (LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY == p_setting_descriptor->basic.dt)
                {
                    if (NULL != p_sending_buffer_node)
                    {
                        /* Reuse the pending_buffer_node and the buffer */
                        p_sending_buffer_node->p_buffer = (void *) p_setting_descriptor->basic.ptr_l;
                        r_rmac_buffer_enqueue(&p_instance_ctrl->tx_empty_buffer_queue, p_sending_buffer_node);
                        p_sending_buffer_node = NULL;

                        /* Reset the descriptor. */
                        p_setting_descriptor->basic.ptr_l = (uintptr_t) NULL;
                        p_setting_descriptor->basic.dt    = LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY;
                    }
                }

                /* Return the buffer_node to pool. */
                if (NULL != p_sending_buffer_node)
                {
                    r_rmac_buffer_enqueue(&p_instance_ctrl->buffer_node_pool, p_sending_buffer_node);
                }

                /* Send the pending buffer when it exists */
                if ((NULL != p_sending_buffer) &&
                    (LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY == p_setting_descriptor->basic.dt))
                {
                    /* Set the frame to the descriptor. The descriptor type is set at the end of the function. */
                    p_sent_descriptor = p_setting_descriptor;
                    r_rmac_set_tx_descriptor(p_instance_ctrl,
                                             p_setting_descriptor,
                                             p_sending_buffer,
                                             sending_buffer_size,
                                             ddfw_request,
                                             sending_tx_port);
                }

                /* Set next descriptor pointer with considering back to top. */
                p_setting_descriptor = r_rmac_get_next_tx_descriptor_in_ring_queue(p_setting_descriptor,
                                                                                   p_target_tx_descriptor_queue,
                                                                                   p_terminal_linkfix_descriptor);
            }

            if (NULL == p_sent_descriptor)
            {
                p_instance_ctrl->p_last_tx_descriptor = p_hw_current_descriptor;
            }
            else
            {
                p_instance_ctrl->p_last_tx_descriptor = p_sent_descriptor;
            }

            /* Request to Send */
            volatile uint32_t * p_gwca_gwtrc_reg;

            /* Get a pointer to GWTRCi register. Use GWTRC0 register for queue 0-31, GWTRC1 register for queue 32-63. */
            p_gwca_gwtrc_reg = &(p_switch_instance_ctrl->p_gwca_reg->GWTRC0) +
                               ((p_extend->p_tx_queue_list[0].index) / LAYER3_SWITCH_REGISTER_SIZE);
            *p_gwca_gwtrc_reg = (*p_gwca_gwtrc_reg) |
                                (1 << ((p_extend->p_tx_queue_list[0].index) % LAYER3_SWITCH_REGISTER_SIZE));

            break;
        }

        case ETHER_SWITCH_EVENT_RX_COMPLETE:
        {
            /* When the link is down, ignore this event. All the RX descriptors are stopped while the link is down. */
            FSP_ERROR_RETURN(ETHER_LINK_ESTABLISH_STATUS_UP == p_instance_ctrl->link_establish_status, );

            /* Notify RX_COMPLETE for every RX interrupt. It becomes RX_MESSAGE_LOST on buffer shortage. */
            callback_args.event = ETHER_EVENT_RX_COMPLETE;

            /* Check GWCA current descriptor */
            /* Set dummy value to clear AXI searching address. */
            layer3_switch_instance_ctrl_t * p_switch_instance_ctrl = p_extend->p_ether_switch->p_ctrl;
            p_switch_instance_ctrl->p_gwca_reg->GWAARSS_b.AARA = R_GWCA0_GWAARSS_AARA_Msk &
                                                                 ((p_extend->p_rx_queue_list[0].index) + 1);
            FSP_HARDWARE_REGISTER_WAIT(p_switch_instance_ctrl->p_gwca_reg->GWAARSR0_b.AARS, 0);

            /* Get descriptor address that hardware use now. */
            p_switch_instance_ctrl->p_gwca_reg->GWAARSS_b.AARA = R_GWCA0_GWAARSS_AARA_Msk &
                                                                 (p_extend->p_rx_queue_list[0].index);
            FSP_HARDWARE_REGISTER_WAIT(p_switch_instance_ctrl->p_gwca_reg->GWAARSR0_b.AARS, 0);

            layer3_switch_rx_descriptor_t * p_hw_current_descriptor =
                (layer3_switch_rx_descriptor_t *) p_switch_instance_ctrl->p_gwca_reg->GWAARSR1;

            /* Calculate the number of buffers to load */
            layer3_switch_rx_descriptor_t * p_target_rx_descriptor_queue =
                (layer3_switch_rx_descriptor_t *) p_extend->p_rx_queue_list[0].queue_cfg.p_descriptor_array;
            layer3_switch_rx_descriptor_t * p_terminal_linkfix_descriptor =
                &(p_target_rx_descriptor_queue[p_instance_ctrl->rx_initialized_buffer_num]);
            layer3_switch_rx_descriptor_t * p_reading_descriptor =
                &(p_target_rx_descriptor_queue[p_instance_ctrl->next_isr_read_descriptor_index]);
            for (uint32_t i = 0; i < (p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1); i++)
            {
                /* Load the buffer required.
                 * A LEMPTY descriptor is the stopped state written by r_rmac_disable_reception(). It has no received
                 * frame. It can be read by an interrupt that was pending when the reception was disabled, for example
                 * when the wake-on-LAN mode is enabled (the link status stays up). */
                if ((LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY != p_reading_descriptor->basic.dt) &&
                    (LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY != p_reading_descriptor->basic.dt))
                {
                    /* Just to be on the safe side. Don't access the descriptor which hardware is writing now.
                     * When the ring is full, the hardware stays at the oldest unread descriptor to wait for an empty
                     * descriptor, so the descriptor is not being written. If it were skipped, the received frames would
                     * remain unread until the next frame arrives, because RX_MESSAGE_LOST is not notified together
                     * with RX_COMPLETE by the switch driver. */
                    if ((p_hw_current_descriptor == p_reading_descriptor) &&
                        !r_rmac_is_rx_ring_full(p_reading_descriptor, p_target_rx_descriptor_queue,
                                                p_terminal_linkfix_descriptor))
                    {
                        /* Access in the next interrupt */
                        break;
                    }

                    /* Get the buffer point from the FSINGLE descriptor */
                    void * p_new_buffer = NULL;

                    /* Get buffer_node and new buffer */
                    p_buffer_node = r_rmac_buffer_dequeue(&p_instance_ctrl->rx_empty_buffer_queue);
                    if (NULL != p_buffer_node)
                    {
                        p_new_buffer = p_buffer_node->p_buffer;
                        r_rmac_set_received_frame_to_node(p_buffer_node, p_reading_descriptor);
                    }
                    else
                    {
                        /* Shortage of RX buffer. Discard received frames and reuse the buffers.
                         * The upper module recycles buffers via the Read function. */
                        p_reading_descriptor->basic.ds_h =
                            (RMAC_DESCRIPTOR_FIELD_DS_UPPER_MASK & RMAC_MAXIMUM_FRAME_SIZE) >>
                            RMAC_DESCRIPTOR_FIELD_DS_UPPER_POSITION;
                        p_reading_descriptor->basic.ds_l = RMAC_DESCRIPTOR_FIELD_DS_LOWER_MASK &
                                                           RMAC_MAXIMUM_FRAME_SIZE;
                        p_reading_descriptor->basic.dt = LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY;

                        RMAC_INCREMENT_DESCRIPTOR_QUEUE_INDEX(p_instance_ctrl->next_isr_read_descriptor_index,
                                                              (p_extend->p_rx_queue_list[0].queue_cfg.array_length -
                                                               1));
                        callback_args.event  = ETHER_EVENT_RX_MESSAGE_LOST;
                        p_reading_descriptor = r_rmac_get_next_rx_descriptor_in_ring_queue(p_reading_descriptor,
                                                                                           p_target_rx_descriptor_queue,
                                                                                           p_terminal_linkfix_descriptor);

                        /* All descriptors with received buffers should be reset even when buffer shortage
                         * in order to prevent restarting the descriptor queue as much as possible. */
                        continue;
                    }

                    if (LAYER3_SWITCH_DESCRIPTOR_TYPE_FSINGLE == p_reading_descriptor->basic.dt)
                    {
                        /* Set RX data to read */
                        r_rmac_buffer_enqueue(&p_instance_ctrl->rx_completed_buffer_queue, p_buffer_node);
                    }
                    else
                    {
                        /* FSTART/FMID/FEND: ether_interface dose not support split buffers */
                        memset(p_buffer_node->p_buffer, 0x00, p_instance_ctrl->p_cfg->ether_buffer_size);
                        p_buffer_node->size = 0;

                        /* ignore RX data */
                        r_rmac_buffer_enqueue(&p_instance_ctrl->rx_empty_buffer_queue, p_buffer_node);
                    }

                    /* Set new buffer */
                    p_reading_descriptor->basic.ptr_l = (uintptr_t) p_new_buffer;
                    p_reading_descriptor->basic.ds_h  =
                        (RMAC_DESCRIPTOR_FIELD_DS_UPPER_MASK & RMAC_MAXIMUM_FRAME_SIZE) >>
                        RMAC_DESCRIPTOR_FIELD_DS_UPPER_POSITION;
                    p_reading_descriptor->basic.ds_l = RMAC_DESCRIPTOR_FIELD_DS_LOWER_MASK & RMAC_MAXIMUM_FRAME_SIZE;
                    p_reading_descriptor->basic.dt   = LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY;

                    RMAC_INCREMENT_DESCRIPTOR_QUEUE_INDEX(p_instance_ctrl->next_isr_read_descriptor_index,
                                                          (p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1));

                    p_reading_descriptor = r_rmac_get_next_rx_descriptor_in_ring_queue(p_reading_descriptor,
                                                                                       p_target_rx_descriptor_queue,
                                                                                       p_terminal_linkfix_descriptor);
                }
                else
                {
                    /* Expect that finished reading all received frames, or the reception is stopped. */
                    break;
                }
            }

            break;
        }

        case ETHER_SWITCH_EVENT_RX_QUEUE_FULL:
        case ETHER_SWITCH_EVENT_RX_MESSAGE_LOST:
        {
            /* When the link is down, ignore this event. */
            FSP_ERROR_RETURN(ETHER_LINK_ESTABLISH_STATUS_UP == p_instance_ctrl->link_establish_status, );

            callback_args.event = ETHER_EVENT_RX_MESSAGE_LOST;

            layer3_switch_rx_descriptor_t * p_target_rx_descriptor_queue =
                (layer3_switch_rx_descriptor_t *) p_extend->p_rx_queue_list[0].queue_cfg.p_descriptor_array;
            layer3_switch_rx_descriptor_t * p_terminal_linkfix_descriptor =
                &(p_target_rx_descriptor_queue[p_instance_ctrl->rx_initialized_buffer_num]);
            layer3_switch_rx_descriptor_t * p_resetting_descriptor =
                &(p_target_rx_descriptor_queue[p_instance_ctrl->next_isr_read_descriptor_index]);

            /* Reset the ring descriptor queue. The received frames are collected from the oldest descriptor that has
             * not been read yet, in the order of reception, and the read position follows them in the same way as
             * the RX_COMPLETE event. The descriptor that the hardware is accessing is not checked here, because
             * the hardware waits at the oldest unread descriptor (GWAARSR1 points to it) when the queue is full. */
            for (uint32_t i = 0; i < (p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1); i++)
            {
                if ((LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY == p_resetting_descriptor->basic.dt) ||
                    (LAYER3_SWITCH_DESCRIPTOR_TYPE_LEMPTY == p_resetting_descriptor->basic.dt) ||
                    (LAYER3_SWITCH_DESCRIPTOR_TYPE_LINKFIX == p_resetting_descriptor->basic.dt))
                {
                    /* Finished reading all received frames, or the reception is stopped. */
                    break;
                }

                /* Do not discard received frames as much as possible. */
                if (p_resetting_descriptor->basic.dt == LAYER3_SWITCH_DESCRIPTOR_TYPE_FSINGLE)
                {
                    p_buffer_node = r_rmac_buffer_dequeue(&p_instance_ctrl->rx_empty_buffer_queue);
                    if ((NULL != p_buffer_node) && (NULL != p_buffer_node->p_buffer))
                    {
                        void * p_new_buffer = p_buffer_node->p_buffer;

                        /* Get RX buffer */
                        r_rmac_set_received_frame_to_node(p_buffer_node, p_resetting_descriptor);

                        /* Set RX data to read */
                        r_rmac_buffer_enqueue(&p_instance_ctrl->rx_completed_buffer_queue, p_buffer_node);

                        /* Set new buffer */
                        p_resetting_descriptor->basic.ptr_l = (uintptr_t) p_new_buffer;
                    }
                }

                /* The buffer is reused when rx_empty_buffer_node is shortage. */
                p_resetting_descriptor->basic.ds_h =
                    (RMAC_DESCRIPTOR_FIELD_DS_UPPER_MASK & RMAC_MAXIMUM_FRAME_SIZE) >>
                    RMAC_DESCRIPTOR_FIELD_DS_UPPER_POSITION;
                p_resetting_descriptor->basic.ds_l = RMAC_DESCRIPTOR_FIELD_DS_LOWER_MASK & RMAC_MAXIMUM_FRAME_SIZE;
                p_resetting_descriptor->basic.dt   = LAYER3_SWITCH_DESCRIPTOR_TYPE_FEMPTY;

                RMAC_INCREMENT_DESCRIPTOR_QUEUE_INDEX(p_instance_ctrl->next_isr_read_descriptor_index,
                                                      (p_extend->p_rx_queue_list[0].queue_cfg.array_length - 1));
                p_resetting_descriptor = r_rmac_get_next_rx_descriptor_in_ring_queue(p_resetting_descriptor,
                                                                                     p_target_rx_descriptor_queue,
                                                                                     p_terminal_linkfix_descriptor);
            }

            /* Do not call R_LAYER3_SWITCH_StartDescriptorQueue to prevent stopping the reception. */
            break;
        }

        default:
        {

            /* Do not notify the user of events that this driver does not handle. */
            return;
        }
    }

    if (NULL != p_instance_ctrl->p_callback)
    {
        rmac_call_callback(p_instance_ctrl, &callback_args);
    }
}

/***********************************************************************************************************************
 * Function Name: rmac_rmpi_isr
 * Description  : Interrupt handler for RMPI interrupts.
 * Arguments    : none
 * Return Value : none
 ***********************************************************************************************************************/
void rmac_rmpi_isr (void)
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    ether_callback_args_t callback_arg;
    uint32_t              status_rmpi;

    IRQn_Type              irq             = R_FSP_CurrentIrqGet();
    rmac_instance_ctrl_t * p_instance_ctrl = (rmac_instance_ctrl_t *) R_FSP_IsrContextGet(irq);

    status_rmpi = p_instance_ctrl->p_reg_rmac->MMIS2;

    /* When the Magic Packet detection interrupt is generated */
    if (status_rmpi & R_RMAC0_MMIS2_MPDIS_Msk)
    {
        /* Disable the interrupt of Magic packet detection. */
        p_instance_ctrl->p_reg_rmac->MMID2_b.MPDID = 1;

        /* If a callback is provided, then call it with callback argument. */
        if (NULL != p_instance_ctrl->p_callback)
        {
            callback_arg.channel   = p_instance_ctrl->p_cfg->channel;
            callback_arg.event     = ETHER_EVENT_WAKEON_LAN;
            callback_arg.p_context = p_instance_ctrl->p_cfg->p_context;
            rmac_call_callback(p_instance_ctrl, &callback_arg);
        }

        if (ETHER_WAKE_ON_LAN_ENABLE == p_instance_ctrl->wake_on_lan)
        {
            /* Initialize the link status. */
            p_instance_ctrl->link_establish_status = ETHER_LINK_ESTABLISH_STATUS_DOWN;
            p_instance_ctrl->link_change           = ETHER_LINK_CHANGE_NO_CHANGE;
            p_instance_ctrl->previous_link_status  = ETHER_PREVIOUS_LINK_STATUS_DOWN;

            /*
             * Call LinkProcess to initialize descriptors and resume reception.
             * If the link is down, it need to call LinkProcess again after this interrput.
             */
            R_RMAC_LinkProcess(p_instance_ctrl);
        }
    }

    /* Clear RMPI status bit. */
    p_instance_ctrl->p_reg_rmac->MMIS2 = status_rmpi; /* Clear all ETHERC status BFR, PSRTO, LCHNG, MPD, ICD */

    /* Clear pending interrupt flag to make sure it doesn't fire again
     * after exiting. */
    R_BSP_IrqStatusClear(R_FSP_CurrentIrqGet());

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}                                      /* End of function rmac_rmpi_isr() */
