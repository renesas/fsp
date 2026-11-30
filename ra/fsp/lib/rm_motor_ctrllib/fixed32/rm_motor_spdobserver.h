/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SPDOBSERVER_H
 #define RM_MOTOR_SPDOBSERVER_H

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
typedef struct st_motor_observer
{
    float                   pu_mech_frequency;     ///< Mechanical angular-speed PU scale factor
    ccal_num_t              speed_rad;             ///< speed observer output speed [rad/s] (mechanical)
    ccal_num_t              ref_torque;            ///< reference torque
    ccal_num_t              ref_pre_torque;        ///< previous value of reference torque
    ccal_num_t              ref_speed_rad;         ///< reference speed for sob [rad/s] (electrical)
    ccal_num_t              ref_pre_speed_rad;     ///< previous value of reference speed for sob [rad/s] (electrical)
    ccal_num_t              hpf_k1;                ///< HPF gain for sob
    ccal_num_t              hpf_k2;                ///< HPF gain for sob
    ccal_num_t              hpf_k3;                ///< HPF gain for sob
    ccal_num_t              k1;                    ///< K1 gain for sob
    ccal_num_t              k2;                    ///< K2 gain for sob
    ccal_num_t              hpf_ref_speed_rad;     ///< HPF output reference speed [rad/s]
    ccal_num_t              hpf_ref_pre_speed_rad; ///< previous value of HPF output reference speed [rad/s]
    float                   f4_hpf_omega;          ///< natural frequency for speed observer HPF
    motor_fundlib_2nd_lpf_t st_lpf;                ///< second order LPF structure
} motor_spdobserver_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

void       rm_motor_spdobserver_init(motor_spdobserver_t * p_sob);
void       rm_motor_spdobserver_reset(motor_spdobserver_t * p_sob);
ccal_num_t rm_motor_spdobserver(motor_spdobserver_t  * p_sob,
                                motor_parameter_pu_t * p_motor,
                                ccal_num_t             iq_ref,
                                ccal_num_t             speed_rad);
void rm_motor_spdobserver_gain_calc(motor_spdobserver_t * p_sob,
                                    float                 f4_observer_omega,
                                    float                 f4_observer_zeta,
                                    float                 f4_outer_ctrl_period);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_SPDOBSERVER_H */
