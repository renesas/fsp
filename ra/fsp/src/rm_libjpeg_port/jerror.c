/*
 * jerror.c
 *
 * This file was part of the Independent JPEG Group's software:
 * Copyright (C) 1991-1998, Thomas G. Lane.
 * libjpeg-turbo Modifications:
 * Copyright (C) 2022, 2024, D. R. Commander.
 * For conditions of distribution and use, see the accompanying README.ijg
 * file.
 *
 * This file contains simple error-reporting and trace-message routines.
 * These are suitable for Unix-like systems and others where writing to
 * stderr is the right thing to do.  Many applications will want to replace
 * some or all of these routines.
 *
 * If you define USE_WINDOWS_MESSAGEBOX in jconfig.h or in the makefile,
 * you get a Windows-specific hack to display error messages in a dialog box.
 * It ain't much, but it beats dropping error messages into the bit bucket,
 * which is what happens to output to stderr under most Windows C compilers.
 *
 * These routines are used by both the compression and decompression code.
 */

/*
 * Copyright (C) 2026 Modified by Renesas Electronics Corporation and/or its affiliates
 *
 * This file is a port file for jerror.c of main stream libjpeg-repo, created and maintained by Renesas.
 * Changes made by Renesas:
 *  - Change error_exit() to longjmp() back to a saved setjmp buffer (recording the last error code)
 *    instead of calling exit().
 *  - Stub out emit_message(), output_message(), format_message(), and reset_error_mgr(), and remove
 *    the message string table, since message/trace output is not used in this bare-metal port.
 */

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_libjpeg_port.h"

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void error_exit(j_common_ptr cinfo);
static void emit_message(j_common_ptr cinfo, int msg_level);
static void reset_error_mgr(j_common_ptr cinfo);
static void output_message(j_common_ptr cinfo);
static void format_message(j_common_ptr cinfo, char * buffer);

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Error handler installed in jpeg_error_mgr::error_exit. Releases the JPEG object, stores the error code in the
 * error manager and jumps back to the saved setjmp buffer instead of terminating the program.
 *
 * @note This function does not return to its caller.
 *
 * @param[in]  cinfo    Pointer to the common JPEG compress/decompress object.
 **********************************************************************************************************************/
static void error_exit (j_common_ptr cinfo)
{
    /* Let the memory manager delete any temp files before we die */
    jpeg_destroy(cinfo);

    /* Store last error code  */
    rm_libjpeg_port_error_mgr_t * p_err = (rm_libjpeg_port_error_mgr_t *) cinfo->err;
    p_err->last_error_code = (J_MESSAGE_CODE) cinfo->err->msg_code;

    /* Jump back to where we setjmp */
    longjmp(p_err->setjmp_buffer, 1);
}

/*******************************************************************************************************************//**
 * Handler installed in jpeg_error_mgr::emit_message. Warning and trace messages are not supported in this
 * bare-metal port, so nothing is output.
 *
 * @param[in]  cinfo        Pointer to the common JPEG compress/decompress object.
 * @param[in]  msg_level    Message level. Unused.
 **********************************************************************************************************************/
static void emit_message (j_common_ptr cinfo, int msg_level)
{
    /* Casting to avoid compiler warning.
     * Because this port is intended to be used in bare-metal environment. There is no need to have error message.
     */
    (void) cinfo;
    (void) msg_level;
}

/*******************************************************************************************************************//**
 * Handler installed in jpeg_error_mgr::reset_error_mgr. There is no message state to reset in this port.
 *
 * @param[in]  cinfo    Pointer to the common JPEG compress/decompress object.
 **********************************************************************************************************************/
static void reset_error_mgr (j_common_ptr cinfo)
{
    /* Casting to avoid compiler warning.
     * Because this port is intended to be used in bare-metal environment. There is no need to have error message.
     */
    (void) cinfo;
}

/*******************************************************************************************************************//**
 * Handler installed in jpeg_error_mgr::output_message. Error messages are not supported in this bare-metal
 * port, so nothing is output.
 *
 * @param[in]  cinfo    Pointer to the common JPEG compress/decompress object.
 **********************************************************************************************************************/
static void output_message (j_common_ptr cinfo)
{
    /* Casting to avoid compiler warning.
     * Because this port is intended to be used in bare-metal environment. There is no need to have error message.
     */
    (void) cinfo;
}

/*******************************************************************************************************************//**
 * Handler installed in jpeg_error_mgr::format_message. The message string table is not available in this port, so
 * the buffer is not modified.
 *
 * @param[in]  cinfo     Pointer to the common JPEG compress/decompress object.
 * @param[out] buffer    Buffer for the formatted message. Unused.
 **********************************************************************************************************************/
static void format_message (j_common_ptr cinfo, char * buffer)
{
    /* Casting to avoid compiler warning.
     * Because this port is intended to be used in bare-metal environment. There is no need to have error message.
     */
    (void) cinfo;
    (void) *buffer;
}

/*******************************************************************************************************************//**
 * Initializes the error manager with the default handlers of this port.
 *
 * @param[out] err    Pointer to the error manager to initialize.
 *
 * @return Pointer to the initialized error manager (same as err).
 **********************************************************************************************************************/
struct jpeg_error_mgr * jpeg_std_error (struct jpeg_error_mgr * err)
{
    memset(err, 0, sizeof(struct jpeg_error_mgr));

    err->error_exit      = error_exit;
    err->emit_message    = emit_message;
    err->output_message  = output_message;
    err->format_message  = format_message;
    err->reset_error_mgr = reset_error_mgr;

    /* Initialize message table pointers */
    err->jpeg_message_table = NULL;
    err->last_jpeg_message  = 0;

    return err;
}
