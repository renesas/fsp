/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_AF_OBSERVER_H
#define RM_MOTOR_AF_OBSERVER_H

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/
#define ANGLE_ARY_SIZE    (20)         /* Number of angle samples stored for speed estimation */

/*********************************************************************************************************************
 * Typedef definitions
 *********************************************************************************************************************/

typedef struct st_motor_af_observer
{
    float   f4_dt;                           ///< Control period
    float   f4_ia_est;                       ///< A-axis current (A)
    float   f4_ib_est;                       ///< B-axis current (A)
    float   f4_ra_est;                       ///< A-axis rotor flux (Wb)
    float   f4_rb_est;                       ///< B-axis rotor flux (Wb)
    float   f4_est_speed;                    ///< The estimated speed (rad/s)
    float   f4_adaptive_speed;               ///< The adaptive speed (rad/s)
    float   f4_ki_term;                      ///< The integral term of adaptive mechanism
    float   f4_acceleration;                 ///< The adaptive acceleration (rad/s^2)
    float   f4_ia_err;                       ///< The error of estimated A-axis current (A)
    float   f4_ib_err;                       ///< The error of estimated B-axis current (A)
    float   f4_e1;                           ///< The correction term for estimated A-axis current
    float   f4_e2;                           ///< The correction term for estimated B-axis current
    float   f4_e3;                           ///< The correction term for estimated A-axis rotor flux
    float   f4_e4;                           ///< The correction term for estimated B-axis rotor flux
    float   f4_ia_integral_term;             ///< The integral term for A-axis current
    float   f4_ib_integral_term;             ///< The integral term for B-axis current
    float   f4_ra_integral_term;             ///< The integral term for A-axis rotor flux
    float   f4_rb_integral_term;             ///< The integral term for B-axis rotor flux
    float   f4_model_err;                    ///< The model error of observer output
    float   f4_k;                            ///< The parameter of observer gain for parallel axis
    float   f4_k0;                           ///< The parameter of observer gain for orthogonal axis
    float   f4_k0_base;                      ///< The input parameter of k0 for calc the observer gain
    float   f4_af_obs_speed_coeff_lpf_omega; ///< The cut-off frequency of LPF for k0 (rad/s)
    float   f4_wac;                          ///< The cut-off frequency of adaptive mechanism (rad/s)
    float   f4_g1;                           ///< The observer gain g1
    float   f4_g2;                           ///< The observer gain g2
    float   f4_g3;                           ///< The observer gain g3
    float   f4_g4;                           ///< The observer gain g4
    float   f4_va;                           ///< A-axis input voltage for observer (V)
    float   f4_vb;                           ///< B-axis input voltage for observer (V)
    float   f4_angle_est;                    ///< The estimated angle (rad)
    float   f4_angle_table[ANGLE_ARY_SIZE];  ///< The angle table for calculating estimated speed
    float   f4_ref_speed_rad;                ///< The reference speed (electric) (rad/s)
    float   f4_af_obs_speed_limit_for_gain;  ///< Limit speed of stable k0 = k (rad/s)
    float   f4_af_obs_speed_limit_for_model; ///< Limit speed of adaptive speed used in gain calculation (rad/s)
    uint8_t u1_speed_table_full_flag;        ///< The flag indicating whether the table is full
    uint8_t u1_angle_table_index;            ///< The index of angle table
    uint8_t u1_fc_div_fs;                    ///< (current control frequency ÷ speed control frequency)
    uint8_t u1_ctrl_on;                      ///< The flag for controlling AFO (ON/OFF)
} motor_af_observer_t;

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
void rm_motor_af_obs_init(motor_af_observer_t * p_af_obs);

void rm_motor_af_obs_reset(motor_af_observer_t * p_af_obs);

void rm_motor_af_obs_observer(motor_af_observer_t    * p_af_obs,
                              motor_parameter_ramp_t * p_motor_params,
                              float                    f4_va_ref,
                              float                    f4_vb_ref,
                              float                    f4_ia,
                              float                    f4_ib);

void rm_motor_af_obs_gain_calc(motor_af_observer_t * p_af_obs, motor_parameter_ramp_t * p_motor_params);

void rm_motor_af_obs_correction_term_calc(motor_af_observer_t * p_af_obs);

void rm_motor_af_obs_solve(motor_af_observer_t * p_af_obs, motor_parameter_ramp_t * p_motor_params);

void rm_motor_af_obs_est_iaib_err_calc(motor_af_observer_t * p_af_obs, float f4_ia, float f4_ib);

void rm_motor_af_obs_est_model_err_calc(motor_af_observer_t * p_af_obs);

void rm_motor_af_obs_ref_vol_save(motor_af_observer_t * p_af_obs, float f4_va, float f4_vb);

void rm_motor_af_obs_calc_adaptive_speed(motor_af_observer_t * p_af_obs, motor_parameter_ramp_t * p_motor_params);

void rm_motor_af_obs_calc_est_angle(motor_af_observer_t * p_af_obs);

void rm_motor_af_obs_calc_est_speed(motor_af_observer_t * p_af_obs, float f4_theta_input);

float rm_motor_af_obs_time_derivative_theta(float f4_theta_old, float f4_theta_input, float f4_dt);

void rm_motor_af_obs_gain_parameter_update(motor_parameter_ramp_t * p_motor,
                                           motor_af_observer_t    * p_af_obs,
                                           float                    f4_af_obs_ref_coeff,
                                           float                    f4_af_obs_speed_coeff,
                                           float                    f4_af_obs_mech_speed_limit_for_gain,
                                           float                    f4_af_obs_mech_speed_limit_for_model,
                                           float                    f4_af_obs_adaptive_omega,
                                           float                    f4_af_obs_speed_coeff_lpf_omega,
                                           uint8_t                  u1_af_obs_fc_div_fs,
                                           float                    f4_ctrl_period);

void rm_motor_af_obs_flux_set(motor_af_observer_t    * p_af_obs,
                              motor_parameter_ramp_t * p_motor_params,
                              const float              f4_angle);

#endif                                 /* RM_MOTOR_AF_OBSERVER_H */
