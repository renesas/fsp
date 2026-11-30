/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_DECOUPLING_H
 #define RM_MOTOR_DECOUPLING_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
 #include "rm_motor_shared_ccal_types.h"

/***********************************************************************************************************************
 * Prototype definition
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

void rm_motor_decoupling(ccal_num_t                   id,
                         ccal_num_t                   iq,
                         ccal_num_t                   speed_rad,
                         ccal_num_t                 * vd_ref,
                         ccal_num_t                 * vq_ref,
                         const motor_parameter_pu_t * p_mtr);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_DECOUPLING_H */
