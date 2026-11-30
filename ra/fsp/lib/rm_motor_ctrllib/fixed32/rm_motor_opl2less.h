/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_OPL2LESS_H
 #define RM_MOTOR_OPL2LESS_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
 #include "rm_motor_shared_ccal_types.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef enum  e_motor_mcsensor_less_switch
{
    MOTOR_MCSENSOR_LESS_SWITCH_DISABLE = 0, ///< Disable soft switching between open-loop mode and normal field oriented control mode
    MOTOR_MCSENSOR_LESS_SWITCH_ENABLE  = 1  ///< Enable soft switching between open-loop mode and normal field oriented control mode
} motor_mcsensor_less_switch_t;             // Deletion planned,RAMP

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

ccal_num_t rm_motor_opl2less_torque_current_calc(const motor_parameter_pu_t * p_motor,
                                                 ccal_num_t                   opl2less_sw_time,
                                                 ccal_num_t                   ol_id_ref,
                                                 ccal_num_t                   phase_err_rad_lpf);
ccal_num_t rm_motor_opl2less_iq_calc(ccal_num_t ed,
                                     ccal_num_t eq,
                                     ccal_num_t id,
                                     ccal_num_t torque_current,
                                     ccal_num_t phase_err);

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
 #ifdef __cplusplus
}
 #endif

#endif                                 // RM_MOTOR_OPL2LESS_H
