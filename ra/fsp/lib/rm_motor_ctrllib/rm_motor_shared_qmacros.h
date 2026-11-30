/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SHARED_QMACROS_H
#define RM_MOTOR_SHARED_QMACROS_H

#include <math.h>
#include <stdint.h>

/* Convert x in Qn format to float */
#define FIX_tofloat(x, n)          ((float) (x) * (1.0F / (float) (1ULL << (n))))

/* Convert float x to int16_t in Qn format  */
#define FIX_fromfloat(x, n)        ((int32_t) ((x) * (float) (1ULL << (n))))

/* Convert constant x to Qn format for use in static initializers */
#define FIX_CONST(x, n)            ((int32_t) ((double) (x) * (double) (1ULL << (n))))

/* right shift operation (predefined number of shift bits) */
#define FIX_rs(a, sar)             ((int32_t) ((a) >> (sar)))

/* left shift operation (predefined number of shift bits) */
#define FIX_ls(a, sal)             ((int32_t) ((a) << (sal)))

/* Multiplication followed by right shift operation (predefined number of shift bits) */
#define FIX_mul_rs(a, b,                                                         \
                   sar)            ((int32_t) (((int32_t) (a) >> ((sar) >> 1)) * \
                                               ((int32_t) (b) >> ((sar) - ((sar) >> 1)))))

/* Multiplication followed by right shift operation (predefined number of shift bits)
 * (Add 1 bit when the right shift of negative numbers. ) */
#define FIX_mul_rs_sign(a, b,                                                                                \
                        sar)       ((int32_t) (((b) >=                                                       \
                                                0) ? ((int32_t) (((int32_t) (a) >> ((sar) >> 1)) *           \
                                                                 ((int32_t) (b) >> ((sar) - ((sar) >> 1))))) \
                                               : ~((int32_t) (((int32_t) (a) >> ((sar) >> 1)) *              \
                                                              ((int32_t) (~(b) + 1) >>                       \
                                                               ((sar) - ((sar) >> 1)))) + 1)))

/* Multiplication followed by left shift operation (predefined number of shift bits) */
#define FIX_mul_ls(a, b, sal)      ((int16_t) (((int32_t) (a) * (int32_t) (b)) << (sal)))

/* Multiplication followed by right shift operation (predefined number of shift bits) */
#define FIX_mul32_rs(a, b, sar)    (((int32_t) (a) * (int32_t) (b)) >> (sar))

/* Multiplication followed by left shift operation (predefined number of shift bits) */
#define FIX_mul32_ls(a, b, sal)    (((int32_t) (a) * (int32_t) (b)) << (sal))

/* Multiplication */
#define FIX_mul(a, b)              ((int16_t) ((int32_t) (a) * (int32_t) (b)))

/* Multiplication */
#define FIX_mul32(a, b)            ((int32_t) (a) * (int32_t) (b))

/* Division */
#define FIX_div_uint16(a, b)       (((uint16_t) (a) / (uint16_t) (b)))

#define FIX_div(a, b)              ((((unsigned long long) (a) << 32) / (unsigned long long) (b)))               /* uint32 Division */

#define FIX_div_rs(a, b, sar)      ((((unsigned long long) (a) << 32) / (unsigned long long) (b))) >> (sar)      /* uint32 Division */

#define FIX_div32_ls(a, b, sar)    (((int32_t) (a) / ((int32_t) (b) >> ((sar) >> 1))) << ((sar) - ((sar) >> 1))) /* Division followed by left shift operation */

/* Addition with saturation countermeasures */
#define FIX_add_int16(a, b)        (((a) > 0) ?                                          \
                                    (((b) > 0) && ((a) + (b) < 0)) ? 32767 : (a) + (b) : \
                                    (((b) < 0) && ((a) + (b) > 0)) ? -32768 : (a) + (b))

/* Addition with saturation countermeasures */
#define FIX_add_int32(a, b)        (((a) > 0) ?                                               \
                                    (((b) > 0) && ((a) + (b) < 0)) ? 2147483647 : (a) + (b) : \
                                    (((b) < 0) && ((a) + (b) > 0)) ? -2147483648 : (a) + (b))

#endif                                 /* RM_MOTOR_SHARED_QMACROS_H */
