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

void r_rsip_func441 (const uint32_t ARG1[])
{
    r_rsip_func_sub010(0x000000c7U, 0x800100e0U);
    WR1_PROG(REG_1420H, ARG1[0]);
    WR1_PROG(REG_1458H, 0x00000000U);

    r_rsip_func_sub003(0x000000a7U, 0x800103a0U, 0x0000f441U);

    static const uint32_t Param_func441_func101_001[] =
    {
        BSWAP_32BIG_C(0xecb877ffU), BSWAP_32BIG_C(0x8b8e8c0cU), BSWAP_32BIG_C(0xac9233adU), BSWAP_32BIG_C(0x67b36705U),
    };
    r_rsip_func101(Param_func441_func101_001);
    r_rsip_func043();

    WR1_PROG(REG_1600H, 0x000034e1U);

    r_rsip_func_sub003(0x000000a7U, 0x800103a0U, 0x0000f441U);

    static const uint32_t Param_func441_func101_002[] =
    {
        BSWAP_32BIG_C(0x509ecb24U), BSWAP_32BIG_C(0x854e4eb3U), BSWAP_32BIG_C(0x970fb191U), BSWAP_32BIG_C(0x04fae516U),
    };
    r_rsip_func101(Param_func441_func101_002);
    r_rsip_func044();

    r_rsip_func_sub008(0x000007c2U, 0x40000100U, 0xf7009d07U);
    WR4_ADDR(REG_1420H, &ARG1[1]);
    WAIT_STS(REG_1444H, 31, 1);
    WR4_ADDR(REG_1420H, &ARG1[5]);

    r_rsip_func_sub001(0x00c20021U);

    r_rsip_func_sub008(0x000003c2U, 0x40000000U, 0x07008d05U);
    WR4_ADDR(REG_1420H, &ARG1[9]);

    WR1_PROG(REG_1A24H, 0x9c100005U);
    r_rsip_func_sub001(0x00820011U);

    r_rsip_func_sub014(0x00007c1cU, 0x00602000U);
}
