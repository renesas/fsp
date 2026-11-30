/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_TRANSFORM_H
 #define RM_MOTOR_TRANSFORM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
 #include <stdint.h>
 #include "rm_motor_shared_ccal_types.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

void rm_motor_transform_uvw_dq_abs_trigo(const ccal_num_t   sin,
                                         const ccal_num_t   cos,
                                         const ccal_num_t * uvw,
                                         ccal_num_t       * dq);
void rm_motor_transform_dq_uvw_abs_trigo(const ccal_num_t   sin,
                                         const ccal_num_t   cos,
                                         const ccal_num_t * dq,
                                         ccal_num_t       * uvw);
void rm_motor_transform_sincos(const ccal_num_t angle, ccal_num_t * sin, ccal_num_t * cos);

 #ifdef __cplusplus
}
 #endif

#endif                                 // RM_MOTOR_TRANSFORM_H
