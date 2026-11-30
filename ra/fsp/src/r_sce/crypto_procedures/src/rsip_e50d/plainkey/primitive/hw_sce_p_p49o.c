/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "hw_sce_ra_private.h"

fsp_err_t HW_SCE_ShakeGenerateMessageDigestOutputUpdateSub (uint32_t OutData_MsgDigest[], uint32_t MAX_CNT)
{
    uint32_t iLoop = 0U;

    for (iLoop = 0U; iLoop < MAX_CNT; iLoop++)
    {
        RD1_ADDR(REG_1420H, &OutData_MsgDigest[iLoop]);
    }

    WR1_PROG(REG_1458H, 0x00000000U);

    return FSP_SUCCESS;
}
