/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "hw_sce_ra_private.h"

fsp_err_t HW_SCE_GenerateRandomKeyIndexSub (const uint32_t InData_Cmd[], uint32_t OutData_KeyIndex[])
{
    uint32_t iLoop = 0U;

    if (RD1_MASK(REG_14BCH, 0x0000001fU) != 0)
    {
        return FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT;
    }

    WR1_PROG(REG_1B00H, 0x00550001U);
    WR1_PROG(REG_144CH, 0x00000000U);

    HW_SCE_p_func049_r1(InData_Cmd);

    WR1_PROG(REG_1600H, 0x3420a880U);
    WR1_PROG(REG_1600H, 0x0000002cU);
    WR1_PROG(REG_1608H, 0x00000080U);
    WR1_PROG(REG_143CH, 0x00260000U);

    WR1_PROG(REG_1600H, 0x3420a880U);
    WR1_PROG(REG_1600H, 0x00000031U);
    WR1_PROG(REG_1608H, 0x00000080U);
    WR1_PROG(REG_143CH, 0x00A60000U);

    HW_SCE_p_func100(0xa052bae6U, 0xc7db1be7U, 0x4c646943U, 0x3883aa76U);
    WR1_PROG(REG_143CH, 0x00400000U);

    if (CHCK_STS(REG_143CH, 22, 1))
    {
        HW_SCE_p_func102(0x0c6bdb3aU, 0x5b465d92U, 0x2724a54bU, 0x53d1550bU);
        WR1_PROG(REG_14BCH, 0x00000040U);
        WAIT_STS(REG_142CH, 12, 0);

        return FSP_ERR_CRYPTO_SCE_FAIL;
    }
    else
    {
        HW_SCE_p_func100(0x7b36ba3aU, 0x6a4ae7cbU, 0x9f9f965fU, 0xa1a62362U);
        WR1_PROG(REG_1600H, 0x00000842U);

        WR1_PROG(REG_1600H, 0x38008880U);
        WR1_PROG(REG_1600H, 0x0000002cU);
        WR1_PROG(REG_1600H, 0x1000b420U);
        WR1_PROG(REG_1600H, 0x00000004U);
        WR1_PROG(REG_1600H, 0x1000d040U);

        WR1_PROG(REG_1600H, 0x38008880U);
        WR1_PROG(REG_1600H, 0x0000002dU);
        WR1_PROG(REG_1600H, 0x1000b420U);
        WR1_PROG(REG_1600H, 0x00000008U);

        WR1_PROG(REG_1600H, 0x38008880U);
        WR1_PROG(REG_1600H, 0x0000002eU);
        WR1_PROG(REG_1600H, 0x1000b420U);
        WR1_PROG(REG_1600H, 0x0000000cU);

        WR1_PROG(REG_1600H, 0x38008880U);
        WR1_PROG(REG_1600H, 0x0000002fU);
        WR1_PROG(REG_1600H, 0x1000b420U);
        WR1_PROG(REG_1600H, 0x00000010U);

        WR1_PROG(REG_1600H, 0x38008880U);
        WR1_PROG(REG_1600H, 0x00000030U);
        WR1_PROG(REG_1600H, 0x1000b420U);
        WR1_PROG(REG_1600H, 0x00000008U);

        HW_SCE_p_func103();
        WR1_PROG(REG_1444H, 0x000000a2U);
        WR1_PROG(REG_1A24H, 0x0c200104U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, change_endian_long(0x00000000U));

        WR1_PROG(REG_1608H, 0x80010000U);
        WR1_PROG(REG_1400H, 0x03420005U);
        WAIT_STS(REG_1404H, 30, 0);
        WR1_PROG(REG_143CH, 0x00001800U);
        WR1_PROG(REG_1400H, 0x0002000dU);
        WAIT_STS(REG_1404H, 30, 0);
        WR1_PROG(REG_143CH, 0x00001800U);

        WR1_PROG(REG_1600H, 0x000034e0U);

        WR1_PROG(REG_1444H, 0x000000a7U);
        WR1_PROG(REG_1608H, 0x800103a0U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, change_endian_long(0x00000055U));
        WR1_PROG(REG_1458H, 0x00000000U);

        HW_SCE_p_func101(0xf491d7b6U, 0x2a3de1a8U, 0x95e18e16U, 0x710279d9U);
        HW_SCE_p_func043_r1();

        WR1_PROG(REG_1600H, 0x000034e4U);

        WR1_PROG(REG_1444H, 0x000000a7U);
        WR1_PROG(REG_1608H, 0x800103a0U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, change_endian_long(0x00000055U));
        WR1_PROG(REG_1458H, 0x00000000U);

        HW_SCE_p_func101(0x5e8911f1U, 0x06b2c91bU, 0x48e5be62U, 0x983ec0fdU);
        HW_SCE_p_func044_r1();

        HW_SCE_p_func100(0x4a399817U, 0xd6e1a77aU, 0x75fe3645U, 0xc22b95acU);
        WR1_PROG(REG_1444H, 0x000001a2U);
        WR1_PROG(REG_1A24H, 0x08000044U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, change_endian_long(0x00000000U));

        WR1_PROG(REG_1A24H, 0x08000054U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, change_endian_long(0x00000000U));

        WR1_PROG(REG_1608H, 0x81010020U);
        WR1_PROG(REG_1408H, 0x00005006U);
        WAIT_STS(REG_1408H, 30, 1);
        RD1_ADDR(REG_1420H, &S_RAM[0]);
        S_RAM[0] = change_endian_long(S_RAM[0]);

        for (iLoop = 0U; iLoop < S_RAM[0]; )
        {
            HW_SCE_p_func100(0x83e65edbU, 0x818c60dcU, 0x9e8ed347U, 0x0711392dU);
            HW_SCE_p_func103();
            HW_SCE_p_func100(0x0edffc65U, 0x02a814b9U, 0xf7dba637U, 0x831edc4fU);
            WR1_PROG(REG_1444H, 0x000000a2U);
            WR1_PROG(REG_1A24H, 0x0c200104U);
            WAIT_STS(REG_1444H, 31, 1);
            WR1_PROG(REG_1420H, change_endian_long(0x00000000U));

            WR1_PROG(REG_1A2CH, 0x40000000U);
            WR1_PROG(REG_1A24H, 0xe7008d45U);
            WR1_PROG(REG_1400H, 0x00820011U);
            WAIT_STS(REG_1404H, 30, 0);
            WR1_PROG(REG_143CH, 0x00001800U);

            WR1_PROG(REG_1408H, 0x00002012U);
            WAIT_STS(REG_1408H, 30, 1);
            RD4_ADDR(REG_1420H, &OutData_KeyIndex[1 + iLoop]);

            WR1_PROG(REG_1600H, 0x0000a820U);
            WR1_PROG(REG_1600H, 0x00000004U);

            HW_SCE_p_func101(0x93dd1a01U, 0x5a1f3caeU, 0xaa1008a4U, 0x604fb4a4U);
            iLoop = iLoop + 4U;
        }

        WR1_PROG(REG_1458H, 0x00000000U);
        WR1_PROG(REG_1600H, 0x00007c01U);
        WR1_PROG(REG_143CH, 0x00602000U);
        WR1_PROG(REG_1458H, 0x00000000U);

        WR1_PROG(REG_1600H, 0x38008840U);
        WR1_PROG(REG_1600H, 0x00000001U);
        WR1_PROG(REG_1608H, 0x00000080U);
        WR1_PROG(REG_143CH, 0x00260000U);

        HW_SCE_p_func100(0xa21b5b02U, 0x414bcaa9U, 0x6c6650a4U, 0x967da91cU);
        WR1_PROG(REG_143CH, 0x00400000U);

        if (CHCK_STS(REG_143CH, 22, 1))
        {
            HW_SCE_p_func100(0xcb71101eU, 0xad03dc00U, 0x4654e3c4U, 0xdbdcca74U);
            HW_SCE_p_func103();
            HW_SCE_p_func100(0x0f224ed7U, 0xed81708dU, 0x1b2248fbU, 0x1d8921beU);
            WR1_PROG(REG_1444H, 0x000000a2U);
            WR1_PROG(REG_1A24H, 0x0c200104U);
            WAIT_STS(REG_1444H, 31, 1);
            WR1_PROG(REG_1420H, change_endian_long(0x00000000U));

            WR1_PROG(REG_1A2CH, 0x40000000U);
            WR1_PROG(REG_1A24H, 0xe7008d45U);
            WR1_PROG(REG_1400H, 0x0082000dU);
            WAIT_STS(REG_1404H, 30, 0);
            WR1_PROG(REG_143CH, 0x00001800U);
            WR1_PROG(REG_1400H, 0x00020005U);
            WAIT_STS(REG_1404H, 30, 0);
            WR1_PROG(REG_143CH, 0x00001800U);
            WR1_PROG(REG_1400H, 0x00800005U);
            WAIT_STS(REG_1404H, 30, 0);
            WR1_PROG(REG_143CH, 0x00001800U);

            WR1_PROG(REG_1408H, 0x00002012U);
            WAIT_STS(REG_1408H, 30, 1);
            RD4_ADDR(REG_1420H, &OutData_KeyIndex[1 + iLoop]);

            iLoop = iLoop + 4;

            HW_SCE_p_func101(0x9237bdb2U, 0xb95d0abfU, 0x6358a398U, 0x399045d8U);
        }

        HW_SCE_p_func100(0x502c5940U, 0x7006ba45U, 0x8f508758U, 0x4f4df014U);
        WR1_PROG(REG_1444H, 0x000000a2U);
        WR1_PROG(REG_1A24H, 0x0c000104U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, change_endian_long(0x00000000U));

        WR1_PROG(REG_1A2CH, 0x40000000U);
        WR1_PROG(REG_1A24H, 0x09108105U);
        WR1_PROG(REG_1400H, 0x00820011U);
        WAIT_STS(REG_1404H, 30, 0);
        WR1_PROG(REG_143CH, 0x00001800U);

        WR1_PROG(REG_1408H, 0x00002012U);
        WAIT_STS(REG_1408H, 30, 1);
        RD4_ADDR(REG_1420H, &OutData_KeyIndex[1 + iLoop]);

        HW_SCE_p_func100(0xa869bd80U, 0xbb066b4dU, 0xdd378986U, 0x3463d08aU);
        WR1_PROG(REG_1608H, 0x81010000U);
        WR1_PROG(REG_1408H, 0x00005006U);
        WAIT_STS(REG_1408H, 30, 1);
        RD1_ADDR(REG_1420H, &OutData_KeyIndex[0]);

        HW_SCE_p_func102(0x8f6c9c21U, 0x832aa6e4U, 0x69950830U, 0x68fe1757U);
        WR1_PROG(REG_14BCH, 0x00000040U);
        WAIT_STS(REG_142CH, 12, 0);

        return FSP_SUCCESS;
    }
}
