/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "hw_sce_ra_private.h"

fsp_err_t HW_SCE_ShakeGenerateMessageDigestSuspendSub (uint32_t OutData_State[])
{
    uint32_t iLoop = 0U;

    for (iLoop = 0U; iLoop < 50; iLoop++)
    {
        RD1_ADDR(REG_243CH, &OutData_State[iLoop]);
    }

    WR1_PROG(REG_1458H, 0x00000000U);

    RD1_ADDR(REG_2414H, &OutData_State[50]);
    RD1_ADDR(REG_2410H, &OutData_State[51]);

    RD1_ADDR(REG_241CH, &OutData_State[52]);
    RD1_ADDR(REG_2418H, &OutData_State[53]);

    HW_SCE_p_func102(0xd907878aU, 0x8b44b2aeU, 0x27a950ccU, 0x58ba8407U);
    WR1_PROG(REG_14BCH, 0x00000040U);
    WAIT_STS(REG_142CH, 12, 0);

    return FSP_SUCCESS;
}
