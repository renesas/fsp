/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_rsip_primitive.h"
#include "r_rsip_reg.h"
#include "r_rsip_util.h"
#include "r_rsip_sub_func.h"

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

RSIP_PRV_PRIMITIVE_FUNC

void r_rsip_func450 (const uint32_t ARG1[])
{
    r_rsip_func_sub006(0x0000377cU, 0x38000ca5U, 0x00260000U);

    static const uint32_t Param_func450_func100_001[] =
    {
        BSWAP_32BIG_C(0x78d60962U), BSWAP_32BIG_C(0x804e0cf5U), BSWAP_32BIG_C(0x2a2041e2U), BSWAP_32BIG_C(0x11019429U),
    };
    r_rsip_func100(Param_func450_func100_001);
    WR1_PROG(REG_143CH, 0x00400000U);

    if (CHCK_STS(REG_143CH, 22, 1))
    {
        WR1_PROG(REG_1404H, 0x10000000U);
        WR1_PROG(REG_1444H, 0x000003c2U);
        WR1_PROG(REG_1A24H, 0x08000105U);
        WAIT_STS(REG_1444H, 31, 1);
        WR4_ADDR(REG_1420H, &ARG1[0]);
        r_rsip_func_sub001(0x00c20011U);

        static const uint32_t Param_func450_func101_001[] =
        {
            BSWAP_32BIG_C(0x14a84ab1U), BSWAP_32BIG_C(0x09ef45ceU), BSWAP_32BIG_C(0x758c5182U), BSWAP_32BIG_C(
                0xe30ac433U),
        };
        r_rsip_func101(Param_func450_func101_001);
    }
    else
    {
        WR1_PROG(REG_1600H, 0x0000b420U);
        WR1_PROG(REG_1600H, 0x0199e556U);

        r_rsip_func_sub003(0x000000a7U, 0x80010380U, 0x0000f450U);

        WR1_PROG(REG_1404H, 0x10000000U);
        static const uint32_t Param_func450_func101_002[] =
        {
            BSWAP_32BIG_C(0x5e035f57U), BSWAP_32BIG_C(0x93893618U), BSWAP_32BIG_C(0x302b5d1cU), BSWAP_32BIG_C(
                0xeb6aab58U),
        };
        r_rsip_func101(Param_func450_func101_002);
        r_rsip_func440(ARG1);

        static const uint32_t Param_func450_func101_003[] =
        {
            BSWAP_32BIG_C(0xd364af4fU), BSWAP_32BIG_C(0x0977482aU), BSWAP_32BIG_C(0x8ec78fe8U), BSWAP_32BIG_C(
                0xbf1fd054U),
        };
        r_rsip_func101(Param_func450_func101_003);
    }

    WR1_PROG(REG_1600H, 0x0000379bU);

    r_rsip_func_sub014(0x00007c1cU, 0x00602000U);
}
