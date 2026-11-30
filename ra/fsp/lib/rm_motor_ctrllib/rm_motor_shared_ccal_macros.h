/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/**
 * @file rm_motor_shared_ccal_macros.h
 * @brief Common arithmetic operations for floating-point and fixed-point motor control.
 *
 * This header provides the same CCAL operation macros for both CCAL_FLOAT and
 * CCAL_QINT builds. The two conditional branches are corresponding
 * implementations of one shared interface: floating-point builds use native
 * floating-point arithmetic, while fixed-point builds use Q-format arithmetic
 * and the fixed-point helpers. Some operations are intentionally identities
 * or no-ops in the floating-point branch because scaling is only required by
 * the fixed-point representation.
 *
 * Keep each operation available in both branches, even if a particular build
 * configuration or file does not use it directly. Shared motor-control code
 * relies on this interface when compiled with either numeric representation.
 * This header is included by the motor HAL driver instance definitions and
 * modulation implementation.
 */
#ifndef RM_MOTOR_SHARED_CCAL_MACROS_H
#define RM_MOTOR_SHARED_CCAL_MACROS_H

#include <math.h>
#include "rm_motor_shared_ccal_types.h"
#if defined(CCAL_QINT)
 #include "rm_motor_shared_qmacros.h"
#endif

#ifdef CCAL_FLOAT

/* Floating-point implementations of the shared CCAL operation interface. */
 #define CCAL_ZERO    (0.0F)                                                                     /* Numeric zero */
 #define CCAL_ONE     (1.0F)                                                                     /* Numeric one */
 #define CCAL_1(n)                           (1.0F)                                              /* Numeric one; n is unused without Q-format scaling */
 #define CCAL_DIV_BY_2(x)                    ((x) * 0.5F)                                        /* Divide x by 2 */
 #define CCAL_MUL_BY_2(x)                    ((x) * 2.0F)                                        /* Multiply x by 2 */
 #define CCAL_MUL_32(x, y, n)                ((x) * (y))                                         /* Multiply x and y; n is unused */
 #define CCAL_MUL(x, y, n)                   ((x) * (y))                                         /* Multiply x and y; n is unused */
 #define CCAL_DIV(x, y, n)                   ((x) / (y))                                         /* Divide x by y; n is unused */
 #define CCAL_RECI(x, n)                     (1.0F / (x))                                        /* Calculate the reciprocal of x; n is unused */
 #define CCAL_MIN(x, y)                      (fminf((x), (y)))                                   /* Return the smaller of x and y */
 #define CCAL_ABS(x)                         (fabsf((x)))                                        /* Return the absolute value of x */
 #define CCAL_COPYSIGN(x, y)                 (copysignf((x), (y)))                               /* Return |x| with the sign of y */
 #define CCAL_FROM_UNIT(val, q)              (val)                                               /* Convert a unit value to the numeric representation; q is unused */
 #define CCAL_fromfloat(val, pu_scale, q)    (val)                                               /* Convert a float to the numeric representation; scaling and q are unused */
 #define CCAL_tofloat(val, pu_scale, q)      (val)                                               /* Convert to float; scaling and q are unused */
 #define CCAL_SHIFT_Q(x, q_from, q_to)       (x)                                                 /* Return x unchanged; Q-format scaling is not used */
 #define CCAL_RECI_Q(x, q_in, q_out)         (1.0F / (x))                                        /* Calculate 1/x; Q-format scaling is not used */
#elif defined(CCAL_QINT)

/* Fixed-point implementations of the same CCAL operation interface. */
 #define CCAL_ZERO    (0)                                                                        /* Numeric zero */
 #define CCAL_ONE     (1)                                                                        /* Integer one */
 #define CCAL_1(n)                           (1 << (n))                                          /* Q-format value for 1.0 with n fractional bits */
 #define CCAL_DIV_BY_2(x)                    ((x) >> 1)                                          /* Divide x by 2 by shifting right */
 #define CCAL_MUL_BY_2(x)                    ((x) << 1)                                          /* Multiply x by 2 by shifting left */
 #define CCAL_MUL_32(x, y, n)                FIX_mul32_rs(x, y, n)                               /* Multiply using a 32-bit intermediate, then right-shift by n bits */
 #define CCAL_MUL(x, y, n)                   FIX_mul_rs(x, y, n)                                 /* Multiply x and y, then right-shift by n bits */
 #define CCAL_DIV(x, y, n)                   FIX_div32_ls(x, y, n)                               /* Divide x by y with an n-bit left shift before division */
 #define CCAL_RECI(x, n)                     FIX_div32_ls(1 << (n), x, n)                        /* Calculate the reciprocal of x in Q format with n fractional bits */
 #define CCAL_MIN(x, y)                      (((x) > (y)) ? (y) : (x))                           /* Return the smaller of x and y */
 #define CCAL_ABS(x)                         (((x) ^ ((x) >> 31)) - ((x) >> 31))                 /* Return |x|; x must not be INT32_MIN */
 #define CCAL_COPYSIGN(x, y)                 ((0 > y) ? (-CCAL_ABS((x))) : CCAL_ABS((x)))        /* Return |x| with the sign of y */
 #define CCAL_FROM_UNIT(val, q)              (FIX_fromfloat((float) (val), (q)))                 /* Convert a unit value to Q format with q fractional bits */
 #define CCAL_fromfloat(val, pu_scale, q)    (FIX_fromfloat((float) val / (float) pu_scale, q))  /* Normalize by pu_scale, then convert to Q format */
 #define CCAL_tofloat(val, pu_scale, q)      (FIX_tofloat((val), (q)) * (float) (pu_scale))      /* Convert from Q format and apply pu_scale */
 #define CCAL_SHIFT_Q(x, q_from, q_to)       ((x) >> ((q_from) - (q_to)))                        /* Rescale x from Q(q_from) to Q(q_to) by right shift */
 #define CCAL_RECI_Q(x, q_in, q_out)         (CCAL_1(2 * (q_out)) / ((x) >> ((q_in) - (q_out)))) /* Calculate 1/x from Q(q_in) and express it in Q(q_out) */
#endif /* CCAL_QINT*/

#endif                                                                                           /* RM_MOTOR_SHARED_CCAL_MACROS_H */
