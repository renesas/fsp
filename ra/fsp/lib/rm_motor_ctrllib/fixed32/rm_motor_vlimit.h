/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_VLIMIT_H
 #define RM_MOTOR_VLIMIT_H

/***********************************************************************************************************************
 * Includes
 ***********************************************************************************************************************/
 #include "rm_motor_shared_ccal_types.h"

/***********************************************************************************************************************
 * Prototype definition
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

void rm_motor_voltage_limit(ccal_num_t * vd_ref, ccal_num_t * vq_ref, ccal_num_t va_max);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_VLIMIT_H */
