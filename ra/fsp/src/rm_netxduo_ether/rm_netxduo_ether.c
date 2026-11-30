/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_netxduo_ether.h"

#include "nx_arp.h"
#include "nx_rarp.h"

#if BSP_PERIPHERAL_ESWM_PRESENT
 #include "r_rmac.h"
#else
 #include "r_ether.h"
#endif

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Disable support for RARP by default. */
#ifndef RM_NETXDUO_ETHER_RARP_SUPPORT
 #define RM_NETXDUO_ETHER_RARP_SUPPORT    (0U)
#endif

#define NX_ETHERNET_SIZE                  14

/* Ethernet Frame IDs. */
#define NX_ETHERNET_IP                    0x0800
#define NX_ETHERNET_ARP                   0x0806
#define NX_ETHERNET_RARP                  0x8035
#define NX_ETHERNET_IPV6                  0x86DD

#define NX_ETHERNET_MIN_TRANSMIT_SIZE     60U

#ifndef NX_ETHERNET_POLLING_INTERVAL
 #define NX_ETHERNET_POLLING_INTERVAL     (10U)
#endif

#ifndef NX_ETHERNET_POLLING_TIMEOUT
 #define NX_ETHERNET_POLLING_TIMEOUT      (100U)
#endif

/* Transmit Complete. */
#define ETHER_ISR_EE_TC_MASK              (1U << 21U)

/* Frame Receive. */
#define ETHER_ISR_EE_FR_MASK              (1U << 18U)

/* Instance control is used to check if instance is opened */
#if BSP_PERIPHERAL_ESWM_PRESENT
 #define ETHER_INSTANCE_CTRL_T            rmac_instance_ctrl_t
#else
 #define ETHER_INSTANCE_CTRL_T            ether_instance_ctrl_t
#endif

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

static void rm_netxduo_ether_cleanup(rm_netxduo_ether_instance_t * p_netxduo_ether_instance);

#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT
static void     rm_netxduo_ether_release_rx_packet(NX_PACKET ** pp_nx_packet);
static void     rm_netxduo_ether_refill_rx_packets(rm_netxduo_ether_instance_t * p_netxduo_ether_instance);
static uint32_t rm_netxduo_ether_oldest_tx_slot(rm_netxduo_ether_instance_t * p_netxduo_ether_instance);

#endif
void rm_netxduo_ether_receive_packet(rm_netxduo_ether_instance_t * p_netxduo_ether_instance);
void rm_netxduo_ether_receive_process_packet(rm_netxduo_ether_instance_t * p_netxduo_ether_instance,
                                             NX_PACKET                   * p_nx_packet,
                                             uint32_t                      length);

#ifndef NX_DISABLE_PACKET_CHAIN
static UINT rm_netxduo_ether_packet_flatten(NX_PACKET_POOL * p_packet_pool,
                                            NX_PACKET      * p_packet,
                                            NX_PACKET     ** pp_flattened_packet);

#endif

#if !RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT
static void rm_netxduo_receive_thread_entry(ULONG thread_input);

#endif
void rm_event_timer_callback(ULONG data);

/*******************************************************************************************************************//**
 * Ethernet driver for NetX Duo.
 **********************************************************************************************************************/
void rm_netxduo_ether (NX_IP_DRIVER * driver_req_ptr, rm_netxduo_ether_instance_t * p_netxduo_ether_instance)
{
    ether_instance_t const * p_ether_instance = p_netxduo_ether_instance->p_cfg->p_ether_instance;
    NX_INTERFACE           * interface_ptr    = driver_req_ptr->nx_ip_driver_interface;

    p_netxduo_ether_instance->p_ctrl->p_interface = interface_ptr;

    p_netxduo_ether_instance->p_ctrl->p_ip = driver_req_ptr->nx_ip_driver_ptr;

    driver_req_ptr->nx_ip_driver_status = NX_SUCCESS;

    switch (driver_req_ptr->nx_ip_driver_command)
    {
        case NX_LINK_INITIALIZE:
        {
            /* The nx_interface_ip_mtu_size should be the MTU for the IP payload.
             * For regular Ethernet, the IP MTU is 1500. */
            nx_ip_interface_mtu_set(driver_req_ptr->nx_ip_driver_ptr,
                                    interface_ptr->nx_interface_index,
                                    p_netxduo_ether_instance->p_cfg->mtu);

            /* Set the physical address (MAC address) of this IP instance.  */
            uint8_t * p_mac_address = p_ether_instance->p_cfg->p_mac_address;
            nx_ip_interface_physical_address_set(driver_req_ptr->nx_ip_driver_ptr,
                                                 interface_ptr->nx_interface_index,
                                                 (ULONG) ((p_mac_address[0] << 8) | (p_mac_address[1] << 0)),
                                                 (ULONG) ((p_mac_address[2] << 24) | (p_mac_address[3] << 16) |
                                                          (p_mac_address[4] << 8) |
                                                          (p_mac_address[5] << 0)),
                                                 NX_FALSE);

            /* Indicate to the IP software that IP to physical mapping is required.  */
            nx_ip_interface_address_mapping_configure(driver_req_ptr->nx_ip_driver_ptr,
                                                      interface_ptr->nx_interface_index,
                                                      NX_TRUE);
            break;
        }

        case NX_LINK_ENABLE:
        {
#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

            /* Initialize ether driver state. */
            p_netxduo_ether_instance->p_ctrl->tx_packet_index             = 0;
            p_netxduo_ether_instance->p_ctrl->tx_packet_transmitted_index = 0;
            p_netxduo_ether_instance->p_ctrl->rx_packet_index             = 0;
#endif

            /* Clear the multicast MAC address list. */
            memset(p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses, 0,
                   sizeof(p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses));

#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT
            for (int i = 0; i < p_ether_instance->p_cfg->num_tx_descriptors; i++)
            {
                p_netxduo_ether_instance->p_cfg->p_tx_packets[i] = NULL;
            }
#endif

            /* Set the return status to be invalid if the link is not enabled. */
            driver_req_ptr->nx_ip_driver_status = NX_NOT_ENABLED;
            p_netxduo_ether_instance->p_ctrl->p_interface->nx_interface_link_up = NX_FALSE;

            /* Create ether tx semaphore in order to synchronize ether task with transmit complete interrupts. */
            if (TX_SUCCESS !=
                tx_semaphore_create(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore, "ether_tx_semaphore",
                                    p_ether_instance->p_cfg->num_tx_descriptors))
            {
                FSP_LOG_PRINT("Failed to create ether_tx_semaphore.");
            }

#if !RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

            /* Create ether rx semaphore in order to synchronize receive thread with receive complete interrupts. */
            if (TX_SUCCESS !=
                tx_semaphore_create(&p_netxduo_ether_instance->p_ctrl->ether_rx_semaphore, "ether_rx_semaphore", 0))
            {
                FSP_LOG_PRINT("Failed to create ether_rx_semaphore.");
            }

            UINT priority = 0;

            /* Get priority of IP thread.  */
            tx_thread_info_get(tx_thread_identify(),
                               NX_NULL,
                               NX_NULL,
                               NX_NULL,
                               &priority,
                               NX_NULL,
                               NX_NULL,
                               NX_NULL,
                               NX_NULL);

            if (0 != priority)
            {
                priority -= 1;
            }

            /* Create the receive thread.  */
            /* The priority of receive thread is higher than IP thread.  */
            if (TX_SUCCESS !=
                tx_thread_create(&p_netxduo_ether_instance->p_ctrl->receive_thread, "Receive Thread",
                                 rm_netxduo_receive_thread_entry, (ULONG) p_netxduo_ether_instance,
                                 p_netxduo_ether_instance->p_ctrl->receive_thread_stack,
                                 RM_NETXDUO_ETHER_RECEIVE_THREAD_STACK_SIZE,
                                 priority, priority, TX_NO_TIME_SLICE, TX_AUTO_START))
            {
                FSP_LOG_PRINT("Failed to create receive_thread.");
            }
#endif

            /* Open the ether_api driver. */
            else if (FSP_SUCCESS != p_ether_instance->p_api->open(p_ether_instance->p_ctrl, p_ether_instance->p_cfg))
            {
                FSP_LOG_PRINT("Failed to open Ethernet driver.");
                tx_semaphore_delete(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore);
            }
            /* Create a timer to poll for completion of auto negotiation. */
            else if (TX_SUCCESS !=
                     tx_timer_create(&p_netxduo_ether_instance->p_ctrl->event_timer, (CHAR *) "nx ether driver timer",
                                     rm_event_timer_callback, (ULONG) p_netxduo_ether_instance,
                                     NX_ETHERNET_POLLING_INTERVAL,
                                     NX_ETHERNET_POLLING_INTERVAL, TX_AUTO_ACTIVATE))
            {
                FSP_LOG_PRINT("Failed to create \"nx ether driver timer\".");
                tx_semaphore_delete(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore);
                p_ether_instance->p_api->close(p_ether_instance->p_ctrl);
            }
            else
            {
                driver_req_ptr->nx_ip_driver_status = NX_SUCCESS;
            }

            break;
        }

        case NX_LINK_DISABLE:
        {
            /* Delete RTOS objects. */
            rm_netxduo_ether_cleanup(p_netxduo_ether_instance);

            break;
        }

        case NX_LINK_PACKET_SEND:
        case NX_LINK_PACKET_BROADCAST:
        case NX_LINK_ARP_SEND:
        case NX_LINK_ARP_RESPONSE_SEND:
        case NX_LINK_RARP_SEND:
        {
            if (NX_TRUE != interface_ptr->nx_interface_link_up)
            {
                /* THe link has not been established yet. */
                driver_req_ptr->nx_ip_driver_status = NX_INVALID_INTERFACE;

                FSP_LOG_PRINT("Cannot transmit Ethernet packets because the link is down.");

                /* Release the NetX packet because it cannot be sent. */
                if (NX_SUCCESS != nx_packet_transmit_release(driver_req_ptr->nx_ip_driver_packet))
                {
                    FSP_LOG_PRINT("Failed to release transmit packet.");
                }

                return;
            }

            NX_PACKET * packet_ptr = driver_req_ptr->nx_ip_driver_packet;

#ifndef NX_DISABLE_PACKET_CHAIN

            /* The write APIs accept only one contiguous buffer, so a chained packet cannot be sent directly.
             * Copy the chain into a single packet allocated from the IP default packet pool before
             * adding the Ethernet header. */
            if (packet_ptr->nx_packet_next != NX_NULL)
            {
                NX_PACKET * p_flattened_packet = NX_NULL;
                if (NX_SUCCESS !=
                    rm_netxduo_ether_packet_flatten(p_netxduo_ether_instance->p_ctrl->p_ip->nx_ip_default_packet_pool,
                                                    packet_ptr, &p_flattened_packet))
                {
                    driver_req_ptr->nx_ip_driver_status = NX_TX_QUEUE_DEPTH;
                    FSP_LOG_PRINT("Failed to flatten chained transmit packet.");

                    /* Release the NetX packet because it cannot be sent. */
                    if (NX_SUCCESS != nx_packet_transmit_release(driver_req_ptr->nx_ip_driver_packet))
                    {
                        FSP_LOG_PRINT("Failed to release transmit packet.");
                    }

                    return;
                }

                /* Copy the IP version, which selects the EtherType below. */
                p_flattened_packet->nx_packet_ip_version = packet_ptr->nx_packet_ip_version;

                /* Release only the original chained packet. */
                if (NX_SUCCESS != nx_packet_transmit_release(driver_req_ptr->nx_ip_driver_packet))
                {
                    FSP_LOG_PRINT("Failed to release transmit packet.");
                }

                /* The flattened packet contains an independent copy of the complete payload and is retained
                 * for transmission. */
                packet_ptr = p_flattened_packet;
            }
#endif

            /* Adjust prepend pointer to make room for Ethernet header. */
            UCHAR * p_packet_prepend = packet_ptr->nx_packet_prepend_ptr - NX_ETHERNET_SIZE;
            UINT    packet_length    = packet_ptr->nx_packet_length + NX_ETHERNET_SIZE;

            /* Setup the Ethernet frame pointer to build the Ethernet frame.  Backup another 2
             * bytes to get 32-bit word alignment.  */
            ULONG * ethernet_frame_ptr = (ULONG *) (p_packet_prepend - 2);

            /* Build the Ethernet frame.  */
            *ethernet_frame_ptr       = driver_req_ptr->nx_ip_driver_physical_address_msw;
            *(ethernet_frame_ptr + 1) = driver_req_ptr->nx_ip_driver_physical_address_lsw;
            *(ethernet_frame_ptr + 2) = (interface_ptr->nx_interface_physical_address_msw << 16) |
                                        (interface_ptr->nx_interface_physical_address_lsw >> 16);
            *(ethernet_frame_ptr + 3) = (interface_ptr->nx_interface_physical_address_lsw << 16);

            if (driver_req_ptr->nx_ip_driver_command == NX_LINK_ARP_SEND)
            {
                *(ethernet_frame_ptr + 3) |= NX_ETHERNET_ARP;
            }
            else if (driver_req_ptr->nx_ip_driver_command == NX_LINK_ARP_RESPONSE_SEND)
            {
                *(ethernet_frame_ptr + 3) |= NX_ETHERNET_ARP;
            }

#if RM_NETXDUO_ETHER_RARP_SUPPORT
            else if (driver_req_ptr->nx_ip_driver_command == NX_LINK_RARP_SEND)
            {
                *(ethernet_frame_ptr + 3) |= NX_ETHERNET_RARP;
            }
#endif
            else if (packet_ptr->nx_packet_ip_version == 4)
            {
                *(ethernet_frame_ptr + 3) |= NX_ETHERNET_IP;
            }
            else
            {
                *(ethernet_frame_ptr + 3) |= NX_ETHERNET_IPV6;
            }

            /* Endian swapping if NX_LITTLE_ENDIAN is defined.  */
            NX_CHANGE_ULONG_ENDIAN(*(ethernet_frame_ptr));
            NX_CHANGE_ULONG_ENDIAN(*(ethernet_frame_ptr + 1));
            NX_CHANGE_ULONG_ENDIAN(*(ethernet_frame_ptr + 2));
            NX_CHANGE_ULONG_ENDIAN(*(ethernet_frame_ptr + 3));

            /* Zero-pad if the packet is smaller than the minimum packet size. */
            if (packet_length < NX_ETHERNET_MIN_TRANSMIT_SIZE)
            {
                memset(p_packet_prepend + packet_length, 0, NX_ETHERNET_MIN_TRANSMIT_SIZE - packet_length);
                packet_length = NX_ETHERNET_MIN_TRANSMIT_SIZE;
            }

            if (TX_SUCCESS !=
                tx_semaphore_get(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore, NX_IP_PERIODIC_RATE))
            {
                /* Set driver status to indicate that the packet was not transmitted. */
                driver_req_ptr->nx_ip_driver_status = NX_TX_QUEUE_DEPTH;

                FSP_LOG_PRINT("No space in the Ethernet transmit queue.");

                /* Release the NetX packet because it cannot be sent. */
                if (NX_SUCCESS != nx_packet_transmit_release(packet_ptr))
                {
                    FSP_LOG_PRINT("Failed to release transmit packet.");
                }

                return;
            }

#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

            /* Store the NetX Packet so that it can be released after transmission is completed. */
            UINT index = p_netxduo_ether_instance->p_ctrl->tx_packet_index;
            p_netxduo_ether_instance->p_cfg->p_tx_packets[index] = packet_ptr;
#endif

            /* Transmit the Ethernet packet. */
            fsp_err_t err = p_ether_instance->p_api->write(p_ether_instance->p_ctrl, p_packet_prepend, packet_length);

#if !RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

            /* Release the packet since the data was either copied into ether buffers or the send failed */
            if (NX_SUCCESS != nx_packet_transmit_release(packet_ptr))
            {
                FSP_LOG_PRINT("Failed to release transmit packet.");
            }
#endif

            if (FSP_SUCCESS != err)
            {
                /* Set driver status to indicate that the packet was not transmitted. */
                driver_req_ptr->nx_ip_driver_status = NX_TX_QUEUE_DEPTH;

                FSP_LOG_PRINT("Failed to transmit the Ethernet packet.");

#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

                /* The write failed, so no TX-complete callback will release the queued packet. Release it here. */
                p_netxduo_ether_instance->p_cfg->p_tx_packets[index] = NULL;

                if (NX_SUCCESS != nx_packet_transmit_release(packet_ptr))
                {
                    FSP_LOG_PRINT("Failed to release transmit packet.");
                }
#endif

                /* Return semaphore since interrupt won't happen */
                if (TX_SUCCESS !=
                    tx_semaphore_ceiling_put(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore,
                                             p_ether_instance->p_cfg->num_tx_descriptors))
                {
                    FSP_LOG_PRINT("Failed to increment tx semaphore.");
                }

                return;
            }

#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

            /* Increment the index used to store the NetX packet. */
            p_netxduo_ether_instance->p_ctrl->tx_packet_index = (index + 1U) %
                                                                p_ether_instance->p_cfg->num_tx_descriptors;
#endif

            break;
        }

        case NX_LINK_MULTICAST_JOIN:
        {
            /* Store the multicast MAC address in list at the next available location. */
            uint32_t i;
            for (i = 0; i < NX_MAX_MULTICAST_GROUPS; i++)
            {
                if ((p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_msw == 0U) &&
                    (p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_lsw == 0U))
                {
                    p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_msw =
                        driver_req_ptr->nx_ip_driver_physical_address_msw;
                    p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_lsw =
                        driver_req_ptr->nx_ip_driver_physical_address_lsw;
                    break;
                }
            }

            if (NX_MAX_MULTICAST_GROUPS == i)
            {
                driver_req_ptr->nx_ip_driver_status = NX_NO_MORE_ENTRIES;
            }

            break;
        }

        case NX_LINK_MULTICAST_LEAVE:
        {
            /* Remove the multicast MAC address from the list. */
            uint32_t i;
            for (i = 0; i < NX_MAX_MULTICAST_GROUPS; i++)
            {
                if ((p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_msw ==
                     driver_req_ptr->nx_ip_driver_physical_address_msw) &&
                    (p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_lsw ==
                     driver_req_ptr->nx_ip_driver_physical_address_lsw))
                {
                    p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_msw = 0U;
                    p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_lsw = 0U;
                    break;
                }
            }

            if (NX_MAX_MULTICAST_GROUPS == i)
            {
                driver_req_ptr->nx_ip_driver_status = NX_ENTRY_NOT_FOUND;
            }

            break;
        }

        case NX_LINK_DEFERRED_PROCESSING:
        {
            /* linkProcess will call the Ethernet callback from the ip task when the link changes. */
            if (0U != ((ETHER_INSTANCE_CTRL_T *) p_ether_instance->p_ctrl)->open)
            {
                p_ether_instance->p_api->linkProcess(p_ether_instance->p_ctrl);
            }

            break;
        }

        case NX_LINK_GET_STATUS:
        {
            /* Return the link status in the supplied return pointer.  */
            *(driver_req_ptr->nx_ip_driver_return_ptr) = interface_ptr->nx_interface_link_up;
            break;
        }

        case NX_LINK_SET_PHYSICAL_ADDRESS:
        {
            if (p_netxduo_ether_instance->p_ctrl->p_interface->nx_interface_link_up)
            {
                /* The MAC address cannot be changed while the link is up. */
                FSP_LOG_PRINT("Failed to update the MAC address because the link is up.");
                driver_req_ptr->nx_ip_driver_status = NX_NOT_SUPPORTED;
            }
            else
            {
                uint8_t * p_mac_address = p_ether_instance->p_cfg->p_mac_address;

                uint32_t physical_msw = driver_req_ptr->nx_ip_driver_physical_address_msw;
                uint32_t physical_lsw = driver_req_ptr->nx_ip_driver_physical_address_lsw;

                /* Update the MAC address in the r_ether configuration. */
                p_mac_address[0] = (uint8_t) (physical_msw >> 8U) & UINT8_MAX;
                p_mac_address[1] = (uint8_t) (physical_msw >> 0U) & UINT8_MAX;
                p_mac_address[2] = (uint8_t) (physical_lsw >> 24U) & UINT8_MAX;
                p_mac_address[3] = (uint8_t) (physical_lsw >> 16U) & UINT8_MAX;
                p_mac_address[4] = (uint8_t) (physical_lsw >> 8U) & UINT8_MAX;
                p_mac_address[5] = (uint8_t) (physical_lsw >> 0U) & UINT8_MAX;
            }

            break;
        }

        default:
        {
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * Delete all unused rtos objects.
 **********************************************************************************************************************/
static void rm_netxduo_ether_cleanup (rm_netxduo_ether_instance_t * p_netxduo_ether_instance)
{
    /* Set interface link status to down. */
    p_netxduo_ether_instance->p_ctrl->p_interface->nx_interface_link_up = NX_FALSE;

    ether_instance_t const * p_ether_instance = p_netxduo_ether_instance->p_cfg->p_ether_instance;

    CHAR         * semaphore_name;
    ULONG          semaphore_current_value;
    TX_THREAD    * semaphore_first_suspended;
    ULONG          semaphore_suspended_count;
    TX_SEMAPHORE * semaphore_next_semaphore;
    uint32_t       timeout_count = NX_ETHERNET_POLLING_TIMEOUT;

    /* Wait for all transmit packets to be sent before closing the Ethernet driver.
     * If the ETHERC peripheral is reset while packets are being transmitted, then
     * invalid data may be observed on the TXD lines.
     *
     * See "EDMAC Mode Register (EDMR)" description in the relevant hardware manual.
     */
    while (1)
    {
        _txe_semaphore_info_get(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore,
                                &semaphore_name,
                                &semaphore_current_value,
                                &semaphore_first_suspended,
                                &semaphore_suspended_count,
                                &semaphore_next_semaphore);

        if ((semaphore_current_value < p_ether_instance->p_cfg->num_tx_descriptors) && --timeout_count)
        {
            tx_thread_sleep(NX_ETHERNET_POLLING_INTERVAL);
        }
        else
        {
            break;
        }
    }

    if (0 == timeout_count)
    {
        FSP_LOG_PRINT("Failed to transmit remaining packets.");
    }

    /* Close the ether driver. */
    p_ether_instance->p_api->close(p_ether_instance->p_ctrl);

#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

    /* Reset the tx packet index. */
    p_netxduo_ether_instance->p_ctrl->tx_packet_index             = 0;
    p_netxduo_ether_instance->p_ctrl->tx_packet_transmitted_index = 0;
#endif

    /* Delete RTOS Objects. */
    tx_semaphore_delete(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore);
    tx_timer_deactivate(&p_netxduo_ether_instance->p_ctrl->event_timer);
    tx_timer_delete(&p_netxduo_ether_instance->p_ctrl->event_timer);

#if !RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT
    tx_thread_terminate(&p_netxduo_ether_instance->p_ctrl->receive_thread);
    tx_thread_delete(&p_netxduo_ether_instance->p_ctrl->receive_thread);
    tx_semaphore_delete(&p_netxduo_ether_instance->p_ctrl->ether_rx_semaphore);
#else

    /* Release all transmit packets. */
    for (uint32_t i = 0; i < p_ether_instance->p_cfg->num_tx_descriptors; i++)
    {
        if (NULL != p_netxduo_ether_instance->p_cfg->p_tx_packets[i])
        {
            nx_packet_release(p_netxduo_ether_instance->p_cfg->p_tx_packets[i]);
            p_netxduo_ether_instance->p_cfg->p_tx_packets[i] = NULL;
        }
    }

    /* Release all receive packets. */
    for (uint32_t i = 0; i < p_ether_instance->p_cfg->num_rx_descriptors; i++)
    {
        /* A slot is empty when its buffer is not given to the driver. */
        rm_netxduo_ether_release_rx_packet(&p_netxduo_ether_instance->p_cfg->p_rx_packets[i]);
    }
#endif
}

#if !RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT
static void rm_netxduo_receive_thread_entry (ULONG thread_input)
{
    rm_netxduo_ether_instance_t * p_netxduo_ether_instance = (rm_netxduo_ether_instance_t *) thread_input;

    while (1)
    {
        if (TX_SUCCESS == tx_semaphore_get(&p_netxduo_ether_instance->p_ctrl->ether_rx_semaphore, TX_WAIT_FOREVER))
        {
            rm_netxduo_ether_receive_packet(p_netxduo_ether_instance);
        }
    }
}

#endif

#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

/*
 * Set the interface of a newly allocated NetX packet and align its receive buffer to the requirement of the RMAC driver.
 */
static void rm_netxduo_ether_prepare_rx_packet (rm_netxduo_ether_instance_t * p_netxduo_ether_instance,
                                                NX_PACKET                   * p_nx_packet)
{
    /* nx_packet_allocate clears the interface of the packet. If it stays NULL, the IP stack treats the packet as received
     * on interface 0, and a protocol that is bound to another interface (e.g. the DHCP client) drops it. */
    p_nx_packet->nx_packet_address.nx_packet_interface_ptr = p_netxduo_ether_instance->p_ctrl->p_interface;

 #if BSP_PERIPHERAL_ESWM_PRESENT

    /*
     * RMAC doesn't have specific alignment requirements but doesn't support inserting padding so instead
     * align the ether packet to 4 bytes + 2 so that the IP header will always be 4-byte aligned.
     */
    p_nx_packet->nx_packet_prepend_ptr =
        (UCHAR *) ((((uint32_t) p_nx_packet->nx_packet_prepend_ptr + 3U) & ~(3U)) + 2);
 #else

    /*
     * Make sure that the buffer is 32 byte aligned (See "Receive descriptor"
     * in the EDMAC section of the relevant hardware manual)
     */
    p_nx_packet->nx_packet_prepend_ptr = (UCHAR *) (((uint32_t) p_nx_packet->nx_packet_prepend_ptr + 31U) & ~(31U));
 #endif
}

/*
 * Release the NetX packet of an RX slot and leave the slot empty. The slot is set to NULL here because nx_packet_release
 * clears the pointer only when the NetX error checking is enabled.
 */
static void rm_netxduo_ether_release_rx_packet (NX_PACKET ** pp_nx_packet)
{
    if (NULL != *pp_nx_packet)
    {
        if (NX_SUCCESS != nx_packet_release(*pp_nx_packet))
        {
            FSP_LOG_PRINT("Failed to release NetX Packet.");
        }

        *pp_nx_packet = NULL;
    }
}

/*
 * Allocate a NetX packet for each empty RX slot and give its buffer to the driver. A slot is empty when the allocation
 * failed at link up or in receiving, or when its buffer could not be given to the driver. This is called when a
 * transmission is completed, after the transmitted NetX packets are released, so that the packet pool has free packets.
 * With r_ether, this is also called at the start of the reception when rx_slot_empty is set, to give buffers to the
 * descriptors that have none (e.g. when no NetX packet could be allocated at link up). rx_slot_empty is updated here.
 */
static void rm_netxduo_ether_refill_rx_packets (rm_netxduo_ether_instance_t * p_netxduo_ether_instance)
{
    NX_PACKET             ** p_nx_buffers     = p_netxduo_ether_instance->p_cfg->p_rx_packets;
    ether_instance_t const * p_ether_instance = p_netxduo_ether_instance->p_cfg->p_ether_instance;
    bool empty_left = false;

    for (uint32_t k = 0U; k < p_ether_instance->p_cfg->num_rx_descriptors; k++)
    {
        if (NULL == p_nx_buffers[k])
        {
            if (NX_SUCCESS !=
                nx_packet_allocate(p_netxduo_ether_instance->p_ctrl->p_ip->nx_ip_default_packet_pool, &p_nx_buffers[k],
                                   NX_RECEIVE_PACKET, NX_NO_WAIT))
            {
                /* The packet pool is empty. Try again at the next transmit complete. */
                p_nx_buffers[k] = NULL;
                empty_left      = true;
                break;
            }

            rm_netxduo_ether_prepare_rx_packet(p_netxduo_ether_instance, p_nx_buffers[k]);

            if (FSP_SUCCESS !=
                p_ether_instance->p_api->rxBufferUpdate(p_ether_instance->p_ctrl,
                                                        p_nx_buffers[k]->nx_packet_prepend_ptr))
            {
                /* The driver has no free buffer node. Try again at the next transmit complete. */
                rm_netxduo_ether_release_rx_packet(&p_nx_buffers[k]);
                empty_left = true;
                break;
            }
        }
    }

    p_netxduo_ether_instance->p_ctrl->rx_slot_empty = empty_left;
}

/*
 * Get the index of the oldest NetX packet that waits for the transmit complete.
 *
 * The transmission is FIFO: the NetX packets are stored in the slots in the order of the transmission and the frames are
 * transmitted and completed in the same order. Therefore the used slots are contiguous, and the unused slots are between
 * the newest used slot and the oldest used slot.
 *
 * tx_packet_transmitted_index normally points to the oldest used slot. If it points to an unused slot, the oldest used
 * slot is the first used slot that follows it. If it points to a used slot, it is returned as it is (the unused slots are
 * not between them). If no slot is used, tx_packet_transmitted_index is returned.
 */
static uint32_t rm_netxduo_ether_oldest_tx_slot (rm_netxduo_ether_instance_t * p_netxduo_ether_instance)
{
    uint32_t slot_num = p_netxduo_ether_instance->p_cfg->p_ether_instance->p_cfg->num_tx_descriptors;
    uint32_t index    = p_netxduo_ether_instance->p_ctrl->tx_packet_transmitted_index;

    for (uint32_t k = 0U; k < slot_num; k++)
    {
        uint32_t slot = (index + k) % slot_num;
        if (NULL != p_netxduo_ether_instance->p_cfg->p_tx_packets[slot])
        {
            return slot;
        }
    }

    return index;
}

#endif                                 /* RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT */

/*******************************************************************************************************************//**
 * Process all Ethernet packets that have been received.
 **********************************************************************************************************************/
void rm_netxduo_ether_receive_packet (rm_netxduo_ether_instance_t * p_netxduo_ether_instance)
{
#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT
    NX_PACKET ** p_nx_buffers = p_netxduo_ether_instance->p_cfg->p_rx_packets;
#endif
    ether_instance_t const * p_ether_instance = p_netxduo_ether_instance->p_cfg->p_ether_instance;
    fsp_err_t                err              = FSP_SUCCESS;
    NX_PACKET              * p_nx_packet      = NULL;

#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT && !BSP_PERIPHERAL_ESWM_PRESENT

    /* r_ether does not advance the receive descriptor until a buffer is given by rxBufferUpdate, so read returns the same
     * descriptor again while it has no buffer. Give buffers to the descriptors that have none before reading, so that the
     * reception recovers by itself when the packet pool has free packets again, even if no transmission is completed.
     * The slots are searched only when one of them might be empty. */
    if (p_netxduo_ether_instance->p_ctrl->rx_slot_empty)
    {
        rm_netxduo_ether_refill_rx_packets(p_netxduo_ether_instance);
    }
#endif

    do
    {
#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

        /* Get a pointer to the packet received. */
        uint8_t * p_buffer_out;
        uint32_t  length = p_ether_instance->p_cfg->ether_buffer_size;
        err = p_ether_instance->p_api->read(p_ether_instance->p_ctrl, &p_buffer_out, &length);
        if (FSP_SUCCESS != err)
        {
            break;
        }

        /* Get the index of the NetX packet that was received. */
        uint32_t index = p_netxduo_ether_instance->p_ctrl->rx_packet_index;

        /*
         * If invalid Ethernet frames were received or if the driver previously failed to allocate a NetX packet, the index will need to be
         * incremented in order to get the NetX packet associated with the current buffer that has been received.
         */
        for (uint32_t i = 0;
             ((NULL == p_nx_buffers[index]) || (p_nx_buffers[index]->nx_packet_prepend_ptr != p_buffer_out)) &&
             i < p_ether_instance->p_cfg->num_rx_descriptors;
             i++)
        {
            index = (index + 1) % p_ether_instance->p_cfg->num_rx_descriptors; // NOLINT(clang-analyzer-core.DivideZero)
            FSP_LOG_PRINT("Skipping to the next NetX packet.");
        }

        /* Save the expected index of the next NetX packet index. */
        p_netxduo_ether_instance->p_ctrl->rx_packet_index = (index + 1) % // NOLINT(clang-analyzer-core.DivideZero)
                                                            p_ether_instance->p_cfg->num_rx_descriptors;

 #if BSP_PERIPHERAL_ESWM_PRESENT

        /* Verify that the NetX packet was found. */
        if ((NULL == p_nx_buffers[index]) || (p_nx_buffers[index]->nx_packet_prepend_ptr != p_buffer_out))
        {
            FSP_LOG_PRINT("Could not find the NetX packet associated with the received buffer.");
        }
        else
        {
            /*
             * p_rx_packets holds only the NetX packets whose buffers are given to the driver. Take the received packet out of
             * it before it is passed to NetX. Otherwise the slot keeps pointing to a packet that NetX releases and reuses, and
             * there is no empty slot left for the replacement packet.
             */
            NX_PACKET * p_nx_packet_received = p_nx_buffers[index];
            p_nx_buffers[index] = NULL;

            rm_netxduo_ether_receive_process_packet(p_netxduo_ether_instance, p_nx_packet_received, length);
        }

        /* Allocate a NetX packet whose buffer replaces the received buffer in the driver. */
        if (NX_SUCCESS !=
            nx_packet_allocate(p_netxduo_ether_instance->p_ctrl->p_ip->nx_ip_default_packet_pool, &p_nx_packet,
                               NX_RECEIVE_PACKET, NX_NO_WAIT))
        {
            /*
             * Even if a NetX packet could not be allocated, the received packet is processed below, because processing it
             * can release NetX packets (e.g. an ACK frame releases the transmitted packets). If it were dropped, the packet
             * pool might never recover. The slot stays empty and is filled again when a transmission is completed.
             */
            FSP_LOG_PRINT("Failed to allocate NetX Packet in receiving.");
        }
        else
        {
            rm_netxduo_ether_prepare_rx_packet(p_netxduo_ether_instance, p_nx_packet);

            /* Update the buffer pointer in the buffer descriptor. */
            if (FSP_SUCCESS !=
                p_ether_instance->p_api->rxBufferUpdate(p_ether_instance->p_ctrl, p_nx_packet->nx_packet_prepend_ptr))
            {
                FSP_LOG_PRINT("Failed to update buffer in r_ether driver.");

                /* The new buffer is not in the driver. Release the new packet, so that the slot stays empty and is
                 * filled again when a transmission is completed. The received frame is still processed above. */
                rm_netxduo_ether_release_rx_packet(&p_nx_packet);
            }
            else
            {
                /* Store pointer to the newly allocated NetX Packet in the slot of the received NetX Packet. */
                p_nx_buffers[index] = p_nx_packet;
            }
        }

 #else

        /*
         * r_ether returns the same descriptor on every read until a buffer is given to it by rxBufferUpdate. So every
         * received frame must be answered by giving a buffer to the descriptor, otherwise the reception stops (or this loop
         * never ends in the interrupt). The replacement NetX packet is allocated first. If that fails, the received buffer
         * is given back to the descriptor and the frame is dropped, so that the reception continues.
         */
        if ((NULL == p_nx_buffers[index]) || (p_nx_buffers[index]->nx_packet_prepend_ptr != p_buffer_out))
        {
            FSP_LOG_PRINT("Could not find the NetX packet associated with the received buffer.");

            /* The descriptor has no buffer that is owned by a NetX packet (a buffer could not be given to it before).
             * Stop reading. A buffer is given at the next reception or transmit complete. */
            p_netxduo_ether_instance->p_ctrl->rx_slot_empty = true;
            break;
        }

        NX_PACKET * p_nx_packet_received = p_nx_buffers[index];

        if (NX_SUCCESS !=
            nx_packet_allocate(p_netxduo_ether_instance->p_ctrl->p_ip->nx_ip_default_packet_pool, &p_nx_packet,
                               NX_RECEIVE_PACKET, NX_NO_WAIT))
        {
            FSP_LOG_PRINT("Failed to allocate NetX Packet in receiving.");

            /* Drop the frame. Give the received buffer back to the descriptor. The NetX packet stays in the slot. */
            if (FSP_SUCCESS != p_ether_instance->p_api->rxBufferUpdate(p_ether_instance->p_ctrl, p_buffer_out))
            {
                FSP_LOG_PRINT("Failed to update buffer in r_ether driver.");
                break;
            }
        }
        else
        {
            rm_netxduo_ether_prepare_rx_packet(p_netxduo_ether_instance, p_nx_packet);

            /* Update the buffer pointer in the buffer descriptor. */
            if (FSP_SUCCESS !=
                p_ether_instance->p_api->rxBufferUpdate(p_ether_instance->p_ctrl, p_nx_packet->nx_packet_prepend_ptr))
            {
                FSP_LOG_PRINT("Failed to update buffer in r_ether driver.");

                /* The new buffer is not in the driver, and the received frame is not processed. The same frame is read
                 * again at the next reception. */
                rm_netxduo_ether_release_rx_packet(&p_nx_packet);
                break;
            }

            /* Store pointer to the newly allocated NetX Packet in the slot of the received NetX Packet, and pass the
             * received NetX Packet to NetX. */
            p_nx_buffers[index] = p_nx_packet;

            rm_netxduo_ether_receive_process_packet(p_netxduo_ether_instance, p_nx_packet_received, length);
        }
 #endif
#else                                  /* RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT */
        /* Allocate NetX packet to copy data into. */
        if (NX_SUCCESS !=
            nx_packet_allocate(p_netxduo_ether_instance->p_ctrl->p_ip->nx_ip_default_packet_pool, &p_nx_packet,
                               NX_RECEIVE_PACKET, NX_NO_WAIT))
        {
            /* If a NetX packet could not be allocated, then the received packet must be dropped in order to receive the next packet. */
            FSP_LOG_PRINT("Failed to allocate NetX Packet in receiving.");
            err = FSP_ERR_ASSERTION;
        }
        else
        {
 #if BSP_PERIPHERAL_ESWM_PRESENT

            /*
             * RMAC doesn't have specific alignment requirements but doesn't support inserting padding so instead
             * align the ether packet to 4 bytes + 2 so that the IP header will always be 4-byte aligned.
             */
            p_nx_packet->nx_packet_prepend_ptr =
                (UCHAR *) ((((uint32_t) p_nx_packet->nx_packet_prepend_ptr + 3U) & ~(3U)) + 2);
 #else

            /*
             * Make sure that the buffer is 32 byte aligned (See "Receive descriptor" in the EDMAC section
             * of the relevant hardware manual)
             */
            p_nx_packet->nx_packet_prepend_ptr =
                (UCHAR *) (((uint32_t) p_nx_packet->nx_packet_prepend_ptr + 31U) & ~(31U));
 #endif

            p_nx_packet->nx_packet_address.nx_packet_interface_ptr = p_netxduo_ether_instance->p_ctrl->p_interface;

            uint32_t length = p_ether_instance->p_cfg->ether_buffer_size;
            err = p_ether_instance->p_api->read(p_ether_instance->p_ctrl, p_nx_packet->nx_packet_prepend_ptr, &length);
            if (FSP_SUCCESS != err)
            {
                if (NX_SUCCESS != nx_packet_release(p_nx_packet))
                {
                    FSP_LOG_PRINT("Failed to release NetX Packet.");
                }

                break;
            }

            rm_netxduo_ether_receive_process_packet(p_netxduo_ether_instance, p_nx_packet, length);
        }
#endif                                 /* RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT */
    } while (FSP_SUCCESS == err);
}

/*******************************************************************************************************************//**
 * Process Ethernet packet.
 **********************************************************************************************************************/
void rm_netxduo_ether_receive_process_packet (rm_netxduo_ether_instance_t * p_netxduo_ether_instance,
                                              NX_PACKET                   * p_nx_packet,
                                              uint32_t                      length)
{
    ether_instance_t const * p_ether_instance = p_netxduo_ether_instance->p_cfg->p_ether_instance;
    uint8_t                * p_mac_address    = p_ether_instance->p_cfg->p_mac_address;
    ULONG mac_msw = (ULONG) ((p_mac_address[0] << 8) | (p_mac_address[1] << 0));
    ULONG mac_lsw =
        (ULONG) ((p_mac_address[2] << 24) | (p_mac_address[3] << 16) | (p_mac_address[4] << 8) |
                 (p_mac_address[5] << 0));

    /* Pick up the destination MAC address from the packet.  */
    ULONG destination_address_msw = (ULONG) *(p_nx_packet->nx_packet_prepend_ptr);
    destination_address_msw = (destination_address_msw << 8) |
                              (ULONG) *(p_nx_packet->nx_packet_prepend_ptr + 1);
    ULONG destination_address_lsw = (ULONG) *(p_nx_packet->nx_packet_prepend_ptr + 2);
    destination_address_lsw = (destination_address_lsw << 8) |
                              (ULONG) *(p_nx_packet->nx_packet_prepend_ptr + 3);
    destination_address_lsw = (destination_address_lsw << 8) |
                              (ULONG) *(p_nx_packet->nx_packet_prepend_ptr + 4);
    destination_address_lsw = (destination_address_lsw << 8) |
                              (ULONG) *(p_nx_packet->nx_packet_prepend_ptr + 5);

    bool multicast_group = false;

    /* Check if the packet is an IPv4 Multicast packet. */
    if ((destination_address_msw == 0x00000100U) && ((destination_address_lsw >> 24U) == 0x5EU)) // NOLINT(readability-magic-numbers)
    {
        /* Check if the IP instance is a member of the group. */
        for (uint32_t i = 0; i < NX_MAX_MULTICAST_GROUPS; i++)
        {
            /* IPv4 multicast MAC addresses always begin with 0x0100 so only destination_address_lsw needs to be checked. */
            if (destination_address_lsw ==
                p_netxduo_ether_instance->p_ctrl->multicast_mac_addresses[i].mac_address_lsw)
            {
                multicast_group = true;
                break;
            }
        }
    }

    /* Only process packets that are meant for this mac address (dest=Broadcast/mac_address). */
    if (((destination_address_msw == ((ULONG) 0x0000FFFF)) &&  // NOLINT(readability-magic-numbers)
         (destination_address_lsw == ((ULONG) 0xFFFFFFFF))) || // NOLINT(readability-magic-numbers)
        ((destination_address_msw == mac_msw) &&               // NOLINT(readability-magic-numbers)
         (destination_address_lsw == mac_lsw)) ||              // NOLINT(readability-magic-numbers)
        (destination_address_msw == ((ULONG) 0x00003333)) ||   // NOLINT(readability-magic-numbers)
        ((destination_address_msw == 0) && (destination_address_lsw == 0)) ||
        multicast_group)
    {
        /* Get the Ethernet packet id. */
        UINT packet_type = (((UINT) (*(p_nx_packet->nx_packet_prepend_ptr + 12))) << 8) |
                           ((UINT) (*(p_nx_packet->nx_packet_prepend_ptr + 13)));

        if ((packet_type == NX_ETHERNET_IP) ||
#ifndef NX_DISABLE_IPV6
            (packet_type == NX_ETHERNET_IPV6) ||
#endif
            (packet_type == NX_ETHERNET_ARP)
#if RM_NETXDUO_ETHER_RARP_SUPPORT
            || (packet_type == NX_ETHERNET_RARP)
#endif
            )
        {
            /* Update length. */
            p_nx_packet->nx_packet_length = length;

            /* Move the append ptr to the new end of data. */
            p_nx_packet->nx_packet_append_ptr = p_nx_packet->nx_packet_prepend_ptr +
                                                p_nx_packet->nx_packet_length;

            /* Remove the Ethernet packet header. */
            uint32_t padding = p_ether_instance->p_cfg->padding;
            p_nx_packet->nx_packet_prepend_ptr += (NX_ETHERNET_SIZE + padding);
            p_nx_packet->nx_packet_length      -= (NX_ETHERNET_SIZE + padding);

            switch (packet_type)
            {
                case NX_ETHERNET_IP:
#ifndef NX_DISABLE_IPV6
                case NX_ETHERNET_IPV6:
#endif
                    {
                        /* Process the IP packet. */
                        _nx_ip_packet_deferred_receive(p_netxduo_ether_instance->p_ctrl->p_ip, p_nx_packet);
                        break;
                    }

                case NX_ETHERNET_ARP:
                {
                    /* Process the ARP packet. */
                    _nx_arp_packet_deferred_receive(p_netxduo_ether_instance->p_ctrl->p_ip, p_nx_packet);
                    break;
                }

#if RM_NETXDUO_ETHER_RARP_SUPPORT
                case NX_ETHERNET_RARP:
                {
                    /* Process the RARP packet. */
                    _nx_rarp_packet_deferred_receive(p_netxduo_ether_instance->p_ctrl->p_ip, p_nx_packet);
                    break;
                }
#endif

                default:
                {
                    break;
                }
            }
        }
        else
        {
            if (NX_SUCCESS != nx_packet_release(p_nx_packet))
            {
                FSP_LOG_PRINT("Failed to release NetX Packet.");
            }

            /* Explicitly set to NULL. */
            p_nx_packet = NULL;
        }
    }
    else
    {
        if (NX_SUCCESS != nx_packet_release(p_nx_packet))
        {
            FSP_LOG_PRINT("Failed to release NetX Packet.");
        }

        /* Explicitly set to NULL. */
        p_nx_packet = NULL;
    }
}

/*******************************************************************************************************************//**
 * Timer callback for notifying the driver to poll the Ethernet link status.
 **********************************************************************************************************************/
void rm_event_timer_callback (ULONG data)
{
    rm_netxduo_ether_instance_t * p_netxduo_ether_instance = (rm_netxduo_ether_instance_t *) data;

    /* Call NetX to register a deferred event.  */
    _nx_ip_driver_deferred_processing(p_netxduo_ether_instance->p_ctrl->p_ip);
}

/*******************************************************************************************************************//**
 * Callback from r_ether / r_rmac ISR.
 *
 * Releases the transmitted packets and refills the RX slots on a transmit complete. When a packet is received, it is
 * processed in this callback (zero copy) or the receive thread is notified using a semaphore (copy).
 * Processes Link Up and Link Down events.
 **********************************************************************************************************************/
void rm_netxduo_ether_callback (ether_callback_args_t * p_args)
{
    /* Get the ether interface from a global pointer because r_ether does not set p_contect in p_args. */
    rm_netxduo_ether_instance_t * p_netxduo_ether_instance = (rm_netxduo_ether_instance_t *) p_args->p_context;
    ether_instance_t const      * p_ether_instance         = p_netxduo_ether_instance->p_cfg->p_ether_instance;

    /* Either the callback was called from an ISR or it was called from the linkProcess. */
    switch (p_args->event)
    {
        /* Packet Transmitted. */
        case ETHER_EVENT_TX_COMPLETE:
        {
#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

            /* The implementation depends on that the transmission is FIFO: the frames are transmitted and completed in the
             * order of the transmission, and the NetX packets are stored in p_tx_packets in the same order. Start from the
             * oldest NetX packet that is not released, even if tx_packet_transmitted_index points to a wrong slot. */
            uint32_t checking_transmitted_index = rm_netxduo_ether_oldest_tx_slot(p_netxduo_ether_instance);
            if (NULL != p_netxduo_ether_instance->p_cfg->p_tx_packets[checking_transmitted_index])
            {
                uint8_t * p_buffer_current = NULL;
                uint8_t * p_buffer_last    = NULL;

                /* Retrieve all transmitted buffers for continuous transmissions during disabling interrupts.
                 * The loop ends when no NetX packet waits for the transmit complete. */
                fsp_err_t tx_get_err = p_ether_instance->p_api->txStatusGet(p_ether_instance->p_ctrl, &p_buffer_last);
                while ((FSP_SUCCESS == tx_get_err) &&
                       (NULL != p_netxduo_ether_instance->p_cfg->p_tx_packets[checking_transmitted_index]))
                {
                    /* The returned buffer might be one that is already released (e.g. the transmit complete interrupt of
                     * a frame that was released together with a previous one). Release the packets only when the buffer
                     * is found, otherwise packets that are not transmitted yet would be released. */
                    bool     buffer_found = false;
                    uint32_t search_idx   = checking_transmitted_index;
                    for (uint32_t k = 0U;
                         k < p_ether_instance->p_cfg->num_tx_descriptors;
                         k++)
                    {
                        NX_PACKET * p_search_packet = p_netxduo_ether_instance->p_cfg->p_tx_packets[search_idx];
                        if ((NULL != p_search_packet) &&
                            ((p_search_packet->nx_packet_prepend_ptr - NX_ETHERNET_SIZE) == p_buffer_last))
                        {
                            buffer_found = true;
                            break;
                        }

                        search_idx = (search_idx + 1U) % p_ether_instance->p_cfg->num_tx_descriptors;
                    }

                    if (!buffer_found)
                    {
 #if BSP_PERIPHERAL_ESWM_PRESENT

                        /* Discard the buffer and check the next one. */
                        if (FSP_SUCCESS !=
                            p_ether_instance->p_api->txStatusGet(p_ether_instance->p_ctrl, &p_buffer_last))
                        {
                            break;
                        }

                        continue;
 #else

                        /* txStatusGet of r_ether returns the same buffer every time. */
                        break;
 #endif
                    }

                    /* Reset the tx nx_packet tracker related to the retrieved buffer. */
                    uint32_t released = 0;
                    do
                    {
                        /* Get the pointer to the next NX_PACKET to release. */
                        NX_PACKET * p_nx_packet_current =
                            p_netxduo_ether_instance->p_cfg->p_tx_packets[checking_transmitted_index];

                        if (NULL != p_nx_packet_current)
                        {
                            /* Calculate the pointer to the start of the Ethernet packet that was transmitted. */
                            p_buffer_current = p_nx_packet_current->nx_packet_prepend_ptr - NX_ETHERNET_SIZE;

                            bool is_last_buffer = (p_buffer_current == p_buffer_last);

                            /* The transmission is FIFO, so the NetX packets stored before the one of the retrieved buffer
                             * have been transmitted as well (e.g. r_ether returns only the last transmitted buffer, and
                             * the completion of several frames can be notified at once). Release all of them up to the
                             * retrieved buffer, otherwise they and their semaphore counts are lost. *//* Release the NX_PACKET. */
                            if (TX_SUCCESS != nx_packet_transmit_release(p_nx_packet_current))
                            {
                                FSP_LOG_PRINT("Failed to release NetX transmit Packet.");
                            }

                            /* Remove the NX_PACKET from the transmit queue. */
                            p_netxduo_ether_instance->p_cfg->p_tx_packets[checking_transmitted_index] = NULL;

                            /* Synchronize the IP task with the transmit complete ISR. */
                            if (TX_SUCCESS !=
                                tx_semaphore_ceiling_put(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore,
                                                         p_ether_instance->p_cfg->num_tx_descriptors))
                            {
                                FSP_LOG_PRINT("Failed to increment tx semaphore.");
                            }

                            if (is_last_buffer)
                            {
                                /* Set the next starting search index. */
                                checking_transmitted_index = checking_transmitted_index + 1;
                                if (checking_transmitted_index == p_ether_instance->p_cfg->num_tx_descriptors)
                                {
                                    checking_transmitted_index = 0;
                                }

                                break;
                            }
                        }

                        /* Calculate the index of the next NX_PACKET. */
                        checking_transmitted_index = checking_transmitted_index + 1;
                        if (checking_transmitted_index == p_ether_instance->p_cfg->num_tx_descriptors)
                        {
                            checking_transmitted_index = 0;
                        }
                    } while ((p_buffer_current != p_buffer_last) &&
                             (++released < p_ether_instance->p_cfg->num_tx_descriptors));

                    if (released >= p_ether_instance->p_cfg->num_tx_descriptors)
                    {
                        FSP_LOG_PRINT("Failed to get the last NX_PACKET transmitted.");
                    }

                    p_netxduo_ether_instance->p_ctrl->tx_packet_transmitted_index = checking_transmitted_index;

 #if BSP_PERIPHERAL_ESWM_PRESENT

                    /* Try to retrieve a next transmitted buffer. */
                    if (FSP_SUCCESS != p_ether_instance->p_api->txStatusGet(p_ether_instance->p_ctrl, &p_buffer_last))
                    {
                        break;
                    }

 #else

                    /* txStatusGet of r_ether does not consume the transmitted buffer and returns the last transmitted
                     * buffer every time. Retrieve it only once. */
                    break;
 #endif
                }

                /* The frames are transmitted and their buffer nodes are returned to the driver. Fill the empty slots. */
                rm_netxduo_ether_refill_rx_packets(p_netxduo_ether_instance);

                /* Report the failure to get the first transmitted buffer. */
                if (FSP_SUCCESS != tx_get_err)
                {
                    FSP_LOG_PRINT("Failed to get the last buffer transmitted.");
                }
            }

#else

            /* Synchronize the IP task with the transmit complete ISR. */
            if (TX_SUCCESS !=
                tx_semaphore_ceiling_put(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore,
                                         p_ether_instance->p_cfg->num_tx_descriptors))
            {
                FSP_LOG_PRINT("Failed to increment tx semaphore.");
            }
#endif

            break;
        }

        case ETHER_EVENT_RX_MESSAGE_LOST:
        case ETHER_EVENT_RX_COMPLETE:
        {
#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT
            rm_netxduo_ether_receive_packet(p_netxduo_ether_instance);
#else
            if (TX_SUCCESS !=
                tx_semaphore_put(&p_netxduo_ether_instance->p_ctrl->ether_rx_semaphore))
            {
                FSP_LOG_PRINT("Failed to increment rx semaphore.");
            }
#endif
            break;
        }

        case ETHER_EVENT_LINK_ON:
        {
#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

            /* Don't call R_BSP_IrqDisable when irq is FSP_INVALID_VECTOR(-33) because this causes memory access violation.
             * And, this is not necessary because rxBufferUpdate of r_rmac has the own critical section. */

            /* Allocate NetX Packets required for receiving data. */
            NX_PACKET ** p_rx_buffers = p_netxduo_ether_instance->p_cfg->p_rx_packets;
            p_netxduo_ether_instance->p_ctrl->rx_slot_empty = false;
            for (uint32_t i = 0; i < p_ether_instance->p_cfg->num_rx_descriptors; i++)
            {
                if (NX_SUCCESS !=
                    nx_packet_allocate(p_netxduo_ether_instance->p_ctrl->p_ip->nx_ip_default_packet_pool,
                                       &p_rx_buffers[i], NX_RECEIVE_PACKET, TX_NO_WAIT))
                {
                    FSP_LOG_PRINT("Failed to allocate NetX Packet in link_on.");
                    p_netxduo_ether_instance->p_ctrl->rx_slot_empty = true;
                }
                else
                {
                    rm_netxduo_ether_prepare_rx_packet(p_netxduo_ether_instance, p_rx_buffers[i]);

                    /* Update the buffer pointer in the buffer descriptor. */
                    if (FSP_SUCCESS !=
                        p_ether_instance->p_api->rxBufferUpdate(p_ether_instance->p_ctrl,
                                                                p_rx_buffers[i]->nx_packet_prepend_ptr))
                    {
                        FSP_LOG_PRINT("Failed to update buffer in r_ether driver.");

                        /* The buffer is not in the driver. Release the packet and leave the slot empty. It is allocated
                         * and given to the driver again when a transmission is completed. */
                        rm_netxduo_ether_release_rx_packet(&p_rx_buffers[i]);
                        p_netxduo_ether_instance->p_ctrl->rx_slot_empty = true;
                    }
                }
            }
#endif

            /* Notify NetX that the link is up. */
            p_netxduo_ether_instance->p_ctrl->p_interface->nx_interface_link_up = NX_TRUE;
            _nx_ip_driver_link_status_event(p_netxduo_ether_instance->p_ctrl->p_ip,
                                            p_netxduo_ether_instance->p_ctrl->p_interface->nx_interface_index);
            break;
        }

        case ETHER_EVENT_LINK_OFF:
        {
#if RM_NETXDUO_ETHER_ZERO_COPY_SUPPORT

            /*
             * When the link is re-established, the Ethernet driver will reset all of the buffer descriptors.
             * Release NetX Packets (New packets will be allocated when the link is up).
             */
            p_netxduo_ether_instance->p_ctrl->tx_packet_index             = 0;
            p_netxduo_ether_instance->p_ctrl->tx_packet_transmitted_index = 0;
            NX_PACKET ** p_tx_buffers = p_netxduo_ether_instance->p_cfg->p_tx_packets;
            for (uint32_t i = 0; i < p_ether_instance->p_cfg->num_tx_descriptors; i++)
            {
                if (NULL != p_tx_buffers[i])
                {
                    if (NX_SUCCESS != nx_packet_release(p_tx_buffers[i]))
                    {
                        FSP_LOG_PRINT("Failed to release NetX Packet.");
                    }

                    if (NX_SUCCESS !=
                        tx_semaphore_ceiling_put(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore,
                                                 p_ether_instance->p_cfg->num_tx_descriptors))
                    {
                        FSP_LOG_PRINT("Failed to increment tx semaphore.");
                    }

                    p_tx_buffers[i] = NULL;
                }
            }

            p_netxduo_ether_instance->p_ctrl->rx_packet_index = 0;
            NX_PACKET ** p_rx_buffers = p_netxduo_ether_instance->p_cfg->p_rx_packets;
            for (uint32_t i = 0; i < p_ether_instance->p_cfg->num_rx_descriptors; i++)
            {
                /* A slot is empty when its buffer is not given to the driver.
                 * The slot is set to NULL even when failed to release the packet. */
                rm_netxduo_ether_release_rx_packet(&p_rx_buffers[i]);
            }

#else
            while (TX_CEILING_EXCEEDED !=
                   tx_semaphore_ceiling_put(&p_netxduo_ether_instance->p_ctrl->ether_tx_semaphore,
                                            p_ether_instance->p_cfg->num_tx_descriptors))
            {
                ;
            }
#endif

            /* Notify NetX that the link is down. */
            p_netxduo_ether_instance->p_ctrl->p_interface->nx_interface_link_up = NX_FALSE;
            _nx_ip_driver_link_status_event(p_netxduo_ether_instance->p_ctrl->p_ip,
                                            p_netxduo_ether_instance->p_ctrl->p_interface->nx_interface_index);
            break;
        }

        default:
        {
            break;
        }
    }
}

#ifndef NX_DISABLE_PACKET_CHAIN

/*******************************************************************************************************************//**
 * Flatten a chained NetX packet into a single contiguous packet.
 **********************************************************************************************************************/
static UINT rm_netxduo_ether_packet_flatten (NX_PACKET_POOL * p_packet_pool,
                                             NX_PACKET      * p_packet,
                                             NX_PACKET     ** pp_flattened_packet)
{
    ULONG packet_length;
    ULONG bytes_copied;
    UINT  status;

    /* nx_packet_length includes the data in every packet in the chain. Obtain the logical chain length first so
     * the destination capacity can be checked before copying any data. */
    status = nx_packet_length_get(p_packet, &packet_length);
    if (NX_SUCCESS != status)
    {
        /* Failed to get the length of the packet. */
        FSP_LOG_PRINT("Failed to get the length of the packet.");

        return status;
    }

    /* The copied data already contains the IP header, so reserve only physical-layer headroom here. */
    status = nx_packet_allocate(p_packet_pool, pp_flattened_packet, NX_PHYSICAL_HEADER, NX_NO_WAIT);
    if (NX_SUCCESS != status)
    {
        /* Failed to allocate a new packet. */
        FSP_LOG_PRINT("Failed to allocate NetX Packet.");

        return status;
    }

    /* A packet allocated from a pool is not guaranteed to hold the complete chain. This check prevents the
     * extraction API from writing past the destination packet when the packet pool is too small. */
    if (packet_length > (ULONG) ((*pp_flattened_packet)->nx_packet_data_end -
                                 (*pp_flattened_packet)->nx_packet_prepend_ptr))
    {
        if (NX_SUCCESS != nx_packet_release(*pp_flattened_packet))
        {
            FSP_LOG_PRINT("Failed to release NetX Packet.");
        }

        *pp_flattened_packet = NX_NULL;

        /* Packet length exceeds allocated buffer size. */
        FSP_LOG_PRINT("Packet length exceeds allocated buffer size.");

        return NX_SIZE_ERROR;
    }

    /* Start at offset zero, the beginning of the IP packet data in the first packet, and copy the requested bytes
     * across the chain in order into the contiguous replacement packet. */
    status = nx_packet_data_extract_offset(p_packet,
                                           0,
                                           (*pp_flattened_packet)->nx_packet_prepend_ptr,
                                           packet_length,
                                           &bytes_copied);

    /* The full chain length must be copied. Reject a short copy even if the API returned success, since sending
     * only part of the IP packet would produce an invalid frame. */
    if ((NX_SUCCESS != status) || (bytes_copied != packet_length))
    {
        if (NX_SUCCESS != nx_packet_release(*pp_flattened_packet))
        {
            FSP_LOG_PRINT("Failed to release NetX Packet.");
        }

        *pp_flattened_packet = NX_NULL;

        /* Failed to extract packet data. */
        FSP_LOG_PRINT("Failed to extract packet data.");

        return (NX_SUCCESS == status) ? NX_SIZE_ERROR : status;
    }

    /* The copy writes bytes directly into the buffer without updating packet metadata. Mark the copied IP packet
     * as valid data so later Ethernet-header insertion and transmission use the correct start and length. */
    (*pp_flattened_packet)->nx_packet_length     = packet_length;
    (*pp_flattened_packet)->nx_packet_append_ptr = (*pp_flattened_packet)->nx_packet_prepend_ptr + packet_length;

    return NX_SUCCESS;
}

#endif
