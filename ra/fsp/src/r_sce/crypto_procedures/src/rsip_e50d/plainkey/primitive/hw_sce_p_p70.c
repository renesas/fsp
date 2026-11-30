/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "hw_sce_ra_private.h"

fsp_err_t HW_SCE_OemKeyIndexValidationSub (const uint32_t InData_Cmd[], const uint32_t InData_KeyIndex[])
{
    uint32_t iLoop = 0U;

    if (RD1_MASK(REG_14BCH, 0x0000001fU) != 0)
    {
        return FSP_ERR_CRYPTO_SCE_RESOURCE_CONFLICT;
    }

    WR1_PROG(REG_1B00H, 0x00700001U);
    WR1_PROG(REG_144CH, 0x00000000U);

    HW_SCE_p_func049_r1(InData_Cmd);

    WR1_PROG(REG_1600H, 0x0000094aU);

    WR1_PROG(REG_1600H, 0x000037e4U);

    WR1_PROG(REG_1600H, 0x3020a880U);
    WR1_PROG(REG_1600H, 0x00000020U);
    WR1_PROG(REG_1600H, 0x00070020U);
    WR1_PROG(REG_1600H, 0x0000b540U);
    WR1_PROG(REG_1600H, 0xAEAAABE0U);
    WR1_PROG(REG_1600H, 0x00000080U);
    WR1_PROG(REG_1600H, 0x3020a880U);
    WR1_PROG(REG_1600H, 0x00000040U);
    WR1_PROG(REG_1600H, 0x00070020U);
    WR1_PROG(REG_1600H, 0x3020a880U);
    WR1_PROG(REG_1600H, 0x00000020U);
    WR1_PROG(REG_1600H, 0x00060020U);
    WR1_PROG(REG_1600H, 0x0000b540U);
    WR1_PROG(REG_1600H, 0x0001FFAAU);
    WR1_PROG(REG_1600H, 0x00000080U);
    WR1_PROG(REG_1600H, 0x00000080U);

    WR1_PROG(REG_1600H, 0x00008c80U);
    WR1_PROG(REG_1600H, 0x0000001fU);

    HW_SCE_p_func056();

    HW_SCE_p_func100(0x7347ef7fU, 0x730da56dU, 0xd080e5d4U, 0xc7f3af1eU);
    WR1_PROG(REG_143CH, 0x00400000U);

    if (CHCK_STS(REG_143CH, 22, 1))
    {
        HW_SCE_p_func102(0x39fafa7bU, 0x7ee10871U, 0x30d14fc7U, 0x8d9e40a8U);
        WR1_PROG(REG_14BCH, 0x00000040U);
        WAIT_STS(REG_142CH, 12, 0);

        return FSP_ERR_CRYPTO_SCE_FAIL;
    }
    else
    {
        WR1_PROG(REG_1600H, 0x0000349fU);

        WR1_PROG(REG_1444H, 0x000000c7U);
        WR1_PROG(REG_1608H, 0x800100e0U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, InData_KeyIndex[0]);
        WR1_PROG(REG_1458H, 0x00000000U);

        WR1_PROG(REG_1444H, 0x000000a7U);
        WR1_PROG(REG_1608H, 0x800103a0U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, change_endian_long(0x00000070U));
        WR1_PROG(REG_1458H, 0x00000000U);

        HW_SCE_p_func101(0xdfa5accbU, 0x6bdcca90U, 0x9428672bU, 0xb0e7115aU);
        HW_SCE_p_func043_r1();

        WR1_PROG(REG_1600H, 0x000034e4U);

        WR1_PROG(REG_1444H, 0x000000a7U);
        WR1_PROG(REG_1608H, 0x800103a0U);
        WAIT_STS(REG_1444H, 31, 1);
        WR1_PROG(REG_1420H, change_endian_long(0x00000070U));
        WR1_PROG(REG_1458H, 0x00000000U);

        HW_SCE_p_func101(0xbfd726f2U, 0x5398bd75U, 0x701cf153U, 0x01e73d80U);
        HW_SCE_p_func044_r1();

        WR1_PROG(REG_1444H, 0x00020062U);
        WR1_PROG(REG_1A2CH, 0x40000000U);
        WR1_PROG(REG_1A24H, 0xf7009c06U);

        for (iLoop = 0U; iLoop < (KEY_INDEX_SIZE - 5); )
        {
            WAIT_STS(REG_1444H, 31, 1);
            WR4_ADDR(REG_1420H, &InData_KeyIndex[1 + iLoop]);
            iLoop = iLoop + 4U;
        }

        WR1_PROG(REG_1458H, 0x00000000U);

        HW_SCE_p_func209();

        WR1_PROG(REG_1444H, 0x000003c2U);
        WR1_PROG(REG_1A2CH, 0x40000000U);
        WR1_PROG(REG_1A24H, 0x07008d05U);
        WAIT_STS(REG_1444H, 31, 1);
        WR4_ADDR(REG_1420H, &InData_KeyIndex[1 + iLoop]);

        WR1_PROG(REG_1A24H, 0x9c100005U);
        WR1_PROG(REG_1400H, 0x00820011U);
        WAIT_STS(REG_1404H, 30, 0);
        WR1_PROG(REG_143CH, 0x00001800U);

        HW_SCE_p_func100(0x0f9d6073U, 0x0cc847bdU, 0xbffb28b1U, 0xe5697b10U);
        WR1_PROG(REG_143CH, 0x00400000U);

        if (CHCK_STS(REG_143CH, 22, 1))
        {
            HW_SCE_p_func102(0x0f4daec5U, 0xaa889d18U, 0x9ded2635U, 0xd454fcd9U);
            WR1_PROG(REG_14BCH, 0x00000040U);
            WAIT_STS(REG_142CH, 12, 0);

            return FSP_ERR_CRYPTO_SCE_KEY_SET_FAIL;
        }
        else
        {
            HW_SCE_p_func102(0x6e614cf1U, 0x7f37317fU, 0xa160654eU, 0xe8a9bf4aU);
            WR1_PROG(REG_14BCH, 0x00000040U);
            WAIT_STS(REG_142CH, 12, 0);

            return FSP_SUCCESS;
        }
    }
}
