/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "hw_sce_ra_private.h"

fsp_err_t HW_SCE_ShakeGenerateMessageDigestInitSub (const uint32_t InData_HashType[],
                                                    const uint32_t InData_MsgLen[],
                                                    const uint32_t InData_MsgDigestLen[])
{
    if (RD1_MASK(REG_14BCH, 0x0000001fU) != 0)
    {
        return FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT;
    }

    WR1_PROG(REG_1B00H, 0x00490001U);
    WR1_PROG(REG_144CH, 0x00000000U);

    WR1_PROG(REG_2400H, 0x00000001U);

    WR1_PROG(REG_1444H, 0x000000c7U);
    WR1_PROG(REG_1608H, 0x80010000U);
    WAIT_STS(REG_1444H, 31, 1);
    WR1_PROG(REG_1420H, InData_HashType[0]);
    WR1_PROG(REG_1458H, 0x00000000U);

    WR1_PROG(REG_1600H, 0x08000c00U);
    WR1_PROG(REG_1608H, 0x00000080U);
    WR1_PROG(REG_143CH, 0x00260000U);

    HW_SCE_p_func100(0x64c7f6aeU, 0xd85c7899U, 0xb4c4a440U, 0xc3af1873U);
    WR1_PROG(REG_143CH, 0x00400000U);

    if (CHCK_STS(REG_143CH, 22, 1))
    {
        WR1_PROG(REG_2404H, 0x00000051U);

        WR1_PROG(REG_1600H, 0x0000b420U);
        WR1_PROG(REG_1600H, 0x0000002aU);

        HW_SCE_p_func101(0x291df1d9U, 0x4f002df1U, 0x71f7ff68U, 0x1374f607U);
    }
    else
    {
        WR1_PROG(REG_2404H, 0x00000071U);

        WR1_PROG(REG_1600H, 0x0000b420U);
        WR1_PROG(REG_1600H, 0x00000022U);

        HW_SCE_p_func101(0xcc871c4dU, 0x43c087f1U, 0xc9c5c519U, 0x48a5baa6U);
    }

    if ((InData_MsgLen[0] == 0) && (InData_MsgLen[1] == 0))
    {
        WR1_PROG(REG_240CH, 0x00000100U);

        HW_SCE_p_func101(0x2c6aab8bU, 0x71c4da95U, 0x3d0a5134U, 0xd5053a8bU);
    }
    else
    {
        WR1_PROG(REG_1444H, 0x00000040U);
        WR1_PROG(REG_2414H, InData_MsgLen[0]);
        WR1_PROG(REG_1444H, 0x00000040U);
        WR1_PROG(REG_2410H, InData_MsgLen[1]);

        HW_SCE_p_func101(0xdc7c1081U, 0x7eac32acU, 0xcb4ced5aU, 0x5bd05a99U);
    }

    HW_SCE_p_func100(0xcf456121U, 0x7bf3cd97U, 0x66be3a6dU, 0x29a12c2eU);
    WR1_PROG(REG_1444H, 0x00000040U);
    WR1_PROG(REG_241CH, InData_MsgDigestLen[0]);
    WR1_PROG(REG_1444H, 0x00000040U);
    WR1_PROG(REG_2418H, InData_MsgDigestLen[1]);

    WR1_PROG(REG_1608H, 0x81010020U);
    WR1_PROG(REG_1408H, 0x00005006U);
    WAIT_STS(REG_1408H, 30, 1);
    RD1_ADDR(REG_1420H, &S_RAM[0]);
    S_RAM[0] = change_endian_long(S_RAM[0]);

    return FSP_SUCCESS;
}
