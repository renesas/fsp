/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_PI_GAIN_CALC_H
 #define RM_MOTOR_PI_GAIN_CALC_H

/***********************************************************************************************************************
 * Includes
 ***********************************************************************************************************************/
 #include "rm_motor_shared_ccal_types.h"
 #include "rm_motor_pi_control.h"

/***********************************************************************************************************************
 * Prototype definition
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

void rm_motor_pi_gain_calc(motor_parameter_si_t * st_motor,
                           motor_design_param_t * st_design_params,
                           pi_ctrl_t            * st_pi_id,
                           pi_ctrl_t            * st_pi_iq,
                           float                  f4_ctrl_period);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_PI_GAIN_CALC_H */
