/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_LIBJPEG_PORT_H
#define RM_LIBJPEG_PORT_H

/*******************************************************************************************************************//**
 * @addtogroup RM_LIBJPEG_PORT
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <stdlib.h>
#include <setjmp.h>
#include "bsp_api.h"
#include "jpeglib.h"
#include "jerror.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/**  Renesas error manager */
typedef struct st_rm_libjpeg_port_error_mgr
{
    struct jpeg_error_mgr err_mgr;     ///< Public fields for error manager

    J_MESSAGE_CODE last_error_code;    ///< Last error code reported by libjpeg
    jmp_buf        setjmp_buffer;      ///< Jump buffer used to return to the caller on error
} rm_libjpeg_port_error_mgr_t;

/** Renesas destination memory manager */
typedef struct st_rm_libjpeg_port_mem_dst_mgr
{
    struct jpeg_destination_mgr dst_mgr; ///< Public fields for destination memory manager

    unsigned char ** outbuffer;          ///< Pointer to the caller's variable that receives the output buffer address
    unsigned long  * outsize;            ///< Pointer to the caller's variable: buffer capacity on input, encoded size on output
    JOCTET         * buffer;             ///< Output buffer that receives the encoded JPEG data
    size_t           bufsize;            ///< Capacity of the output buffer in bytes
} rm_libjpeg_port_mem_dst_mgr_t;

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_LIBJPEG_PORT_H

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_LIBJPEG_PORT)
 **********************************************************************************************************************/
