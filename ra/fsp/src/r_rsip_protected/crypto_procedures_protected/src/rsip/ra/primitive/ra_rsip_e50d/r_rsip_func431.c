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

void r_rsip_func431 (void)
{
    r_rsip_func_sub020(0x000000a1U, 0x0c000104U);
    WR1_PROG(REG_1420H, bswap_32big(0x00000000U));
    WR1_PROG(REG_1608H, 0x80040080U);
    r_rsip_func_sub001(0x03410011U);

    r_rsip_func_sub020(0x000000a1U, 0x08000024U);
    WR1_PROG(REG_1420H, bswap_32big(0x00000000U));

    r_rsip_func_sub020(0x000000a1U, 0x0a008004U);
    WR1_PROG(REG_1420H, bswap_32big(0x00000000U));
}
