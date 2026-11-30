/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_GPTP_SYS_PORT_COMMON_H
#define RM_GPTP_SYS_PORT_COMMON_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Callback Function Parameter Data */
typedef struct st_gptp_sys_port_callback_args
{
    uint8_t * p_recv_buffer;           ///< Receive buffer that is not gptp frame.
    uint32_t  recv_buffer_size;        ///< Receive buffer size.
} gptp_sys_port_callback_args_t;

/** Configuration parameters. */
typedef struct st_gptp_sys_port_cfg
{
    void (* p_callback)(gptp_sys_port_callback_args_t * p_args); ///< Callback invoked when a non-gPTP frame is received.

    void       * p_context;                                      ///< Placeholder for user data.
    void const * p_extend;                                       ///< Placeholder for extension data.
} gptp_sys_port_cfg_t;

/** Control block.  Allocate an instance specific control block to pass into the API calls. */
typedef void gptp_sys_port_ctrl_t;

/** This structure encompasses everything that is needed to use an instance of this interface. */
typedef struct st_gptp_sys_port_instance
{
    gptp_sys_port_ctrl_t * p_ctrl;     ///< pointer to initial configuration.
    gptp_sys_port_cfg_t  * p_cfg;      ///< pointer to initial configuration.
} gptp_sys_port_instance_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_GPTP_SYS_PORT_COMMON_H */
