/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "hw_sce_ra_private.h"

fsp_err_t HW_SCE_ShakeGenerateMessageDigestFinalSub (void)
{
    WR1_PROG(REG_1408H, 0x00000000U);

    HW_SCE_p_func102(0xc4340cc6U, 0xab16e97aU, 0x6f1023faU, 0x64bedd9bU);
    WR1_PROG(REG_14BCH, 0x00000040U);
    WAIT_STS(REG_142CH, 12, 0);

    return FSP_SUCCESS;
}
