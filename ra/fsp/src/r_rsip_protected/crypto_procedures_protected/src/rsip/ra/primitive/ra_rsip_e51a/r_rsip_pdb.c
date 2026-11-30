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

rsip_ret_t r_rsip_pdb (const uint32_t InData_KeyIndex[],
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

    WR1_PROG(REG_1B00H, 0x00db0001U);
    WR1_PROG(REG_144CH, 0x00000000U);

    WR1_PROG(REG_1600H, 0x0000b420U);
    WR1_PROG(REG_1600H, 0x00000007U);

    r_rsip_func_sub003(0x000000a7U, 0x80010380U, 0x000000dbU);

    WR1_PROG(REG_1404H, 0x10000000U);
    static const uint32_t Param_pdb_func101_001[] =
    {
        BSWAP_32BIG_C(0xaf165e50U), BSWAP_32BIG_C(0x80c4f697U), BSWAP_32BIG_C(0x85763372U), BSWAP_32BIG_C(0x319a9531U),
    };
    r_rsip_func101(Param_pdb_func101_001);
    r_rsip_func441(InData_KeyIndex);

    static const uint32_t Param_pdb_func100_001[] =
    {
        BSWAP_32BIG_C(0xcf7c64d1U), BSWAP_32BIG_C(0xaea2229fU), BSWAP_32BIG_C(0x57bb9bc7U), BSWAP_32BIG_C(0x98588d26U),
    };
    r_rsip_func100(Param_pdb_func100_001);
    WR1_PROG(REG_143CH, 0x00400000U);

    if (CHCK_STS(REG_143CH, 22, 1))
    {
        static const uint32_t Param_pdb_func102_001[] =
        {
            BSWAP_32BIG_C(0x5ba75338U), BSWAP_32BIG_C(0x5dd3e56aU), BSWAP_32BIG_C(0xcb0aeb6bU), BSWAP_32BIG_C(
                0xf704a0ecU),
        };
        r_rsip_func102(Param_pdb_func102_001);
        WR1_PROG(REG_14BCH, 0x00000040U);
        WAIT_STS(REG_142CH, 12, 0);

        return RSIP_RET_KEY_FAIL;
    }
    else
    {
        static const uint32_t Param_pdb_func100_002[] =
        {
            BSWAP_32BIG_C(0xd2ccc690U), BSWAP_32BIG_C(0x81c6d5a1U), BSWAP_32BIG_C(0x97cf95f7U), BSWAP_32BIG_C(
                0x34c96f50U),
        };
        r_rsip_func100(Param_pdb_func100_002);
        WR1_PROG(REG_1404H, 0x10000000U);
        WR1_PROG(REG_1824H, 0x08000085U);
        r_rsip_func_sub001(0x00430011U);

        static const uint32_t Param_pdb_func100_003[] =
        {
            BSWAP_32BIG_C(0x328b2975U), BSWAP_32BIG_C(0xd07e3486U), BSWAP_32BIG_C(0x4d63a20fU), BSWAP_32BIG_C(
                0x7c92a572U),
        };
        r_rsip_func100(Param_pdb_func100_003);
        WR1_PROG(REG_1824H, 0x08000095U);
        r_rsip_func_sub001(0x00430011U);

        r_rsip_func_sub010(0x000000c7U, 0x800100a0U);
        WR1_PROG(REG_1420H, InData_IVType[0]);
        WR1_PROG(REG_1458H, 0x00000000U);

        r_rsip_func_sub003(0x000000a7U, 0x80010380U, 0x000000dbU);

        static const uint32_t Param_pdb_func101_002[] =
        {
            BSWAP_32BIG_C(0x5ea39f0cU), BSWAP_32BIG_C(0xb75894b9U), BSWAP_32BIG_C(0x573ee63cU), BSWAP_32BIG_C(
                0x55deeb34U),
        };
        r_rsip_func101(Param_pdb_func101_002);
        r_rsip_func450(InData_IV);

        static const uint32_t Param_pdb_func100_004[] =
        {
            BSWAP_32BIG_C(0xcaafb638U), BSWAP_32BIG_C(0x1fcde6e8U), BSWAP_32BIG_C(0x3d535bf5U), BSWAP_32BIG_C(
                0x2a2628b4U),
        };
        r_rsip_func100(Param_pdb_func100_004);
        WR1_PROG(REG_143CH, 0x00400000U);

        if (CHCK_STS(REG_143CH, 22, 1))
        {
            static const uint32_t Param_pdb_func102_002[] =
            {
                BSWAP_32BIG_C(0x99cd95b4U), BSWAP_32BIG_C(0xe970246aU), BSWAP_32BIG_C(0x5bb00a4dU), BSWAP_32BIG_C(
                    0xca989008U),
            };
            r_rsip_func102(Param_pdb_func102_002);
            WR1_PROG(REG_14BCH, 0x00000040U);
            WAIT_STS(REG_142CH, 12, 0);

            return RSIP_RET_FAIL;
        }
        else
        {
            WR1_PROG(REG_1404H, 0x10000000U);
            WR1_PROG(REG_1824H, 0x08000045U);
            r_rsip_func_sub001(0x00430011U);

            WR1_PROG(REG_182CH, 0x40070000U);
            r_rsip_func431();

            WR1_PROG(REG_1600H, 0x00003544U);
            WR1_PROG(REG_1600H, 0x00003565U);

            r_rsip_func_sub028(0x00020061U, 0x00018000U, 0x0a008006U);

            r_rsip_func221(InData_DataA, MAX_CNT);

            WR1_PROG(REG_182CH, 0x40000020U);
            r_rsip_func432();

            r_rsip_func_sub010(0x000000c7U, 0x80010060U);
            WR1_PROG(REG_1420H, InData_EncAPDULen[0]);
            WR1_PROG(REG_1458H, 0x00000000U);

            r_rsip_func_sub006(0x3420a860U, 0x00000002U, 0x00260000U);

            WR1_PROG(REG_1600H, 0x0000b420U);
            r_rsip_func_sub006(0x00000048U, 0x34202823U, 0x00260000U);

            static const uint32_t Param_pdb_func100_005[] =
            {
                BSWAP_32BIG_C(0x4acdb6ffU), BSWAP_32BIG_C(0xc0a0b6c0U), BSWAP_32BIG_C(0xa08a9a54U), BSWAP_32BIG_C(
                    0x34877ad0U),
            };
            r_rsip_func100(Param_pdb_func100_005);
            WR1_PROG(REG_143CH, 0x00400000U);

            if (CHCK_STS(REG_143CH, 22, 1))
            {
                static const uint32_t Param_pdb_func102_003[] =
                {
                    BSWAP_32BIG_C(0x66a23a6dU), BSWAP_32BIG_C(0xf3b534e4U), BSWAP_32BIG_C(0x56d06c55U), BSWAP_32BIG_C(
                        0x9b7679eeU),
                };
                r_rsip_func102(Param_pdb_func102_003);
                WR1_PROG(REG_14BCH, 0x00000040U);
                WAIT_STS(REG_142CH, 12, 0);

                return RSIP_RET_FAIL;
            }
            else
            {
                static const uint32_t Param_pdb_func100_006[] =
                {
                    BSWAP_32BIG_C(0x6c3a1759U), BSWAP_32BIG_C(0xb19b2998U), BSWAP_32BIG_C(0x84ef181dU), BSWAP_32BIG_C(
                        0xcc720013U),
                };
                r_rsip_func100(Param_pdb_func100_006);

                r_rsip_func_sub025(0x000034a3U, 0x000468a5U, 0x00000884U);

                r_rsip_func_sub016(0x810100a0U, 0x00005006U);
                RD1_ADDR(REG_1420H, &S_RAM[0]);
                S_RAM[0] = bswap_32big(S_RAM[0]);

                WR1_PROG(REG_1404H, 0x10000000U);

                for (iLoop = 0U; iLoop < S_RAM[0]; iLoop++)
                {
                    r_rsip_func_sub019(0x000003c1U, 0x40018020U, 0x07008d05U);
                    WR4_ADDR(REG_1420H, &InData_EncAPDU[iLoop * 4]);
                    r_rsip_func_sub001(0x00c10011U);

                    WR1_PROG(REG_1600H, 0x00002c80U);

                    static const uint32_t Param_pdb_func101_003[] =
                    {
                        BSWAP_32BIG_C(0xf799a19aU), BSWAP_32BIG_C(0xb95523d7U), BSWAP_32BIG_C(0xd232daf6U),
                        BSWAP_32BIG_C(0x8413406bU),
                    };
                    r_rsip_func101(Param_pdb_func101_003);
                }

                WR1_PROG(REG_1458H, 0x00000000U);

                r_rsip_func_sub011(0x38000885U);

                WR1_PROG(REG_1600H, 0x00003403U);

                r_rsip_func_sub006(0x08008c00U, 0x0000000fU, 0x00A60000U);

                static const uint32_t Param_pdb_func100_007[] =
                {
                    BSWAP_32BIG_C(0x9a587f0eU), BSWAP_32BIG_C(0x9c34aeafU), BSWAP_32BIG_C(0x126d37b0U), BSWAP_32BIG_C(
                        0x31b31123U),
                };
                r_rsip_func100(Param_pdb_func100_007);
                WR1_PROG(REG_143CH, 0x00400000U);

                if (CHCK_STS(REG_143CH, 22, 1))
                {
                    r_rsip_func_sub019(0x000003c1U, 0x40018020U, 0x07008d05U);
                    WR4_ADDR(REG_1420H, &InData_EncAPDU[iLoop * 4]);

                    WR1_PROG(REG_1600H, 0x00000821U);
                    WR1_PROG(REG_1608H, 0x80840001U);
                    r_rsip_func_sub001(0x03410011U);

                    r_rsip_func437();

                    WR1_PROG(REG_1600H, 0x00000821U);
                    WR1_PROG(REG_1608H, 0x81840001U);
                    r_rsip_func_sub001(0x00c90011U);

                    static const uint32_t Param_pdb_func101_004[] =
                    {
                        BSWAP_32BIG_C(0x015448edU), BSWAP_32BIG_C(0xfab6b8f6U), BSWAP_32BIG_C(0x50e971ddU),
                        BSWAP_32BIG_C(0x261a089aU),
                    };
                    r_rsip_func101(Param_pdb_func101_004);
                }

                r_rsip_func_sub010(0x000000c7U, 0x800100a0U);
                WR1_PROG(REG_1420H, InData_DataTLen[0]);
                WR1_PROG(REG_1458H, 0x00000000U);

                r_rsip_func_sub006(0x380088a0U, 0x00000000U, 0x00260000U);

                WR1_PROG(REG_1600H, 0x0000b420U);
                r_rsip_func_sub006(0x00000010U, 0x34202825U, 0x00260000U);

                static const uint32_t Param_pdb_func100_008[] =
                {
                    BSWAP_32BIG_C(0xeca9ff8aU), BSWAP_32BIG_C(0xf00030e4U), BSWAP_32BIG_C(0xa58617edU), BSWAP_32BIG_C(
                        0x6611c267U),
                };
                r_rsip_func100(Param_pdb_func100_008);
                WR1_PROG(REG_143CH, 0x00400000U);

                if (CHCK_STS(REG_143CH, 22, 1))
                {
                    static const uint32_t Param_pdb_func102_004[] =
                    {
                        BSWAP_32BIG_C(0xd3969098U), BSWAP_32BIG_C(0x0b42b1d2U), BSWAP_32BIG_C(0xaa8b753fU),
                        BSWAP_32BIG_C(0x88c25a77U),
                    };
                    r_rsip_func102(Param_pdb_func102_004);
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

                    WR1_PROG(REG_182CH, 0x40000020U);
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

                    static const uint32_t Param_pdb_func100_009[] =
                    {
                        BSWAP_32BIG_C(0x63427f00U), BSWAP_32BIG_C(0xed006188U), BSWAP_32BIG_C(0x094350e7U),
                        BSWAP_32BIG_C(0x7bab65f9U),
                    };
                    r_rsip_func100(Param_pdb_func100_009);
                    WR1_PROG(REG_143CH, 0x00400000U);

                    if (CHCK_STS(REG_143CH, 22, 1))
                    {
                        static const uint32_t Param_pdb_func102_005[] =
                        {
                            BSWAP_32BIG_C(0xb5b060edU), BSWAP_32BIG_C(0xd8b13983U), BSWAP_32BIG_C(0xe6bf7dbfU),
                            BSWAP_32BIG_C(0x43182decU),
                        };
                        r_rsip_func102(Param_pdb_func102_005);
                        WR1_PROG(REG_14BCH, 0x00000040U);
                        WAIT_STS(REG_142CH, 12, 0);

                        return RSIP_RET_AUTH_FAIL;
                    }
                    else
                    {
                        WR1_PROG(REG_1600H, 0x00003403U);

                        r_rsip_func_sub003(0x000000a7U, 0x800103a0U, 0x000000dbU);

                        static const uint32_t Param_pdb_func101_005[] =
                        {
                            BSWAP_32BIG_C(0x09b60e3cU), BSWAP_32BIG_C(0xa53296a2U), BSWAP_32BIG_C(0xca01facbU),
                            BSWAP_32BIG_C(0xd22c1755U),
                        };
                        r_rsip_func101(Param_pdb_func101_005);
                        r_rsip_func429(OutData_Data1, OutData_KeyIndex, OutData_Data2);

                        r_rsip_func_sub006(0x38008820U, 0xbd3bcd93U, 0x00A60000U);

                        static const uint32_t Param_pdb_func100_010[] =
                        {
                            BSWAP_32BIG_C(0x7714f724U), BSWAP_32BIG_C(0x1775c81eU), BSWAP_32BIG_C(0x54db3cb3U),
                            BSWAP_32BIG_C(0x24627986U),
                        };
                        r_rsip_func100(Param_pdb_func100_010);
                        WR1_PROG(REG_143CH, 0x00400000U);

                        if (CHCK_STS(REG_143CH, 22, 1))
                        {
                            static const uint32_t Param_pdb_func102_006[] =
                            {
                                BSWAP_32BIG_C(0x04f14e5aU), BSWAP_32BIG_C(0x27d60323U), BSWAP_32BIG_C(0x2540f044U),
                                BSWAP_32BIG_C(0x1ef9571aU),
                            };
                            r_rsip_func102(Param_pdb_func102_006);
                            WR1_PROG(REG_14BCH, 0x00000040U);
                            WAIT_STS(REG_142CH, 12, 0);

                            return RSIP_RET_VERIFICATION_FAIL;
                        }
                        else
                        {
                            static const uint32_t Param_pdb_func102_007[] =
                            {
                                BSWAP_32BIG_C(0x606917fbU), BSWAP_32BIG_C(0x236dc55cU), BSWAP_32BIG_C(0x3c55efd1U),
                                BSWAP_32BIG_C(0x8147d3f4U),
                            };
                            r_rsip_func102(Param_pdb_func102_007);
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
