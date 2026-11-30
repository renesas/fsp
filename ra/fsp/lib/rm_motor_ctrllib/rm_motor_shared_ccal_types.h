/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SHARED_CCAL_TYPES_H
#define RM_MOTOR_SHARED_CCAL_TYPES_H
#include <stdint.h>

#if defined(CCAL_FLOAT) && defined(CCAL_QINT)
 #error "CCAL_FLOAT and CCAL_QINT are both defined. Define only one numerical type."
#endif

#if !defined(CCAL_FLOAT) && !defined(CCAL_QINT)

/* Default to float if no numerical type is explicitly selected at build time. */
 #define CCAL_FLOAT
#endif

#ifdef CCAL_FLOAT
typedef float ccal_num_t;
#elif defined(CCAL_QINT)
typedef int32_t ccal_num_t;
#else
 #error "No valid numerical type is defined. Define either CCAL_FLOAT or CCAL_QINT."
#endif

#endif                                 /* RM_MOTOR_SHARED_CCAL_TYPES_H */
