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

rsip_ret_t r_rsip_pda (const uint32_t InData_KeyIndex[],
                       const uint32_t InData_IVType[],
                       const uint32_t InData_IV[],
                       const uint32_t InData_DataA[],
                       const uint32_t InData_DataALen[],
                       const uint32_t InData_EncAPDU[],
                       const uint32_t InData_EncAPDULen[],
                       const uint32_t InData_DataT[],
                       const uint32_t InData_DataTLen[],
                       uint32_t       OutData_Data1[],
                       uint32_t       OutData_KeyIndex[],
                       uint32_t       OutData_Data2[],
                       uint32_t       MAX_CNT)
{
    uint32_t iLoop = 0U;

    if (RD1_MASK(REG_14BCH, 0x0000001fU) != 0)
    {
        return RSIP_RET_RESOURCE_CONFLICT;
    }

    WR1_PROG(REG_1B00H, 0x00da0001U);
    WR1_PROG(REG_144CH, 0x00000000U);

    WR1_PROG(REG_1600H, 0x0000b420U);
    WR1_PROG(REG_1600H, 0x00000005U);

    r_rsip_func_sub003(0x000000a7U, 0x80010380U, 0x000000daU);

    WR1_PROG(REG_1404H, 0x10000000U);
    static const uint32_t Param_pda_func101_001[] =
    {
        BSWAP_32BIG_C(0x38ebc2cbU), BSWAP_32BIG_C(0x6d548e23U), BSWAP_32BIG_C(0x59fd3fd2U), BSWAP_32BIG_C(0x3e1737a7U),
    };
    r_rsip_func101(Param_pda_func101_001);
    r_rsip_func440(InData_KeyIndex);

    static const uint32_t Param_pda_func100_001[] =
    {
        BSWAP_32BIG_C(0x193e8686U), BSWAP_32BIG_C(0x03ddad3eU), BSWAP_32BIG_C(0xf1f524c9U), BSWAP_32BIG_C(0x20f6050fU),
    };
    r_rsip_func100(Param_pda_func100_001);
    WR1_PROG(REG_143CH, 0x00400000U);

    if (CHCK_STS(REG_143CH, 22, 1))
    {
        static const uint32_t Param_pda_func102_001[] =
        {
            BSWAP_32BIG_C(0x8bb5eb76U), BSWAP_32BIG_C(0x9fd538b4U), BSWAP_32BIG_C(0x9c6527ccU), BSWAP_32BIG_C(
                0x0e1cbc7cU),
        };
        r_rsip_func102(Param_pda_func102_001);
        WR1_PROG(REG_14BCH, 0x00000040U);
        WAIT_STS(REG_142CH, 12, 0);

        return RSIP_RET_KEY_FAIL;
    }
    else
    {
        static const uint32_t Param_pda_func100_002[] =
        {
            BSWAP_32BIG_C(0xfdbd3e8eU), BSWAP_32BIG_C(0x6ef1e04eU), BSWAP_32BIG_C(0x57827842U), BSWAP_32BIG_C(
                0xff63aa49U),
        };
        r_rsip_func100(Param_pda_func100_002);
        WR1_PROG(REG_1404H, 0x10000000U);
        WR1_PROG(REG_1824H, 0x08000085U);
        r_rsip_func_sub001(0x00430011U);

        r_rsip_func_sub010(0x000000c7U, 0x800100a0U);
        WR1_PROG(REG_1420H, InData_IVType[0]);
        WR1_PROG(REG_1458H, 0x00000000U);

        r_rsip_func_sub003(0x000000a7U, 0x80010380U, 0x000000daU);

        static const uint32_t Param_pda_func101_002[] =
        {
            BSWAP_32BIG_C(0xd5d1aedaU), BSWAP_32BIG_C(0xb0d6fe71U), BSWAP_32BIG_C(0x328107ceU), BSWAP_32BIG_C(
                0x38d30831U),
        };
        r_rsip_func101(Param_pda_func101_002);
        r_rsip_func450(InData_IV);

        static const uint32_t Param_pda_func100_003[] =
        {
            BSWAP_32BIG_C(0x98b6de6eU), BSWAP_32BIG_C(0x93d7d42cU), BSWAP_32BIG_C(0x0d13b675U), BSWAP_32BIG_C(
                0xa5dff7b1U),
        };
        r_rsip_func100(Param_pda_func100_003);
        WR1_PROG(REG_143CH, 0x00400000U);

        if (CHCK_STS(REG_143CH, 22, 1))
        {
            static const uint32_t Param_pda_func102_002[] =
            {
                BSWAP_32BIG_C(0x3f632f8cU), BSWAP_32BIG_C(0x6e9bdc36U), BSWAP_32BIG_C(0xa22c7662U), BSWAP_32BIG_C(
                    0x93964ac2U),
            };
            r_rsip_func102(Param_pda_func102_002);
            WR1_PROG(REG_14BCH, 0x00000040U);
            WAIT_STS(REG_142CH, 12, 0);

            return RSIP_RET_FAIL;
        }
        else
        {
            WR1_PROG(REG_1404H, 0x10000000U);
            WR1_PROG(REG_1824H, 0x08000045U);
            r_rsip_func_sub001(0x00430011U);

            WR1_PROG(REG_182CH, 0x00070000U);
            r_rsip_func431();

            WR1_PROG(REG_1600H, 0x00003544U);
            WR1_PROG(REG_1600H, 0x00003565U);

            r_rsip_func_sub028(0x00020061U, 0x00018000U, 0x0a008006U);

            r_rsip_func221(InData_DataA, MAX_CNT);

            WR1_PROG(REG_182CH, 0x00000020U);
            r_rsip_func432();

            r_rsip_func_sub010(0x000000c7U, 0x80010060U);
            WR1_PROG(REG_1420H, InData_EncAPDULen[0]);
            WR1_PROG(REG_1458H, 0x00000000U);

            r_rsip_func_sub006(0x3420a860U, 0x00000002U, 0x00260000U);

            WR1_PROG(REG_1600H, 0x0000b420U);
            r_rsip_func_sub006(0x00000048U, 0x34202823U, 0x00260000U);

            static const uint32_t Param_pda_func100_004[] =
            {
                BSWAP_32BIG_C(0xb876e300U), BSWAP_32BIG_C(0x6e0185aeU), BSWAP_32BIG_C(0xc043dc9bU), BSWAP_32BIG_C(
                    0x987422dfU),
            };
            r_rsip_func100(Param_pda_func100_004);
            WR1_PROG(REG_143CH, 0x00400000U);

            if (CHCK_STS(REG_143CH, 22, 1))
            {
                static const uint32_t Param_pda_func102_003[] =
                {
                    BSWAP_32BIG_C(0x62d6fdf4U), BSWAP_32BIG_C(0x6c530d91U), BSWAP_32BIG_C(0x7126d33cU), BSWAP_32BIG_C(
                        0x0837c17cU),
                };
                r_rsip_func102(Param_pda_func102_003);
                WR1_PROG(REG_14BCH, 0x00000040U);
                WAIT_STS(REG_142CH, 12, 0);

                return RSIP_RET_FAIL;
            }
            else
            {
                static const uint32_t Param_pda_func100_005[] =
                {
                    BSWAP_32BIG_C(0x47016b3bU), BSWAP_32BIG_C(0xac86e55aU), BSWAP_32BIG_C(0x12d29e8fU), BSWAP_32BIG_C(
                        0xe4254ed9U),
                };
                r_rsip_func100(Param_pda_func100_005);

                r_rsip_func_sub025(0x000034a3U, 0x000468a5U, 0x00000884U);

                r_rsip_func_sub016(0x810100a0U, 0x00005006U);
                RD1_ADDR(REG_1420H, &S_RAM[0]);
                S_RAM[0] = bswap_32big(S_RAM[0]);

                WR1_PROG(REG_1404H, 0x10000000U);

                for (iLoop = 0U; iLoop < S_RAM[0]; iLoop++)
                {
                    r_rsip_func_sub019(0x000003c1U, 0x00018020U, 0x07008d05U);
                    WR4_ADDR(REG_1420H, &InData_EncAPDU[iLoop * 4]);
                    r_rsip_func_sub001(0x00c10011U);

                    WR1_PROG(REG_1600H, 0x00002c80U);

                    static const uint32_t Param_pda_func101_003[] =
                    {
                        BSWAP_32BIG_C(0xe3f0607dU), BSWAP_32BIG_C(0x771ead0aU), BSWAP_32BIG_C(0xdf059259U),
                        BSWAP_32BIG_C(0xe7457886U),
                    };
                    r_rsip_func101(Param_pda_func101_003);
                }

                WR1_PROG(REG_1458H, 0x00000000U);

                r_rsip_func_sub011(0x38000885U);

                WR1_PROG(REG_1600H, 0x00003403U);

                r_rsip_func_sub006(0x08008c00U, 0x0000000fU, 0x00A60000U);

                static const uint32_t Param_pda_func100_006[] =
                {
                    BSWAP_32BIG_C(0x96bbe174U), BSWAP_32BIG_C(0x5cfd8cf1U), BSWAP_32BIG_C(0x6ce79809U), BSWAP_32BIG_C(
                        0x3cdf105dU),
                };
                r_rsip_func100(Param_pda_func100_006);
                WR1_PROG(REG_143CH, 0x00400000U);

                if (CHCK_STS(REG_143CH, 22, 1))
                {
                    r_rsip_func_sub019(0x000003c1U, 0x00018020U, 0x07008d05U);
                    WR4_ADDR(REG_1420H, &InData_EncAPDU[iLoop * 4]);

                    WR1_PROG(REG_1600H, 0x00000821U);
                    WR1_PROG(REG_1608H, 0x80840001U);
                    r_rsip_func_sub001(0x03410011U);

                    r_rsip_func437();

                    WR1_PROG(REG_1600H, 0x00000821U);
                    WR1_PROG(REG_1608H, 0x81840001U);
                    r_rsip_func_sub001(0x00c90011U);

                    static const uint32_t Param_pda_func101_004[] =
                    {
                        BSWAP_32BIG_C(0xe7faf3f9U), BSWAP_32BIG_C(0x69f55a2dU), BSWAP_32BIG_C(0xba54ac07U),
                        BSWAP_32BIG_C(0x27c773f9U),
                    };
                    r_rsip_func101(Param_pda_func101_004);
                }

                r_rsip_func_sub010(0x000000c7U, 0x800100a0U);
                WR1_PROG(REG_1420H, InData_DataTLen[0]);
                WR1_PROG(REG_1458H, 0x00000000U);

                r_rsip_func_sub006(0x380088a0U, 0x00000000U, 0x00260000U);

                WR1_PROG(REG_1600H, 0x0000b420U);
                r_rsip_func_sub006(0x00000010U, 0x34202825U, 0x00260000U);

                static const uint32_t Param_pda_func100_007[] =
                {
                    BSWAP_32BIG_C(0xc95dc299U), BSWAP_32BIG_C(0x0185d0a3U), BSWAP_32BIG_C(0x4a29d9f9U), BSWAP_32BIG_C(
                        0xea571212U),
                };
                r_rsip_func100(Param_pda_func100_007);
                WR1_PROG(REG_143CH, 0x00400000U);

                if (CHCK_STS(REG_143CH, 22, 1))
                {
                    static const uint32_t Param_pda_func102_004[] =
                    {
                        BSWAP_32BIG_C(0xcadf9b6aU), BSWAP_32BIG_C(0xee28350eU), BSWAP_32BIG_C(0x493bf5b6U),
                        BSWAP_32BIG_C(0xd95b9a2dU),
                    };
                    r_rsip_func102(Param_pda_func102_004);
                    WR1_PROG(REG_14BCH, 0x00000040U);
                    WAIT_STS(REG_142CH, 12, 0);

                    return RSIP_RET_FAIL;
                }
                else
                {
                    r_rsip_func_sub024(0x00003405U, 0x00000908U, 0x00003523U, 0x00036d29U);

                    WR1_PROG(REG_1600H, 0x0000348aU);
                    WR1_PROG(REG_1600H, 0x000034abU);

                    r_rsip_func436(InData_DataALen);

                    WR1_PROG(REG_182CH, 0x00400000U);
                    r_rsip_func_sub020(0x000000a1U, 0x0c008104U);
                    WR1_PROG(REG_1420H, bswap_32big(0x00000000U));

                    WR1_PROG(REG_182CH, 0x00000020U);
                    WR1_PROG(REG_1824H, 0x07008d05U);
                    r_rsip_func_sub001(0x00410011U);

                    WR1_PROG(REG_1600H, 0x00000821U);
                    WR1_PROG(REG_1608H, 0x80840001U);
                    r_rsip_func_sub001(0x03410011U);

                    r_rsip_func437();

                    r_rsip_func_sub020(0x000003c1U, 0x08000055U);
                    WR4_ADDR(REG_1420H, &InData_DataT[0]);

                    WR1_PROG(REG_1824H, 0x9c100005U);
                    WR1_PROG(REG_1600H, 0x00000821U);
                    WR1_PROG(REG_1608H, 0x81840001U);
                    r_rsip_func_sub001(0x00490011U);

                    static const uint32_t Param_pda_func100_008[] =
                    {
                        BSWAP_32BIG_C(0xdadd8eb0U), BSWAP_32BIG_C(0x2e980741U), BSWAP_32BIG_C(0x3bd16fbeU),
                        BSWAP_32BIG_C(0x1ef323bbU),
                    };
                    r_rsip_func100(Param_pda_func100_008);
                    WR1_PROG(REG_143CH, 0x00400000U);

                    if (CHCK_STS(REG_143CH, 22, 1))
                    {
                        static const uint32_t Param_pda_func102_005[] =
                        {
                            BSWAP_32BIG_C(0xd1ed415dU), BSWAP_32BIG_C(0xdbfbea5eU), BSWAP_32BIG_C(0xcdbdd5daU),
                            BSWAP_32BIG_C(0xed7bf166U),
                        };
                        r_rsip_func102(Param_pda_func102_005);
                        WR1_PROG(REG_14BCH, 0x00000040U);
                        WAIT_STS(REG_142CH, 12, 0);

                        return RSIP_RET_AUTH_FAIL;
                    }
                    else
                    {
                        WR1_PROG(REG_1600H, 0x00003403U);

                        r_rsip_func_sub003(0x000000a7U, 0x800103a0U, 0x000000daU);

                        static const uint32_t Param_pda_func101_005[] =
                        {
                            BSWAP_32BIG_C(0x81838c82U), BSWAP_32BIG_C(0x2062856eU), BSWAP_32BIG_C(0x10230e18U),
                            BSWAP_32BIG_C(0x935688d4U),
                        };
                        r_rsip_func101(Param_pda_func101_005);
                        r_rsip_func429(OutData_Data1, OutData_KeyIndex, OutData_Data2);

                        r_rsip_func_sub006(0x38008820U, 0xbd3bcd93U, 0x00A60000U);

                        static const uint32_t Param_pda_func100_009[] =
                        {
                            BSWAP_32BIG_C(0xcb73b63fU), BSWAP_32BIG_C(0xc1803100U), BSWAP_32BIG_C(0x6d1d1f36U),
                            BSWAP_32BIG_C(0x0eaeebb2U),
                        };
                        r_rsip_func100(Param_pda_func100_009);
                        WR1_PROG(REG_143CH, 0x00400000U);

                        if (CHCK_STS(REG_143CH, 22, 1))
                        {
                            static const uint32_t Param_pda_func102_006[] =
                            {
                                BSWAP_32BIG_C(0x1ab60315U), BSWAP_32BIG_C(0xe2e8d999U), BSWAP_32BIG_C(0xcb542740U),
                                BSWAP_32BIG_C(0x6b56770fU),
                            };
                            r_rsip_func102(Param_pda_func102_006);
                            WR1_PROG(REG_14BCH, 0x00000040U);
                            WAIT_STS(REG_142CH, 12, 0);

                            return RSIP_RET_VERIFICATION_FAIL;
                        }
                        else
                        {
                            static const uint32_t Param_pda_func102_007[] =
                            {
                                BSWAP_32BIG_C(0x5915a8dbU), BSWAP_32BIG_C(0x775aba08U), BSWAP_32BIG_C(0x97686047U),
                                BSWAP_32BIG_C(0x6885fe1fU),
                            };
                            r_rsip_func102(Param_pda_func102_007);
                            WR1_PROG(REG_14BCH, 0x00000040U);
                            WAIT_STS(REG_142CH, 12, 0);

                            return RSIP_RET_PASS;
                        }
                    }
                }
            }
        }
    }
}
