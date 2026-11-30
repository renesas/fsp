/*
 * jdatadst.c
 *
 * This file was part of the Independent JPEG Group's software:
 * Copyright (C) 1994-1996, Thomas G. Lane.
 * Modified 2009-2012 by Guido Vollbeding.
 * libjpeg-turbo Modifications:
 * Copyright (C) 2013, 2016, 2022, 2026, D. R. Commander.
 * For conditions of distribution and use, see the accompanying README.ijg
 * file.
 *
 * This file contains compression data destination routines for the case of
 * emitting JPEG data to memory or to a file (or any stdio stream).
 * While these routines are sufficient for most applications,
 * some will want to use a different destination manager.
 * IMPORTANT: we assume that fwrite() will correctly transcribe an array of
 * JOCTETs into 8-bit-wide elements on external storage.  If char is wider
 * than 8 bits on your machine, you may need to do some tweaking.
 */

/*
 * Copyright (C) 2026 Modified by Renesas Electronics Corporation and/or its affiliates
 *
 * This file is a port file for jdatadst.c of main stream libjpeg-repo, created and maintained by Renesas.
 * Changes made by Renesas:
 *  - Remove the stdio-based destination manager (jpeg_stdio_dest() and its helper functions); only the
 *    memory destination manager (jpeg_mem_dest()) is provided.
 *  - Change empty_mem_output_buffer() to report an error (ERREXIT) instead of reallocating a larger
 *    buffer when it is full.
 */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_libjpeg_port.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define OUTPUT_BUF_SIZE    (4096)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void init_mem_destination(j_compress_ptr cinfo);
static int  empty_mem_output_buffer(j_compress_ptr cinfo);
static void term_mem_destination(j_compress_ptr cinfo);

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the memory destination manager. Called by the library before any compressed data is written.
 * Nothing needs to be done in this port.
 *
 * @param[in]  cinfo    Pointer to the JPEG compression object.
 **********************************************************************************************************************/
static void init_mem_destination (j_compress_ptr cinfo)
{
    /* Nothing need to be done here.
     * Casting cinfo to void to avoid compiler warning.
     */
    (void) cinfo;
}

/*******************************************************************************************************************//**
 * Called by the library when the output buffer is full. The buffer cannot be enlarged in this port, so the error
 * JERR_BUFFER_SIZE is raised.
 *
 * @param[in]  cinfo    Pointer to the JPEG compression object.
 *
 * @retval FALSE    Not reached. ERREXIT jumps back to the saved setjmp buffer.
 **********************************************************************************************************************/
static int empty_mem_output_buffer (j_compress_ptr cinfo)
{
    ERREXIT(cinfo, JERR_BUFFER_SIZE);

    return FALSE;                      // Not reached
}

/*******************************************************************************************************************//**
 * Terminates the memory destination manager. Called by the library after compression is finished. Writes the
 * address of the output buffer and the number of bytes written back to the variables provided by the application.
 *
 * @param[in]  cinfo    Pointer to the JPEG compression object.
 **********************************************************************************************************************/
static void term_mem_destination (j_compress_ptr cinfo)
{
    rm_libjpeg_port_mem_dst_mgr_t * p_dest = (rm_libjpeg_port_mem_dst_mgr_t *) cinfo->dest;

    *p_dest->outbuffer = p_dest->buffer;
    *p_dest->outsize   = (unsigned long) (p_dest->bufsize - p_dest->dst_mgr.free_in_buffer);
}

/*******************************************************************************************************************//**
 * Prepares the compression object for output to a memory buffer. If *outbuffer is NULL or *outsize is 0, a buffer
 * of OUTPUT_BUF_SIZE bytes is allocated with malloc(). The buffer is not enlarged when it becomes full.
 *
 * The error JERR_BUFFER_SIZE is raised if outbuffer or outsize is NULL, or if the destination manager was not
 * created by this function. The error JERR_OUT_OF_MEMORY is raised if the initial buffer cannot be allocated.
 *
 * @param[in]      cinfo        Pointer to the JPEG compression object.
 * @param[in,out]  outbuffer    Pointer to the output buffer pointer. Updated with the buffer address when
 *                              compression is finished.
 * @param[in,out]  outsize      Pointer to the output buffer size in bytes. Updated with the number of bytes
 *                              written when compression is finished.
 **********************************************************************************************************************/
void jpeg_mem_dest (j_compress_ptr cinfo, unsigned char ** outbuffer, unsigned long * outsize)
{
    rm_libjpeg_port_mem_dst_mgr_t * p_dest;

    if ((outbuffer == NULL) || (outsize == NULL)) // Sanity check
    {
        ERREXIT(cinfo, JERR_BUFFER_SIZE);

        return;
    }

    /* The destination object is made permanent so that multiple JPEG images
     * can be written to the same buffer without re-executing jpeg_mem_dest.
     */
    if (cinfo->dest == NULL)           // First time for this JPEG object?
    {
        cinfo->dest = (struct jpeg_destination_mgr *)
                      (*cinfo->mem->alloc_small)((j_common_ptr) cinfo, JPOOL_PERMANENT,
                                                 sizeof(rm_libjpeg_port_mem_dst_mgr_t));
    }
    else if (cinfo->dest->init_destination != init_mem_destination)
    {
        /* It is unsafe to reuse the existing destination manager unless it was
         * created by this function.
         */
        ERREXIT(cinfo, JERR_BUFFER_SIZE);

        return;
    }
    else
    {
        /* Existing destination manager was created by this function; reuse it. */
    }

    p_dest = (rm_libjpeg_port_mem_dst_mgr_t *) cinfo->dest;
    p_dest->dst_mgr.init_destination    = init_mem_destination;
    p_dest->dst_mgr.empty_output_buffer = empty_mem_output_buffer;
    p_dest->dst_mgr.term_destination    = term_mem_destination;
    p_dest->outbuffer = outbuffer;
    p_dest->outsize   = outsize;

    if ((*outbuffer == NULL) || (*outsize == 0))
    {
        /* Allocate initial buffer */
        *outbuffer = (unsigned char *) malloc(OUTPUT_BUF_SIZE);

        if (*outbuffer == NULL)
        {
            ERREXIT1(cinfo, JERR_OUT_OF_MEMORY, 10);

            return;
        }

        *outsize = OUTPUT_BUF_SIZE;
    }

    p_dest->buffer = *outbuffer;
    p_dest->dst_mgr.next_output_byte = p_dest->buffer;
    p_dest->bufsize                = *outsize;
    p_dest->dst_mgr.free_in_buffer = p_dest->bufsize;
}
