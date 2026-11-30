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

void r_rsip_func436 (const uint32_t ARG1[])
{
    r_rsip_func_sub019(0x000001c1U, 0x00018000U, 0x0a008005U);
    WR2_ADDR(REG_1420H, &ARG1[0]);

    WR1_PROG(REG_1608H, 0x81020100U);
    r_rsip_func_sub001(0x00490009U);

    WR1_PROG(REG_1824H, 0x08000045U);
    WR1_PROG(REG_1608H, 0x81040080U);
    r_rsip_func_sub001(0x00490011U);
}
