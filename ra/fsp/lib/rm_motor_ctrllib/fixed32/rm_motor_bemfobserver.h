/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_BEMFOBSERVER_H
 #define RM_MOTOR_BEMFOBSERVER_H

/*********************************************************************************************************************
 * Typedef definitions
 *********************************************************************************************************************/

 #ifdef CCAL_QINT
typedef struct st_motor_bemf_obs_axis
{
    ccal_num_t k_e_obs_1;              ///< BEMF observer gain 1
    ccal_num_t k_e_obs_2;              ///< BEMF observer gain 2
    ccal_num_t l_k_e_obs_1;            ///< Cached axis inductance multiplied by observer gain 1
    ccal_num_t k_e_obs_2_dt;           ///< Cached observer gain 2 multiplied by control period
    ccal_num_t dt_by_l;                ///< Cached control period divided by axis inductance
    ccal_num_t i_pre;                  ///< Previous value of current
    ccal_num_t i_est_pre;              ///< Previous value of estimated current
    ccal_num_t d_est;                  ///< Estimated voltage disturbance
    ccal_num_t d_est_pre;              ///< Previous value of voltage disturbance
    ccal_num_t d_est_limit;            ///< Integration limit value of voltage disturbance estimate
} motor_bemf_obs_axis_t;

typedef struct st_motor_bemf_observer
{
    float pu_elec_frequency;           ///< Electrical angular-frequency PU scale factor
    float pu_sf_res;                   ///< Resistance PU scale factor
    motor_parameter_pu_t * p_motor_pu; ///< Derived motor parameters for runtime cache generation
    ccal_num_t             dt;         ///< Control period
    motor_bemf_obs_axis_t  st_d_axis;  ///< D-axis observer
    motor_bemf_obs_axis_t  st_q_axis;  ///< Q-axis observer
} motor_bemf_observer_t;

typedef struct st_motor_pll_est
{
    ccal_num_t kp_est_speed;           ///< The proportional gain for PLL
    ccal_num_t ki_est_speed;           ///< The integral gain for PLL
    ccal_num_t i_est_speed;            ///< The integrator for PLL
    float      pu_pll_kp;              ///< Proportional gain in per-unit
    float      pu_pll_kidt;            ///< Integral gain in per-unit
    uint8_t    q_pll_kp;               ///< Q-format of proportional gain
    uint8_t    q_pll_kidt;             ///< Q-format of integral gain
    uint8_t    sar_kp_hi;              ///< Precalculated high shift for kp
    uint8_t    sar_kp_lo;              ///< Precalculated low shift for kp
    uint8_t    sar_ki;                 ///< Precalculated shift for ki
} motor_pll_est_t;
 #else

/*
 * Note: This is a temporary fix for the issue in which the mbd_build makefile builds all contents under the lib directory.
 * The fix is required until each project's makefile is modified to correctly select the appropriate folders using QINT and FLOAT. Once those changes are made, this workaround can be removed.
 */
typedef struct st_motor_bemf_obs_axis
{
    float f4_k_e_obs_1;                ///< BEMF observer gain 1
    float f4_k_e_obs_2;                ///< BEMF observer gain 2
    float f4_i_pre;                    ///< Previous value of current
    float f4_i_est_pre;                ///< Previous value of estimated current
    float f4_d_est;                    ///< Estimated voltage disturbance
    float f4_d_est_pre;                ///< Previous value of voltage disturbance
    float f4_d_est_limit;              ///< Integration limit value of voltage disturbance estimate
} motor_bemf_obs_axis_t;

typedef struct st_motor_bemf_observer
{
    float                 f4_dt;       ///< Control period
    motor_bemf_obs_axis_t st_d_axis;   ///< D-axis observer
    motor_bemf_obs_axis_t st_q_axis;   ///< Q-axis observer
} motor_bemf_observer_t;

typedef struct st_motor_pll_est
{
    float f4_kp_est_speed;             ///< The proportional gain for PLL
    float f4_ki_est_speed;             ///< The integral gain for PLL
    float f4_i_est_speed;              ///< The integrator for PLL
} motor_pll_est_t;
 #endif

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

void rm_motor_bemf_obs_observer(motor_bemf_observer_t * p_bemf_obs,
                                motor_parameter_pu_t  * p_motor_params,
                                ccal_num_t              vd_ref,
                                ccal_num_t              vq_ref,
                                ccal_num_t              id,
                                ccal_num_t              iq);

ccal_num_t rm_motor_bemf_obs_calc_d(motor_bemf_observer_t * p_bemf_obs,
                                    motor_parameter_pu_t  * p_motor_params,
                                    ccal_num_t              speed_rad,
                                    ccal_num_t              iq);

ccal_num_t rm_motor_bemf_obs_calc_q(motor_bemf_observer_t * p_bemf_obs,
                                    motor_parameter_pu_t  * p_motor_params,
                                    ccal_num_t              speed_rad,
                                    ccal_num_t              id);

void rm_motor_bemf_obs_gain_calc(motor_parameter_si_t  * p_motor,
                                 motor_bemf_observer_t * p_bemf_obs,
                                 float                   f4_e_obs_omega,
                                 float                   f4_e_obs_zeta,
                                 float                   f4_ctrl_period);

void rm_motor_bemf_obs_reset(motor_bemf_observer_t * p_bemf_obs);

void rm_motor_bemf_obs_pll(motor_pll_est_t * p_pll_est, ccal_num_t phase_err, ccal_num_t * p_speed);

void rm_motor_bemf_obs_pll_gain_calc(motor_pll_est_t * p_pll_est,
                                     float             f4_pll_est_omega,
                                     float             f4_pll_est_zeta,
                                     float             f4_ctrl_period);

void rm_motor_bemf_obs_pll_reset(motor_pll_est_t * p_pll_est);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_BEMFOBSERVER_H */
