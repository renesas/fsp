/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SHARED_POS_SPEED_DATA_H
#define RM_MOTOR_SHARED_POS_SPEED_DATA_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_mc_lib.h"
#include "rm_motor_shared_ccal_types.h"
#if defined(CCAL_QINT)
 #include "rm_motor_shared_pu_param.h"
#endif

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* Structure of Position&Speed specific Interfaces*/

/* Structure of shared data from Position&Speed to inner loop */
typedef struct st_motor_shared_pos_speed_to_inner
{
    ccal_num_t i_d_ref_ow;             ///< d-axis current reference for open-loop control in QINT PU
    ccal_num_t i_q_ref_ow;             ///< q-axis current reference for open-loop control in QINT PU

    float    v_d_ref_inj;              ///< d-axis voltage reference for HFI (High-Frequency Injection)
    float    v_q_ref_inj;              ///< q-axis voltage reference for HFI, typically set to 0
    float    v_u_ref_ow;               ///< U-phase voltage reference for IPD (Initial Position Detection)
    float    v_v_ref_ow;               ///< V-phase voltage reference for IPD
    float    v_w_ref_ow;               ///< W-phase voltage reference for IPD
    uint8_t  mode_sensor;              ///< sensor mode specification for Motor Control (MC)
    uint32_t sensor_error_flag;        ///< Sensor error flag
} motor_shared_pos_speed_to_inner_t;

/* Structure of pointers for outer loop to MCSensor data*/
typedef struct st_motor_shared_outer_to_position_speed
{
    uint8_t    speed_pi_status_flag;   ///< pi status flag
    ccal_num_t speed_mech_ref_ctrl;    ///< Reference speed in QINT PU (mechanical, pre-pole-pair multiply)
} motor_shared_outer_to_position_speed_t;

/* Structure of pointers for inner loop to MCSensor data*/
typedef struct st_motor_shared_inner_to_position_speed_params
{
    ccal_num_t inner_control_period;              ///< Control Period (Inner-loop)[sec]
    ccal_num_t outer_control_period;              ///< Control Period (Outer-loop)[sec]
#ifdef CCAL_QINT
    motor_parameter_pu_t     * p_motor_params;    ///< Motor parameter Pointer (PU/Q, derived by L2)
    motor_parameter_si_t     * p_motor_params_si; ///< Motor parameter Pointer (SI source)
    motor_per_unit_parameter_t pu_param;          ///< PU normalization anchor
#else
    motor_parameter_ramp_t * p_motor_params;      ///< Motor parameter Pointer (fpu32)
#endif
    ccal_num_t i_u;                               ///< Motor phase u current [A]
    ccal_num_t i_v;                               ///< Motor phase v current [A]
    ccal_num_t i_w;                               ///< Motor phase w current [A]
} motor_shared_inner_to_position_speed_t;

/* Structure of pointers for inner loop and MCSensor data*/
typedef struct st_motor_shared_sensor_data_exchange
{
    motor_shared_pos_speed_to_inner_t     ** pp_out_extra_data; ///< pointers for MCSensor data to inner loop
    motor_shared_inner_to_position_speed_t * p_in_extra_data;   ///< pointers for inner loop to MCSensor data
#ifdef CCAL_QINT
    ccal_num_t ** pp_speed_el_out;                              ///< [CCAL_QINT] Output: inner ctrl receives sensor QINT speed pointer
    ccal_num_t ** pp_angle_el_out;                              ///< [CCAL_QINT] Output: inner ctrl receives sensor QINT angle pointer
#endif
} motor_shared_sensor_data_exchange_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

#endif                                 // RM_MOTOR_SHARED_POS_SPEED_DATA_H
