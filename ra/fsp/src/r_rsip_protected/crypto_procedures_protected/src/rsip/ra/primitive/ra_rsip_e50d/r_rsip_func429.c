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

void r_rsip_func429 (uint32_t ARG1[], uint32_t ARG2[], uint32_t ARG3[])
{
    uint32_t iLoop = 0U;

    WR1_PROG(REG_1600H, 0x0000347dU);

    WR1_PROG(REG_1404H, 0x10000000U);
    WR1_PROG(REG_1608H, 0x80010040U);
    r_rsip_func_sub001(0x03430005U);
    r_rsip_func_sub001(0x00030005U);

    r_rsip_func_sub022(0x00000821U, 0x01886c22U, 0x00086c42U);

    r_rsip_func_sub006(0x38008820U, 0x00000001U, 0x00A60000U);

    static const uint32_t Param_func429_func100_001[] =
    {
        BSWAP_32BIG_C(0x67f6f18aU), BSWAP_32BIG_C(0xc8e89dd0U), BSWAP_32BIG_C(0x012cf213U), BSWAP_32BIG_C(0x9e77d008U),
    };
    r_rsip_func100(Param_func429_func100_001);
    WR1_PROG(REG_143CH, 0x00400000U);

    if (CHCK_STS(REG_143CH, 22, 1))
    {
        static const uint32_t Param_func429_func100_002[] =
        {
            BSWAP_32BIG_C(0x77237503U), BSWAP_32BIG_C(0x8a32ff33U), BSWAP_32BIG_C(0x0e3a837dU), BSWAP_32BIG_C(
                0x970e4e4aU),
        };
        r_rsip_func100(Param_func429_func100_002);
        WR1_PROG(REG_1600H, 0x01886c22U);
        WR1_PROG(REG_1600H, 0x00106c21U);

        r_rsip_func_sub016(0x81010020U, 0x00005006U);
        RD1_ADDR(REG_1420H, &ARG1[0]);

        WR1_PROG(REG_1600H, 0x00000821U);

        static const uint32_t Param_func429_func101_001[] =
        {
            BSWAP_32BIG_C(0x3d7f0e38U), BSWAP_32BIG_C(0xf966417dU), BSWAP_32BIG_C(0x9d90c00eU), BSWAP_32BIG_C(
                0x5c0de692U),
        };
        r_rsip_func101(Param_func429_func101_001);
    }
    else
    {
        WR1_PROG(REG_1600H, 0x01886c22U);
        WR1_PROG(REG_1600H, 0x00086c42U);

        r_rsip_func_sub006(0x38008820U, 0x00000100U, 0x00260000U);

        static const uint32_t Param_func429_func100_003[] =
        {
            BSWAP_32BIG_C(0x9665e650U), BSWAP_32BIG_C(0x16a0efe5U), BSWAP_32BIG_C(0x070a2533U), BSWAP_32BIG_C(
                0x554b3626U),
        };
        r_rsip_func100(Param_func429_func100_003);
        WR1_PROG(REG_143CH, 0x00400000U);

        if (CHCK_STS(REG_143CH, 22, 1))
        {
            static const uint32_t Param_func429_func100_004[] =
            {
                BSWAP_32BIG_C(0xe2033143U), BSWAP_32BIG_C(0xc600a625U), BSWAP_32BIG_C(0xe79f41fdU), BSWAP_32BIG_C(
                    0xb065cee9U),
            };
            r_rsip_func100(Param_func429_func100_004);
            WR1_PROG(REG_1600H, 0x00106c21U);

            r_rsip_func_sub016(0x81010020U, 0x00005006U);
            RD1_ADDR(REG_1420H, &ARG1[0]);

            r_rsip_func_sub031(0x00002c00U, 0x00026800U, 0x10000000U);
            WR1_PROG(REG_1608H, 0x800100c0U);
            r_rsip_func_sub001(0x03430005U);

            WR1_PROG(REG_1600H, 0x000008a5U);

            for (iLoop = 0U; iLoop < 17; iLoop++)
            {
                r_rsip_func_sub017(0x342028a0U, 0x00260000U);

                static const uint32_t Param_func429_func100_005[] =
                {
                    BSWAP_32BIG_C(0xe33caa4eU), BSWAP_32BIG_C(0x8a8d8542U), BSWAP_32BIG_C(0xe37ba5caU), BSWAP_32BIG_C(
                        0xb16caa7cU),
                };
                r_rsip_func100(Param_func429_func100_005);
                WR1_PROG(REG_143CH, 0x00400000U);

                if (CHCK_STS(REG_143CH, 22, 1))
                {
                    static const uint32_t Param_func429_func100_006[] =
                    {
                        BSWAP_32BIG_C(0x4a11bda0U), BSWAP_32BIG_C(0xd0bd0d3eU), BSWAP_32BIG_C(0xc53770b1U),
                        BSWAP_32BIG_C(0x42b3cf64U),
                    };
                    r_rsip_func100(Param_func429_func100_006);

                    WR1_PROG(REG_1608H, 0x800100e0U);
                    r_rsip_func_sub001(0x03430005U);

                    WR1_PROG(REG_1600H, 0x01906cc7U);
                    WR1_PROG(REG_1600H, 0x00106ce7U);

                    r_rsip_func_sub016(0x810100c0U, 0x00005006U);
                    RD1_ADDR(REG_1420H, &ARG3[iLoop]);

                    WR1_PROG(REG_1600H, 0x01906cc7U);
                    WR1_PROG(REG_1600H, 0x00002ca0U);

                    static const uint32_t Param_func429_func101_002[] =
                    {
                        BSWAP_32BIG_C(0x8bcd4f94U), BSWAP_32BIG_C(0x6c9de418U), BSWAP_32BIG_C(0xa0a0fd34U),
                        BSWAP_32BIG_C(0xc1ddd9bfU),
                    };
                    r_rsip_func101(Param_func429_func101_002);
                }
                else
                {
                    r_rsip_func_sub001(0x00030005U);

                    static const uint32_t Param_func429_func101_003[] =
                    {
                        BSWAP_32BIG_C(0xd5420e69U), BSWAP_32BIG_C(0x62b0e491U), BSWAP_32BIG_C(0xa060bc4eU),
                        BSWAP_32BIG_C(0x9684abb0U),
                    };
                    r_rsip_func101(Param_func429_func101_003);
                }

                WR1_PROG(REG_1458H, 0x00000000U);

                static const uint32_t Param_func429_func101_004[] =
                {
                    BSWAP_32BIG_C(0xbfd84cb3U), BSWAP_32BIG_C(0x4a0c357bU), BSWAP_32BIG_C(0x42d7043aU), BSWAP_32BIG_C(
                        0xc1c6f844U),
                };
                r_rsip_func101(Param_func429_func101_004);
            }

            r_rsip_func_sub017(0x342028a0U, 0x00260000U);

            static const uint32_t Param_func429_func100_007[] =
            {
                BSWAP_32BIG_C(0xe33caa4eU), BSWAP_32BIG_C(0x8a8d8542U), BSWAP_32BIG_C(0xe37ba5caU), BSWAP_32BIG_C(
                    0xb16caa7cU),
            };
            r_rsip_func100(Param_func429_func100_007);
            WR1_PROG(REG_143CH, 0x00400000U);

            if (CHCK_STS(REG_143CH, 22, 1))
            {
                static const uint32_t Param_func429_func100_008[] =
                {
                    BSWAP_32BIG_C(0xa91bd2a2U), BSWAP_32BIG_C(0x887910a9U), BSWAP_32BIG_C(0x677e0fefU), BSWAP_32BIG_C(
                        0xa52929baU),
                };
                r_rsip_func100(Param_func429_func100_008);

                WR1_PROG(REG_1600H, 0x00106cc6U);

                r_rsip_func_sub016(0x810100c0U, 0x00005006U);
                RD1_ADDR(REG_1420H, &ARG3[iLoop]);

                static const uint32_t Param_func429_func101_005[] =
                {
                    BSWAP_32BIG_C(0x11345b4fU), BSWAP_32BIG_C(0xb51c06c4U), BSWAP_32BIG_C(0x2b419f42U), BSWAP_32BIG_C(
                        0x4d6c6e09U),
                };
                r_rsip_func101(Param_func429_func101_005);
            }

            WR1_PROG(REG_1600H, 0x0000b420U);
            WR1_PROG(REG_1600H, 0xbd3bcd93U);

            static const uint32_t Param_func429_func101_006[] =
            {
                BSWAP_32BIG_C(0xa886a90dU), BSWAP_32BIG_C(0x4a2705b7U), BSWAP_32BIG_C(0xf4efe40dU), BSWAP_32BIG_C(
                    0x166db1a6U),
            };
            r_rsip_func101(Param_func429_func101_006);
        }
        else
        {
            static const uint32_t Param_func429_func100_009[] =
            {
                BSWAP_32BIG_C(0xa3e80552U), BSWAP_32BIG_C(0x63581217U), BSWAP_32BIG_C(0xd0041a7dU), BSWAP_32BIG_C(
                    0x34aec969U),
            };
            r_rsip_func100(Param_func429_func100_009);
            r_rsip_func_sub021(0x01886c22U, 0x000034e1U, 0x00008ce0U, 0x000000ffU);

            r_rsip_func_sub021(0x00003487U, 0x0000a480U, 0x00000003U, 0x00086c21U);

            r_rsip_func_sub016(0x81010020U, 0x00005006U);
            RD1_ADDR(REG_1420H, &ARG1[0]);

            r_rsip_func_sub021(0x000008c6U, 0x380088e0U, 0x00000010U, 0x1000d0c0U);

            r_rsip_func_sub021(0x380088e0U, 0x00000020U, 0x1000d0c0U, 0x34202804U);
            WR1_PROG(REG_1600H, 0x2000d0c1U);

            r_rsip_func_sub006(0x380088c0U, 0x00000003U, 0x00A60000U);

            static const uint32_t Param_func429_func100_010[] =
            {
                BSWAP_32BIG_C(0xf3668e28U), BSWAP_32BIG_C(0x910adb0aU), BSWAP_32BIG_C(0xfcbba23eU), BSWAP_32BIG_C(
                    0x15e34e3fU),
            };
            r_rsip_func100(Param_func429_func100_010);
            WR1_PROG(REG_143CH, 0x00400000U);

            if (CHCK_STS(REG_143CH, 22, 1))
            {
                WR1_PROG(REG_1600H, 0x00000821U);

                static const uint32_t Param_func429_func101_007[] =
                {
                    BSWAP_32BIG_C(0xfa37431dU), BSWAP_32BIG_C(0x341db82fU), BSWAP_32BIG_C(0x27f0c5d9U), BSWAP_32BIG_C(
                        0x22502e19U),
                };
                r_rsip_func101(Param_func429_func101_007);
            }
            else
            {
                r_rsip_func_sub021(0x000034a0U, 0x380088e0U, 0x00000010U, 0x1000b480U);
                r_rsip_func_sub021(0x00000004U, 0x1000b420U, 0x00000005U, 0x1000a8a0U);
                r_rsip_func_sub021(0x00000010U, 0x2000b480U, 0x00000008U, 0x2000b420U);
                r_rsip_func_sub021(0x00000007U, 0x2000a8a0U, 0x00000020U, 0x000268a5U);

                r_rsip_func_sub003(0x800103a0U, 0x0000f429U);

                static const uint32_t Param_func429_func101_008[] =
                {
                    BSWAP_32BIG_C(0x9d8f4fa0U), BSWAP_32BIG_C(0x684963e8U), BSWAP_32BIG_C(0x9a2447d2U), BSWAP_32BIG_C(
                        0x628a39b8U),
                };
                r_rsip_func101(Param_func429_func101_008);
                r_rsip_func103();

                r_rsip_func_sub004(0x0c200104U, 0x00000000U);

                WR1_PROG(REG_1608H, 0x80010000U);
                r_rsip_func_sub001(0x03420005U);
                r_rsip_func_sub001(0x0002000dU);

                WR1_PROG(REG_1600H, 0x000034e0U);

                r_rsip_func_sub003(0x800103a0U, 0x0000f429U);

                static const uint32_t Param_func429_func101_009[] =
                {
                    BSWAP_32BIG_C(0x58174157U), BSWAP_32BIG_C(0x348e7c00U), BSWAP_32BIG_C(0xa640aba2U), BSWAP_32BIG_C(
                        0x214c25d4U),
                };
                r_rsip_func101(Param_func429_func101_009);
                r_rsip_func043();

                WR1_PROG(REG_1600H, 0x000034e1U);

                r_rsip_func_sub003(0x800103a0U, 0x0000f429U);

                static const uint32_t Param_func429_func101_010[] =
                {
                    BSWAP_32BIG_C(0x581558b6U), BSWAP_32BIG_C(0x134baca1U), BSWAP_32BIG_C(0xb6777ae1U), BSWAP_32BIG_C(
                        0x54bce7c6U),
                };
                r_rsip_func101(Param_func429_func101_010);
                r_rsip_func044();

                static const uint32_t Param_func429_func100_011[] =
                {
                    BSWAP_32BIG_C(0xe2e45197U), BSWAP_32BIG_C(0x14c8b5adU), BSWAP_32BIG_C(0x372f8037U), BSWAP_32BIG_C(
                        0x2176f55cU),
                };
                r_rsip_func100(Param_func429_func100_011);
                WR1_PROG(REG_1404H, 0x10000000U);
                WR1_PROG(REG_1608H, 0x800100c0U);
                r_rsip_func_sub001(0x03430005U);

                WR1_PROG(REG_1600H, 0x00000842U);

                WR1_PROG(REG_1600H, 0x00000821U);

                r_rsip_func_sub016(0x81010080U, 0x00005006U);
                RD1_ADDR(REG_1420H, &S_RAM[0]);
                S_RAM[0] = bswap_32big(S_RAM[0]);

                for (iLoop = 0U; iLoop < S_RAM[0]; iLoop++)
                {
                    WR1_PROG(REG_1608H, 0x800100e0U);
                    r_rsip_func_sub001(0x03430005U);

                    r_rsip_func_sub021(0x01986cc7U, 0x00186ce7U, 0x00003cc1U, 0x01886cc7U);
                    r_rsip_func_sub022(0x0000a420U, 0x00000004U, 0x00002c40U);

                    static const uint32_t Param_func429_func101_011[] =
                    {
                        BSWAP_32BIG_C(0x1b704c07U), BSWAP_32BIG_C(0xe62ebfafU), BSWAP_32BIG_C(0x975898dcU),
                        BSWAP_32BIG_C(0x564683d6U),
                    };
                    r_rsip_func101(Param_func429_func101_011);
                }

                WR1_PROG(REG_1458H, 0x00000000U);

                static const uint32_t Param_func429_func100_012[] =
                {
                    BSWAP_32BIG_C(0x034ea673U), BSWAP_32BIG_C(0xdcbd080dU), BSWAP_32BIG_C(0xda6c8a8fU), BSWAP_32BIG_C(
                        0x0a260fecU),
                };
                r_rsip_func100(Param_func429_func100_012);
                r_rsip_func_sub011(0x38000844U);

                r_rsip_func_sub021(0x0000b420U, 0x00000011U, 0x00002824U, 0x00000884U);

                r_rsip_func_sub016(0x81010020U, 0x00005006U);
                RD1_ADDR(REG_1420H, &S_RAM[0]);
                S_RAM[0] = bswap_32big(S_RAM[0]);

                WR1_PROG(REG_1600H, 0x00000842U);

                for (iLoop = 0U; iLoop < S_RAM[0]; iLoop++)
                {
                    r_rsip_func_sub017(0x34202845U, 0x00260000U);

                    static const uint32_t Param_func429_func100_013[] =
                    {
                        BSWAP_32BIG_C(0xb6cf2ef0U), BSWAP_32BIG_C(0x1d952794U), BSWAP_32BIG_C(0xfda6fe3aU),
                        BSWAP_32BIG_C(0xfd14789fU),
                    };
                    r_rsip_func100(Param_func429_func100_013);
                    WR1_PROG(REG_143CH, 0x00400000U);

                    if (CHCK_STS(REG_143CH, 22, 1))
                    {
                        static const uint32_t Param_func429_func100_014[] =
                        {
                            BSWAP_32BIG_C(0xe5cc15bbU), BSWAP_32BIG_C(0xcbf67f08U), BSWAP_32BIG_C(0xfe7f3105U),
                            BSWAP_32BIG_C(0x76b870a5U),
                        };
                        r_rsip_func100(Param_func429_func100_014);

                        WR1_PROG(REG_1608H, 0x800100e0U);
                        r_rsip_func_sub001(0x03430005U);

                        WR1_PROG(REG_1600H, 0x01986cc7U);
                        WR1_PROG(REG_1600H, 0x00186ce7U);

                        r_rsip_func_sub016(0x810100c0U, 0x00005006U);
                        RD1_ADDR(REG_1420H, &ARG3[iLoop]);

                        WR1_PROG(REG_1600H, 0x01886cc7U);
                        WR1_PROG(REG_1600H, 0x00002c40U);

                        static const uint32_t Param_func429_func101_012[] =
                        {
                            BSWAP_32BIG_C(0xd46ccf17U), BSWAP_32BIG_C(0xd5505e52U), BSWAP_32BIG_C(0x9e6c4b35U),
                            BSWAP_32BIG_C(0x36efb64dU),
                        };
                        r_rsip_func101(Param_func429_func101_012);
                    }
                    else
                    {
                        r_rsip_func_sub001(0x00030005U);

                        static const uint32_t Param_func429_func101_013[] =
                        {
                            BSWAP_32BIG_C(0x45757eeeU), BSWAP_32BIG_C(0x5cf9ff93U), BSWAP_32BIG_C(0x5e0edc4bU),
                            BSWAP_32BIG_C(0xc128133aU),
                        };
                        r_rsip_func101(Param_func429_func101_013);
                    }

                    WR1_PROG(REG_1458H, 0x00000000U);

                    WR1_PROG(REG_1600H, 0x00002c80U);

                    static const uint32_t Param_func429_func101_014[] =
                    {
                        BSWAP_32BIG_C(0xaac6f858U), BSWAP_32BIG_C(0x6fabd12dU), BSWAP_32BIG_C(0xf468ead1U),
                        BSWAP_32BIG_C(0x8fe53501U),
                    };
                    r_rsip_func101(Param_func429_func101_014);
                }

                r_rsip_func_sub011(0x38000881U);

                r_rsip_func_sub017(0x34202845U, 0x00260000U);

                static const uint32_t Param_func429_func100_015[] =
                {
                    BSWAP_32BIG_C(0x44277411U), BSWAP_32BIG_C(0xdd7fb19dU), BSWAP_32BIG_C(0x80c86c0aU), BSWAP_32BIG_C(
                        0x3d199588U),
                };
                r_rsip_func100(Param_func429_func100_015);
                WR1_PROG(REG_143CH, 0x00400000U);

                if (CHCK_STS(REG_143CH, 22, 1))
                {
                    static const uint32_t Param_func429_func100_016[] =
                    {
                        BSWAP_32BIG_C(0x2be200b9U), BSWAP_32BIG_C(0x81d27848U), BSWAP_32BIG_C(0xdcc7c966U),
                        BSWAP_32BIG_C(0x38d14226U),
                    };
                    r_rsip_func100(Param_func429_func100_016);

                    WR1_PROG(REG_1600H, 0x00186cc6U);

                    r_rsip_func_sub016(0x810100c0U, 0x00005006U);
                    RD1_ADDR(REG_1420H, &ARG3[iLoop]);

                    static const uint32_t Param_func429_func101_015[] =
                    {
                        BSWAP_32BIG_C(0xa11a4595U), BSWAP_32BIG_C(0xfab2b876U), BSWAP_32BIG_C(0x4bf12abbU),
                        BSWAP_32BIG_C(0x06acd2abU),
                    };
                    r_rsip_func101(Param_func429_func101_015);
                }

                WR1_PROG(REG_1600H, 0x00000884U);

                r_rsip_func_sub006(0x38008820U, 0x0000000dU, 0x00260000U);

                static const uint32_t Param_func429_func100_017[] =
                {
                    BSWAP_32BIG_C(0xe753b648U), BSWAP_32BIG_C(0x59df6f27U), BSWAP_32BIG_C(0xb93e16afU), BSWAP_32BIG_C(
                        0xfb7bf15cU),
                };
                r_rsip_func100(Param_func429_func100_017);
                WR1_PROG(REG_143CH, 0x00400000U);

                if (CHCK_STS(REG_143CH, 22, 1))
                {
                    static const uint32_t Param_func429_func100_018[] =
                    {
                        BSWAP_32BIG_C(0xcc251d5dU), BSWAP_32BIG_C(0x9169a085U), BSWAP_32BIG_C(0x7e40826fU),
                        BSWAP_32BIG_C(0x5eecf8ccU),
                    };
                    r_rsip_func100(Param_func429_func100_018);
                    r_rsip_func_sub027(0x40000000U, 0xe7009d05U, 0x81840004U);
                    r_rsip_func_sub001(0x00890011U);
                    WR1_PROG(REG_1408H, 0x00002012U);
                    WAIT_STS(REG_1408H, 30, 1);
                    RD4_ADDR(REG_1420H, &ARG2[1]);

                    static const uint32_t Param_func429_func100_019[] =
                    {
                        BSWAP_32BIG_C(0x1c866629U), BSWAP_32BIG_C(0x94c90c00U), BSWAP_32BIG_C(0x73a8cb7aU),
                        BSWAP_32BIG_C(0x44256e54U),
                    };
                    r_rsip_func100(Param_func429_func100_019);
                    r_rsip_func_sub004(0x0c000104U, 0x00000000U);

                    WR1_PROG(REG_1A2CH, 0x40000000U);
                    WR1_PROG(REG_1A24H, 0x09108105U);
                    r_rsip_func_sub001(0x00820011U);

                    WR1_PROG(REG_1408H, 0x00002012U);
                    WAIT_STS(REG_1408H, 30, 1);
                    RD4_ADDR(REG_1420H, &ARG2[5]);

                    static const uint32_t Param_func429_func101_016[] =
                    {
                        BSWAP_32BIG_C(0x54c8ec41U), BSWAP_32BIG_C(0xf165c964U), BSWAP_32BIG_C(0x31c18cbaU),
                        BSWAP_32BIG_C(0x01dfe5beU),
                    };
                    r_rsip_func101(Param_func429_func101_016);
                }
                else
                {
                    static const uint32_t Param_func429_func100_020[] =
                    {
                        BSWAP_32BIG_C(0xe33871f5U), BSWAP_32BIG_C(0xdb496df4U), BSWAP_32BIG_C(0xea6a348dU),
                        BSWAP_32BIG_C(0xe65e8787U),
                    };
                    r_rsip_func100(Param_func429_func100_020);
                    r_rsip_func_sub027(0x40000100U, 0xe7009d07U, 0x81880004U);
                    r_rsip_func_sub001(0x00890021U);
                    WR1_PROG(REG_1408H, 0x00002022U);
                    WAIT_STS(REG_1408H, 30, 1);
                    RD4_ADDR(REG_1420H, &ARG2[1]);
                    WAIT_STS(REG_1408H, 30, 1);
                    RD4_ADDR(REG_1420H, &ARG2[5]);

                    static const uint32_t Param_func429_func100_021[] =
                    {
                        BSWAP_32BIG_C(0xa516f9caU), BSWAP_32BIG_C(0x3424a652U), BSWAP_32BIG_C(0xe7d7951aU),
                        BSWAP_32BIG_C(0x5fdc2252U),
                    };
                    r_rsip_func100(Param_func429_func100_021);
                    r_rsip_func_sub004(0x0c000104U, 0x00000000U);

                    WR1_PROG(REG_1A2CH, 0x40000000U);
                    WR1_PROG(REG_1A24H, 0x09108105U);
                    r_rsip_func_sub001(0x00820011U);

                    WR1_PROG(REG_1408H, 0x00002012U);
                    WAIT_STS(REG_1408H, 30, 1);
                    RD4_ADDR(REG_1420H, &ARG2[9]);

                    static const uint32_t Param_func429_func101_017[] =
                    {
                        BSWAP_32BIG_C(0x579f6074U), BSWAP_32BIG_C(0xae50f57dU), BSWAP_32BIG_C(0x353fbbbaU),
                        BSWAP_32BIG_C(0x19196786U),
                    };
                    r_rsip_func101(Param_func429_func101_017);
                }

                static const uint32_t Param_func429_func100_022[] =
                {
                    BSWAP_32BIG_C(0xf2cad0a8U), BSWAP_32BIG_C(0xb0f0516aU), BSWAP_32BIG_C(0x8199383eU), BSWAP_32BIG_C(
                        0x40688359U),
                };
                r_rsip_func100(Param_func429_func100_022);
                r_rsip_func_sub016(0x81010000U, 0x00005006U);
                RD1_ADDR(REG_1420H, &ARG2[0]);

                WR1_PROG(REG_1600H, 0x0000b420U);
                WR1_PROG(REG_1600H, 0xbd3bcd93U);

                static const uint32_t Param_func429_func101_018[] =
                {
                    BSWAP_32BIG_C(0xad9770f3U), BSWAP_32BIG_C(0x297ab1beU), BSWAP_32BIG_C(0x21da1bd5U), BSWAP_32BIG_C(
                        0xd878a768U),
                };
                r_rsip_func101(Param_func429_func101_018);
            }

            static const uint32_t Param_func429_func101_019[] =
            {
                BSWAP_32BIG_C(0x82ce9c7fU), BSWAP_32BIG_C(0xa2354150U), BSWAP_32BIG_C(0x3400fdafU), BSWAP_32BIG_C(
                    0xfabed252U),
            };
            r_rsip_func101(Param_func429_func101_019);
        }

        static const uint32_t Param_func429_func101_020[] =
        {
            BSWAP_32BIG_C(0x331c402cU), BSWAP_32BIG_C(0x157f6b57U), BSWAP_32BIG_C(0x1ea4f2f6U), BSWAP_32BIG_C(
                0xcd33b850U),
        };
        r_rsip_func101(Param_func429_func101_020);
    }

    WR1_PROG(REG_1600H, 0x000037a3U);

    r_rsip_func_sub014(0x00007c1dU, 0x00602000U);
}
