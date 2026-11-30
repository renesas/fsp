/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/
BSP_WEAK_REFERENCE void _exit(int status);
BSP_WEAK_REFERENCE int  _kill(int pid, int sig);
BSP_WEAK_REFERENCE int  _getpid(void);

/*******************************************************************************************************************//**
 * Stub function for _exit()
 **********************************************************************************************************************/
BSP_WEAK_REFERENCE void _exit (int status)
{
    (void) status;                     // Cast to void to avoid compile warning

    /* _exit() is not expected to execute in this firmware: main() never returns to a C-library
     * exit sequence (Reset_Handler traps a returning main() in an infinite loop), and FSP
     * assertions do not call abort() with the current BSP_CFG_ASSERT setting. This stub exists
     * only to satisfy the linker (pulled in transitively via longjmp()'s ARM EABI unwind metadata).
     * An infinite loop is added as a safety net in case that assumption ever changes. */
    while (1)
    {
        ;
    }
}

/*******************************************************************************************************************//**
 * Stub function for _kill()
 **********************************************************************************************************************/
BSP_WEAK_REFERENCE int _kill (int pid, int sig)
{
    (void) pid;                        // Cast to void to avoid compile warning
    (void) sig;                        // Cast to void to avoid compile warning

    return 0;
}

/*******************************************************************************************************************//**
 * Stub function for _getpid()
 **********************************************************************************************************************/
BSP_WEAK_REFERENCE int _getpid (void)
{
    return 0;
}
