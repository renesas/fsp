/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_RMAC_H
#define R_RMAC_H

/*******************************************************************************************************************//**
 * @addtogroup RMAC
 * @{
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_rmac_cfg.h"
#include "r_ether_api.h"
#include "r_layer3_switch.h"

FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Definition of the maximum / minimum number of data that can be sent at one time in the Ethernet */
#define RMAC_MAXIMUM_FRAME_SIZE                 (1514U) ///< Maximum number of transmitted data
#define RMAC_MINIMUM_FRAME_SIZE                 (60U)   ///< Minimum number of transmitted data
#define RMAC_NO_DATA                            (0)     ///< No data received

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1

/* Embed control tags within the transmission buffer and configure the IPV settings. */
 #define RMAC_SEND_CTRL_TAG_SIZE                (2)                                                 ///< The size of the control tag embedded into the transmission buffer
 #define RMAC_SEND_CTRL_TAG_POS                 RMAC_MAXIMUM_FRAME_SIZE                             ///< The position where the control tag for the transmission buffer is embedded
 #define RMAC_SEND_BUFFER_SIZE_WITH_CTRL_TAG    (RMAC_MAXIMUM_FRAME_SIZE + RMAC_SEND_CTRL_TAG_SIZE) ///< Required to be allocated as a transmit buffer when performing a Write operation
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef enum e_ether_previous_link_status
{
    ETHER_PREVIOUS_LINK_STATUS_DOWN = 0, ///< Previous link status is down
    ETHER_PREVIOUS_LINK_STATUS_UP   = 1, ///< Previous link status is up
} ether_previous_link_status_t;

typedef enum e_ether_link_change
{
    ETHER_LINK_CHANGE_NO_CHANGE = 0,   ///< Link status is no change
    ETHER_LINK_CHANGE_LINK_DOWN = 1,   ///< Link status changes to down
    ETHER_LINK_CHANGE_LINK_UP   = 2,   ///< Link status changes to up
} ether_link_change_t;

typedef enum e_ether_link_establish_status
{
    ETHER_LINK_ESTABLISH_STATUS_DOWN = 0, ///< Link establish status is down
    ETHER_LINK_ESTABLISH_STATUS_UP   = 1, ///< Link establish status is up
} ether_link_establish_status_t;

/** Transmission descriptor format. */
typedef enum e_rmac_transmission_discriptor_format
{
    RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_ETHERNET = 0, ///< Use ethernet descriptor
    RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_DIRECT   = 1, ///< Use direct descriptor
} rmac_transmission_discriptor_format_t;

/** Bitmasks for each port. */
typedef enum e_rmac_link_port_bitmask
{
    RMAC_LINK_PORT_BITMASK_PORT0 = (1U << 0U), ///< Port 0
    RMAC_LINK_PORT_BITMASK_PORT1 = (1U << 1U), ///< Port 1
} rmac_link_port_bitmask_t;

/** Method for detecting link status changes on multiple ports */
typedef enum e_rmac_link_detection
{
    RMAC_LINK_DETECTION_DEFAULT_PORTS_UP       = 0, /**< Default port becomes link up */
    RMAC_LINK_DETECTION_ALL_MONITORED_PORTS_UP = 1, /**< All ports become link up */
    RMAC_LINK_DETECTION_ANY_MONITORED_PORT_UP  = 2, /**< At least one port becomes link up */
} rmac_link_detection_t;

/** Information of a descriptor queue. */
typedef struct st_rmac_queue_info
{
    layer3_switch_descriptor_queue_cfg_t queue_cfg; ///< Queue configuration.
    uint32_t index;                                 ///< Queue index.
} rmac_queue_info_t;

/** Write configuration. */
typedef struct st_rmac_write_cfg
{
    uint32_t tx_timestamp_enable : 1;  ///< Enable to get TX timestamp.
    uint32_t reserved            : 31;
} rmac_write_cfg_t;

/** Timestamp. */
typedef struct st_rmac_timestamp
{
    uint16_t sec_upper;                ///< Timestamp second (Upper 16 bit).
    uint32_t sec_lower;                ///< Timestamp second (Lower 32 bit).
    uint32_t ns;                       ///< Timestamp nanosecond.
} rmac_timestamp_t;

/** Node to manage buffer. */
typedef struct st_rmac_buffer_node
{
    void   * p_buffer;                   ///< Pointer to the buffer.
    uint32_t size;                       ///< Buffer size.
    uint32_t queue_index;                ///< Queue identifier from which the RX buffer was retrieved.
    uint8_t  rx_port;                    ///< This indicates the port on which the buffer is received.
    uint8_t  request_tx_ddfw;            ///< Request to forward the TX descriptor by direct descriptor forwarding.
    uint8_t  tx_port;                    ///< This configures the destination port for direct descriptor forwarding.
#if LAYER3_SWITCH_CFG_GPTP_ENABLE
    rmac_timestamp_t timestamp;          ///< RX timestamp value.
#endif
    struct st_rmac_buffer_node * p_next; ///< Pointer to the next node.
} rmac_buffer_node_t;

/** Queue of internal buffers. */
typedef struct st_rmac_buffer_queue
{
    rmac_buffer_node_t * p_head;       ///< Pointer to the head of the queue.
    rmac_buffer_node_t * p_tail;       ///< Pointer to the tail of the queue.
} rmac_buffer_queue_t;

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1
typedef struct st_rmac_send_ctrl_tag
{
    bool    ipv_enable;                ///< Specifies whether an IPV number is set. true: set; false: not set.
    uint8_t ipv;                       ///< IPV number
} rmac_send_ctrl_tag_t;
#endif

/* Extended configuration. */
typedef struct st_rmac_extended_cfg
{
    ether_switch_instance_t const * p_ether_switch;                       ///< Pointer to ETHER_SWITCH instance.

    uint32_t tx_queue_num;                                                ///< Number of TX descriptor queues.
    uint32_t rx_queue_num;                                                ///< Number of RX descriptor queues.

    rmac_queue_info_t * p_ts_queue;                                       ///< Configuration of TS queue.
    rmac_queue_info_t * p_tx_queue_list;                                  ///< TX queue list.
    rmac_queue_info_t * p_rx_queue_list;                                  ///< RX queue list. The frames received on the ports in layer3_switch_descriptor_queue_cfg_t::ports of the RX queue are forwarded to the RX queue of this instance by port-based forwarding, whichever channel the instance is. Give a port to the RX queue of only one instance.

    IRQn_Type            rmpi_irq;                                        ///< Magic packet detection interrupt number.
    uint32_t             rmpi_ipl;                                        ///< Magic packet detection interrupt priority.
    rmac_buffer_node_t * p_buffer_node_list;                              ///< List of buffer nodes for managing TX/RX buffers.
    uint32_t             buffer_node_num;                                 ///< Length of buffer nodes list.
    rmac_transmission_discriptor_format_t transmission_descriptor_format; ///< Transmission descriptor format.
    layer3_switch_target_port_bitmaps_t * p_link_monitored_ports;         ///< Target port bitmaps.
    rmac_link_detection_t                 link_detection;                 ///< Link detection method.
} rmac_extended_cfg_t;

/** Instance control block. DO NOT INITIALIZE.  Initialization occurs when @ref spi_flash_api_t::open is called */
typedef struct st_rmac_instance_ctrl
{
    uint32_t            open;          // Whether or not driver is open
    ether_cfg_t const * p_cfg;         // Pointer to initial configuration

    bool is_lost_rx_packet;            // Deprecated.

    /* IP dependent members. */
    R_ETHA0_Type * p_reg_etha;
    R_RMAC0_Type * p_reg_rmac;

    /* RX statuses. */
    uint32_t            read_queue_index;                         ///< Deprecated. RX queue that used for next BufferRelease API.
    uint32_t            rx_running_queue_index;                   ///< Deprecated. Whether a RX queue is running or not.
    rmac_buffer_queue_t rx_completed_buffer_queue;                ///< RX buffers that have completed reception.
    rmac_buffer_queue_t rx_unreleased_buffer_queue;               ///< RX buffers that  have been read but not yet released.
    rmac_buffer_queue_t rx_empty_buffer_queue;                    ///< RX Buffers that have no data.
    uint32_t            rx_initialized_buffer_num;                ///< RX buffer num of initialized. This is used in RxBufferUpdate API.
    bool                rx_descriptor_queue_changed;              ///< Deprecated. Detect the switching of the receive descriptor queue.
    uint32_t            next_isr_read_descriptor_index;           ///< Index of next reading RX descriptor in the ring RX descriptor queue.
    uint16_t          * p_rx_descriptor_src_port;                 ///< Pointer to store the port on which the RX descriptor received the frame, consumed (set to NULL) by every R_RMAC_Read() call.

    /* TX statuses. */
    uint32_t                        write_queue_index;            ///< Deprecated. TX queue that used for next Write API.
    uint32_t                        tx_running_queue_index;       ///< Deprecated. Index of the queue that is running now.
    void                          * p_last_sent_buffer;           ///< Deprecated. Pointer to the last sent TX buffer.
    rmac_buffer_queue_t             tx_pending_buffer_queue;      ///< Delayed TX buffers.
    rmac_buffer_queue_t             tx_empty_buffer_queue;        ///< TX Buffers that have no data.
    uint32_t                        write_descriptor_count;       ///< Count of descriptor that already write in active queue.
    layer3_switch_tx_descriptor_t * p_next_reclaim_tx_descriptor; ///< The descriptor from which the buffer is retrieved in next ISR.
    layer3_switch_tx_descriptor_t * p_last_tx_descriptor;         ///< The descriptor used in the last transmission.
    uint8_t                       * p_tx_descriptor_dst_port;     ///< Pointer to store the destination port of the direct descriptor forwarding, consumed (set to NULL) by every R_RMAC_Write() call.

    rmac_buffer_queue_t buffer_node_pool;                         ///< Buffer nodes pool.

    /* Timestamp features. */
    rmac_timestamp_t * p_rx_timestamp;                            ///< RX timestamp pointer.
    rmac_timestamp_t   tx_timestamp;                              ///< TX timestamp.
    uint32_t           tx_timestamp_seq_num;                      ///< Sequence number of TX timestamp.
    rmac_write_cfg_t   write_cfg;                                 ///< Configuration of transmission.

    /* Status of ethernet driver. */
    ether_previous_link_status_t  previous_link_status;           ///< Previous link status
    ether_link_change_t           link_change;                    ///< Status of link change
    ether_link_establish_status_t link_establish_status;          ///< Current Link status
    ether_wake_on_lan_t           wake_on_lan;                    ///< Wake on LAN mode.

    ether_switch_link_status_bitmaps_t current_link_up_ports;     ///< Current link status port bitmaps.
    ether_switch_link_status_bitmaps_t last_link_up_ports;        ///< Port bitmaps that have become link up and whose link speed has not been configured.

    /* Pointer to callback and optional working memory */
    void (* p_callback)(ether_callback_args_t *);
    ether_callback_args_t * p_callback_memory;

    /* Pointer to context to be passed into callback function */
    void * p_context;
} rmac_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const ether_api_t g_ether_on_rmac;

/** @endcond */

fsp_err_t R_RMAC_Open(ether_ctrl_t * p_ctrl, ether_cfg_t const * const p_cfg);
fsp_err_t R_RMAC_Close(ether_ctrl_t * p_ctrl);
fsp_err_t R_RMAC_BufferRelease(ether_ctrl_t * const p_ctrl);
fsp_err_t R_RMAC_RxBufferUpdate(ether_ctrl_t * const p_ctrl, void * const p_buffer);
fsp_err_t R_RMAC_LinkProcess(ether_ctrl_t * const p_ctrl);
fsp_err_t R_RMAC_WakeOnLANEnable(ether_ctrl_t * const p_ctrl);
fsp_err_t R_RMAC_Read(ether_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t * const length_bytes);
fsp_err_t R_RMAC_Write(ether_ctrl_t * const p_ctrl, void * const p_buffer, uint32_t const frame_length);
fsp_err_t R_RMAC_TxStatusGet(ether_ctrl_t * const p_ctrl, void * const p_buffer_address);
fsp_err_t R_RMAC_CallbackSet(ether_ctrl_t * const          p_api_ctrl,
                             void (                      * p_callback)(ether_callback_args_t *),
                             void * const                  p_context,
                             ether_callback_args_t * const p_callback_memory);
fsp_err_t R_RMAC_SetWriteConfig(ether_ctrl_t * const p_ctrl, rmac_write_cfg_t * const p_write_cfg);
fsp_err_t R_RMAC_GetTxTimestamp(ether_ctrl_t * const p_ctrl, rmac_timestamp_t * const p_timestamp);
fsp_err_t R_RMAC_GetRxTimestamp(ether_ctrl_t * const p_ctrl, rmac_timestamp_t * const p_timestamp);

/*******************************************************************************************************************//**
 * @} (end addtogroup RMAC)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* R_RMAC_H */
