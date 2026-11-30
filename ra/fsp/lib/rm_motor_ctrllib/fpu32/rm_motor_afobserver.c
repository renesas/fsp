/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include <stdint.h>
#include "rm_motor_fundlib.h"
#include "rm_motor_filter.h"
#include "rm_motor_afobserver.h"

/***********************************************************************************************************************
 * @brief Set the AFO state initial variables.
 *
 * This function initialize the internal state variables of the Adaptive Flux Observer (AFO)
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_init (motor_af_observer_t * p_af_obs)
{
    rm_motor_af_obs_reset(p_af_obs);
}                                      /* End of function rm_motor_af_obs_init */

/***********************************************************************************************************************
 * @brief Reset the AFO state variables (excluding gains and limiters).
 *
 * This function resets the internal state variables of the Adaptive Flux Observer,
 * including previous current, estimated current, and estimated rotor flux for both the a-axis
 * and b-axis. The observer gains and limiters are not affected by this reset.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_reset (motor_af_observer_t * p_af_obs)
{
    uint8_t u1_counter = 0;

    p_af_obs->f4_e1               = 0.0F;
    p_af_obs->f4_e2               = 0.0F;
    p_af_obs->f4_e3               = 0.0F;
    p_af_obs->f4_e4               = 0.0F;
    p_af_obs->f4_ia_integral_term = 0.0F;
    p_af_obs->f4_ib_integral_term = 0.0F;
    p_af_obs->f4_ra_integral_term = 0.0F;
    p_af_obs->f4_rb_integral_term = 0.0F;
    p_af_obs->f4_est_speed        = 0.0F;
    p_af_obs->f4_adaptive_speed   = 0.0F;
    p_af_obs->f4_acceleration     = 0.0F;
    p_af_obs->f4_ki_term          = 0.0F;
    p_af_obs->f4_g1               = 0.0F;
    p_af_obs->f4_g2               = 0.0F;
    p_af_obs->f4_g3               = 0.0F;
    p_af_obs->f4_g4               = 0.0F;
    p_af_obs->f4_ia_err           = 0.0F;
    p_af_obs->f4_ib_err           = 0.0F;
    p_af_obs->f4_ia_est           = 0.0F;
    p_af_obs->f4_ib_est           = 0.0F;
    p_af_obs->f4_model_err        = 0.0F;
    p_af_obs->f4_ra_est           = 0.0F;
    p_af_obs->f4_rb_est           = 0.0F;
    p_af_obs->f4_va               = 0.0F;
    p_af_obs->f4_vb               = 0.0F;
    p_af_obs->f4_angle_est        = 0.0F;

    p_af_obs->f4_ref_speed_rad         = 0.0F;
    p_af_obs->u1_angle_table_index     = 0;
    p_af_obs->u1_speed_table_full_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_af_obs->u1_ctrl_on               = MOTOR_FUNDLIB_FLAG_CLEAR;

    for (u1_counter = 0; u1_counter < p_af_obs->u1_fc_div_fs; u1_counter++)
    {
        p_af_obs->f4_angle_table[u1_counter] = 0.0F;
    }
}                                      /* End of function rm_motor_af_obs_reset */

/***********************************************************************************************************************
 * @brief Estimate rotor flux and angle on the ab-axis using the AFO.
 *
 * This function estimates the rotor flux on both the a-axis and b-axis of the motor using the Adaptive Flux Observer(AFO)
 * algorithm. It updates the internal state of the observer based on the provided
 * voltage references and detected currents. The estimation is performed for both a and b axes by calculating the
 * estimated current and rotor flux, updating the observer state variables.
 *
 * @param[in,out] p_af_obs     Pointer to the AFO structure.
 * @param[in]     p_motor_params Pointer to the motor parameter structure.
 * @param[in]     f4_va_ref    a-axis voltage reference.
 * @param[in]     f4_vb_ref    b-axis voltage reference.
 * @param[in]     f4_ia        a-axis detected current.
 * @param[in]     f4_ib        b-axis detected current.
 *
 * @return        None.
 ***********************************************************************************************************************/
void rm_motor_af_obs_observer (motor_af_observer_t    * p_af_obs,
                               motor_parameter_ramp_t * p_motor_params,
                               float                    f4_va_ref,
                               float                    f4_vb_ref,
                               float                    f4_ia,
                               float                    f4_ib)
{
    /* 1st step : Calculate the observer gain */
    rm_motor_af_obs_gain_calc(p_af_obs, p_motor_params);

    /* 2nd step : Calculate the Correction term */
    rm_motor_af_obs_correction_term_calc(p_af_obs);

    /* 3rd step : Solve flux observer */
    rm_motor_af_obs_solve(p_af_obs, p_motor_params);

    /* 4th step : Calculate the error of estimate current */
    rm_motor_af_obs_est_iaib_err_calc(p_af_obs, f4_ia, f4_ib);

    /* 5th step : Calculate the error of observer output */
    rm_motor_af_obs_est_model_err_calc(p_af_obs);

    /* 6th step : Save the reference voltage */
    rm_motor_af_obs_ref_vol_save(p_af_obs, f4_va_ref, f4_vb_ref);

    /* 7th step : Adjust speed to actual speed for observer system matrix */
    rm_motor_af_obs_calc_adaptive_speed(p_af_obs, p_motor_params);

    /* 8th step : Calculate the angle of motor */
    rm_motor_af_obs_calc_est_angle(p_af_obs);

    /* 9th step : Calculate the estimated speed of motor */
    rm_motor_af_obs_calc_est_speed(p_af_obs, p_af_obs->f4_angle_est);
}                                      /* End of function rm_motor_af_obs_observer */

/***********************************************************************************************************************
 * @brief Calculate observer gains used in AFO.
 *
 * This function computes the AFO gains based on the supplied motor parameters,
 * observer design values (two coefficients), and control period.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 * @param[in]     p_motor_params Pointer to the motor parameter structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_gain_calc (motor_af_observer_t * p_af_obs, motor_parameter_ramp_t * p_motor_params)
{
    float f4_k              = p_af_obs->f4_k;
    float f4_R              = p_motor_params->f4_mtr_r;
    float f4_Ld             = p_motor_params->f4_mtr_ld;
    float f4_Lq             = p_motor_params->f4_mtr_lq;
    float f4_adaptive_speed = p_af_obs->f4_adaptive_speed;
    float f4_L              = (f4_Ld + f4_Lq) * 0.5F;
    float f4_dt             = p_af_obs->f4_dt;

    float f4_k0_base                      = p_af_obs->f4_k0_base;
    float f4_k0_lpf_omega                 = p_af_obs->f4_af_obs_speed_coeff_lpf_omega;
    float f4_ref_speed_rad                = p_af_obs->f4_ref_speed_rad;
    float f4_af_obs_speed_limit_for_gain  = p_af_obs->f4_af_obs_speed_limit_for_gain;
    float f4_af_obs_speed_limit_for_model = p_af_obs->f4_af_obs_speed_limit_for_model;
    float f4_k_in;
    float f4_k0;

    if (MOTOR_FUNDLIB_FLAG_SET == p_af_obs->u1_ctrl_on)
    {
        f4_k_in = f4_k0_base;

        if (fabsf(f4_ref_speed_rad) < f4_af_obs_speed_limit_for_gain)
        {
            f4_k_in = f4_k;
        }
    }
    else
    {
        f4_k_in = f4_k;
    }

    if (fabsf(f4_ref_speed_rad) < f4_af_obs_speed_limit_for_model)
    {
        f4_adaptive_speed = copysignf(f4_af_obs_speed_limit_for_model, f4_ref_speed_rad);
    }

    f4_k0           = rm_motor_filter_lpff(f4_k_in, p_af_obs->f4_k0, f4_dt * f4_k0_lpf_omega);
    p_af_obs->f4_k0 = f4_k0;

    p_af_obs->f4_g1 = (f4_k0 - 1.0F) * (f4_R / f4_L);
    p_af_obs->f4_g2 = (-1.0F) * (f4_k - 1.0F) * f4_adaptive_speed;
    p_af_obs->f4_g3 = (-1.0F) * f4_k0 * f4_R;
    p_af_obs->f4_g4 = f4_k * f4_L * f4_adaptive_speed;
}                                      /* End of function rm_motor_af_obs_gain_calc */

/***********************************************************************************************************************
 * @brief Calculate correction terms for each state values of AFO
 *
 * This function calculates correction the terms of AFO using observer gain, estimation error of current.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_correction_term_calc (motor_af_observer_t * p_af_obs)
{
    float f4_g1     = p_af_obs->f4_g1;
    float f4_g2     = p_af_obs->f4_g2;
    float f4_g3     = p_af_obs->f4_g3;
    float f4_g4     = p_af_obs->f4_g4;
    float f4_ia_err = p_af_obs->f4_ia_err;
    float f4_ib_err = p_af_obs->f4_ib_err;

    p_af_obs->f4_e1 = (f4_g1 * f4_ia_err) - (f4_g2 * f4_ib_err);
    p_af_obs->f4_e2 = (f4_g2 * f4_ia_err) + (f4_g1 * f4_ib_err);
    p_af_obs->f4_e3 = (f4_g3 * f4_ia_err) - (f4_g4 * f4_ib_err);
    p_af_obs->f4_e4 = (f4_g4 * f4_ia_err) + (f4_g3 * f4_ib_err);
}                                      /* End of function rm_motor_af_obs_correction_term_calc */

/***********************************************************************************************************************
 * @brief Solve AFO.
 *
 * This function integrate differential term and solve AFO.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 * @param[in]     p_motor_params Pointer to the motor parameter structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_solve (motor_af_observer_t * p_af_obs, motor_parameter_ramp_t * p_motor_params)
{
    float f4_adaptive_speed = p_af_obs->f4_adaptive_speed;
    float f4_ia_est         = p_af_obs->f4_ia_est;
    float f4_ib_est         = p_af_obs->f4_ib_est;
    float f4_ra_est         = p_af_obs->f4_ra_est;
    float f4_rb_est         = p_af_obs->f4_rb_est;
    float f4_va             = p_af_obs->f4_va;
    float f4_vb             = p_af_obs->f4_vb;
    float f4_dt             = p_af_obs->f4_dt;
    float f4_L              = (p_motor_params->f4_mtr_ld + p_motor_params->f4_mtr_lq) * 0.5F;
    float f4_R              = p_motor_params->f4_mtr_r;

    float f4_term1 = 0.0F;
    float f4_term2 = 0.0F;
    float f4_term3 = 0.0F;
    float f4_term4 = 0.0F;
    float f4_ia_est_new;
    float f4_ib_est_new;
    float f4_ra_est_new;
    float f4_rb_est_new;
    float f4_ra_est_rk2;
    float f4_rb_est_rk2;

    /* 1st step : Calculate the differential term */
    f4_term1 = ((-1.0F) * (f4_R / f4_L) * f4_ia_est) + (f4_adaptive_speed / f4_L * f4_rb_est);
    f4_term2 = ((-1.0F) * (f4_R / f4_L) * f4_ib_est) - (f4_adaptive_speed / f4_L * f4_ra_est);
    f4_term3 = (-1.0F) * f4_adaptive_speed * f4_rb_est;
    f4_term4 = f4_adaptive_speed * f4_ra_est;

    /* 2nd step : Add the input voltage term */
    f4_term1 += (f4_va / f4_L);
    f4_term2 += (f4_vb / f4_L);

    /* 3rd step : Add the correction term */
    f4_term1 -= p_af_obs->f4_e1;
    f4_term2 -= p_af_obs->f4_e2;
    f4_term3 -= p_af_obs->f4_e3;
    f4_term4 -= p_af_obs->f4_e4;

    /* 4th step : Integrate differential term */
    f4_ia_est_new = f4_ia_est + (f4_dt * 0.5F) * (f4_term1 + p_af_obs->f4_ia_integral_term);
    f4_ib_est_new = f4_ib_est + (f4_dt * 0.5F) * (f4_term2 + p_af_obs->f4_ib_integral_term);
    f4_ra_est_rk2 = f4_ra_est + (f4_dt * 0.5F) * f4_term3;
    f4_rb_est_rk2 = f4_rb_est + (f4_dt * 0.5F) * f4_term4;
    f4_term3      = (-1.0F) * f4_adaptive_speed * f4_rb_est_rk2;
    f4_term4      = f4_adaptive_speed * f4_ra_est_rk2;
    f4_term3     -= p_af_obs->f4_e3;
    f4_term4     -= p_af_obs->f4_e4;
    f4_ra_est_new = f4_ra_est + f4_dt * f4_term3;
    f4_rb_est_new = f4_rb_est + f4_dt * f4_term4;

    p_af_obs->f4_ia_integral_term = f4_term1;
    p_af_obs->f4_ib_integral_term = f4_term2;
    p_af_obs->f4_ra_integral_term = f4_term3;
    p_af_obs->f4_rb_integral_term = f4_term4;

    /* 5th step : Save state variables */
    p_af_obs->f4_ia_est = f4_ia_est_new;
    p_af_obs->f4_ib_est = f4_ib_est_new;
    p_af_obs->f4_ra_est = f4_ra_est_new;
    p_af_obs->f4_rb_est = f4_rb_est_new;
}                                      /* End of function rm_motor_af_obs_solve */

/***********************************************************************************************************************
 * @brief Calculate estimation error of current.
 *
 * This function calculate the estimation error between estimated current by AFO and detected current.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 * @param[in] f4_ia    Detected a-axis current
 * @param[in] f4_ib    Detected b-axis current
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_est_iaib_err_calc (motor_af_observer_t * p_af_obs, float f4_ia, float f4_ib)
{
    p_af_obs->f4_ia_err = p_af_obs->f4_ia_est - f4_ia;
    p_af_obs->f4_ib_err = p_af_obs->f4_ib_est - f4_ib;
}                                      /* End of function rm_motor_af_obs_est_iaib_err_calc */

/***********************************************************************************************************************
 * @brief Calculate model error of AFO.
 *
 * This function calculate the difference between motor model of AFO and actual motor
 * by using estimation error of current and estimated rotor flux.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_est_model_err_calc (motor_af_observer_t * p_af_obs)
{
    float f4_ia_err        = p_af_obs->f4_ia_err;
    float f4_ib_err        = p_af_obs->f4_ib_err;
    float f4_ra_est        = p_af_obs->f4_ra_est;
    float f4_rb_est        = p_af_obs->f4_rb_est;
    float f4_r_est_squared = (f4_ra_est * f4_ra_est) + (f4_rb_est * f4_rb_est);

    p_af_obs->f4_model_err = ((f4_ib_err * f4_ra_est) - (f4_ia_err * f4_rb_est)) / f4_r_est_squared;

    if (isnan(p_af_obs->f4_model_err))
    {
        p_af_obs->f4_model_err = 0.0F;
    }
}                                      /* End of function rm_motor_af_obs_est_model_err_calc */

/***********************************************************************************************************************
 * @brief Set reference ab-axis voltage for AFO.
 *
 * This function set reference ab-axis voltage for AFO for solving AFO.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 * @param[in] f4_va    Detected a-axis voltage
 * @param[in] f4_vb    Detected b-axis voltage
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_ref_vol_save (motor_af_observer_t * p_af_obs, float f4_va, float f4_vb)
{
    p_af_obs->f4_va = f4_va;
    p_af_obs->f4_vb = f4_vb;
}                                      /* End of function rm_motor_af_obs_ref_vol_save */

/***********************************************************************************************************************
 * @brief Calculate adaptive speed used in motor model of AFO.
 *
 * This function calculates the adaptive speed using the model error.
 * The model error is converted into the adaptive acceleration by adaptive mechanism (PI regulator),
 * and the adaptive speed is computed by integrating the adaptive acceleration.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 * @param[in]     p_motor_params Pointer to the motor parameter structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_calc_adaptive_speed (motor_af_observer_t * p_af_obs, motor_parameter_ramp_t * p_motor_params)
{
    float f4_wac    = p_af_obs->f4_wac;
    float f4_R      = p_motor_params->f4_mtr_r;
    float f4_k0     = p_af_obs->f4_k0;
    float f4_Ax_inv = sqrtf(f4_R * f4_R * f4_k0 * f4_k0);
    float f4_kp     = f4_wac * f4_Ax_inv;
    float f4_ki     = f4_kp * f4_wac / MOTOR_FUNDLIB_MULTIPLE_5;
    float f4_dt     = p_af_obs->f4_dt;

    float f4_kp_term = p_af_obs->f4_model_err * f4_kp;
    float f4_ki_tmp  = p_af_obs->f4_model_err * f4_ki * f4_dt;

    float f4_j         = p_motor_params->f4_mtr_j;
    float f4_irate     = p_motor_params->f4_mtr_nominal_current;
    float f4_phi       = p_motor_params->f4_mtr_m;
    float f4_pn        = (float) p_motor_params->u2_mtr_pp;
    float f4_accel_max = f4_phi * f4_pn * f4_pn * f4_irate * MOTOR_FUNDLIB_SQRT_3 / f4_j;

    float f4_refp = f4_kp_term;
    float f4_y;

    if (f4_refp >= f4_accel_max)
    {
        f4_refp = f4_accel_max;
    }
    else if (f4_refp <= -f4_accel_max)
    {
        f4_refp = -f4_accel_max;
    }
    else
    {
        /* Do nothing */
    }

    p_af_obs->f4_ki_term += f4_ki_tmp;
    f4_y                  = f4_refp + p_af_obs->f4_ki_term;
    if ((f4_y >= f4_accel_max) && (p_af_obs->f4_ki_term > 0.0F))
    {
        p_af_obs->f4_ki_term = f4_accel_max - f4_refp;
    }
    else if ((f4_y <= -f4_accel_max) && (p_af_obs->f4_ki_term < 0.0F))
    {
        p_af_obs->f4_ki_term = -f4_accel_max - f4_refp;
    }
    else
    {
        /* Do nothing */
    }

    p_af_obs->f4_acceleration    = f4_refp + p_af_obs->f4_ki_term;
    p_af_obs->f4_adaptive_speed += (p_af_obs->f4_acceleration * f4_dt);
}                                      /* End of function rm_motor_af_obs_calc_adaptive_speed */

/***********************************************************************************************************************
 * @brief Calculates estimated angle.
 *
 * This function calculates estimated angle from estimated rotor flux.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_calc_est_angle (motor_af_observer_t * p_af_obs)
{
    float f4_angle_est;
    float f4_ra_est = p_af_obs->f4_ra_est;
    float f4_rb_est = p_af_obs->f4_rb_est;

    float f4_sqrt_inv = sqrtf(1.0F / ((f4_ra_est * f4_ra_est) + (f4_rb_est * f4_rb_est)));
    float f4_sin      = f4_rb_est * f4_sqrt_inv;
    float f4_cos      = f4_ra_est * f4_sqrt_inv;

    f4_angle_est = atan2f(f4_sin, f4_cos);

    p_af_obs->f4_angle_est = f4_angle_est;
}                                      /* End of function rm_motor_af_obs_calc_est_angle */

/***********************************************************************************************************************
 * @brief Calculate estimated speed.
 *
 * This function calculates estimated speed by inputting estimated angle.
 *
 * @param[in,out] p_af_obs   Pointer to the AFO structure.
 * @param[in] f4_theta_input Estimated angle (radians)
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_calc_est_speed (motor_af_observer_t * p_af_obs, float f4_theta_input)
{
    float   f4_est_speed = 0.0F;
    float   f4_theta_old = 0.0F;
    uint8_t u1_index     = p_af_obs->u1_angle_table_index;
    uint8_t u1_fc_div_fs = p_af_obs->u1_fc_div_fs;

    float f4_dt_sc = (p_af_obs->f4_dt * (float) u1_fc_div_fs);

    if (MOTOR_FUNDLIB_FLAG_SET == p_af_obs->u1_speed_table_full_flag)
    {
        f4_theta_old = p_af_obs->f4_angle_table[u1_index];
        f4_est_speed = rm_motor_af_obs_time_derivative_theta(f4_theta_old, f4_theta_input, f4_dt_sc);
    }
    else
    {
        f4_est_speed = p_af_obs->f4_adaptive_speed;
    }

    /* Update table */
    p_af_obs->f4_angle_table[u1_index] = f4_theta_input;

    /* Increment table index */
    u1_index++;

    /* Judge whether table is full */
    if (u1_index > (u1_fc_div_fs - 1))
    {
        p_af_obs->u1_speed_table_full_flag = MOTOR_FUNDLIB_FLAG_SET;
        u1_index -= u1_fc_div_fs;
    }
    else
    {
        /* Do nothing */
    }

    /* Update table index */
    p_af_obs->u1_angle_table_index = u1_index;

    /* Update estimated speed */
    p_af_obs->f4_est_speed = f4_est_speed;
}                                      /* End of function rm_motor_af_obs_calc_est_speed */

/***********************************************************************************************************************
 * @brief get estimated speed by differentiating angle.
 *
 * This function differentiate estimated angle and get speed.
 *
 * @param[in] f4_theta_old   Old estimated angle.
 * @param[in] f4_theta_input Input estimated angle.
 * @param[in] f4_dt          Control period.
 *
 * @return estimated speed.
 ***********************************************************************************************************************/
float rm_motor_af_obs_time_derivative_theta (float f4_theta_old, float f4_theta_input, float f4_dt)
{
    float f4_tmp_delta_theta;
    float f4_delta_theta;
    float f4_est_speed;

    f4_tmp_delta_theta = (f4_theta_input - f4_theta_old);

    if (f4_tmp_delta_theta < -(MOTOR_FUNDLIB_TWOPI * 0.5F))
    {
        f4_theta_old = f4_theta_old - MOTOR_FUNDLIB_TWOPI;
    }
    else if (f4_tmp_delta_theta > (MOTOR_FUNDLIB_TWOPI * 0.5F))
    {
        f4_theta_old = f4_theta_old + MOTOR_FUNDLIB_TWOPI;
    }
    else
    {
        /* Do nothing */
    }

    f4_delta_theta = (f4_theta_input - f4_theta_old);

    f4_est_speed = f4_delta_theta / f4_dt;

    return f4_est_speed;
}                                      /* End of function rm_motor_af_obs_time_derivative_theta */

/***********************************************************************************************************************
 * @brief Update AFO parameters.
 *
 * This function updates parameters used in AFO.
 *
 * @param[in]  p_motor                          Pointer to the motor parameter structure.
 * @param[in,out] p_af_obs                      Pointer to the AFO structure.
 * @param[in]  f4_af_obs_ref_coeff              Coefficient for observer Gain related with resistance [-].
 * @param[in]  f4_af_obs_speed_coeff            Coefficient for observer Gain related with speed [-].
 * @param[in]  f4_af_obs_speed_limit_for_gain   Speed limit for speed coeff (rad/s).
 * @param[in]  f4_af_obs_speed_limit_for_model  Speed limit for speed in model (rad/s).
 * @param[in]  f4_af_obs_adaptive_omega         Cut-off frequency for adaptive speed (rad/s)
 * @param[in]  f4_af_obs_speed_coeff_lpf_omega  Cut-off frequency for speed coeff (rad/s)
 * @param[in]  u1_af_obs_fc_div_fs              Current cyclic freq divided by Speed cycle freq [-]
 * @param[in]  f4_ctrl_period                   Control period.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_gain_parameter_update (motor_parameter_ramp_t * p_motor,
                                            motor_af_observer_t    * p_af_obs,
                                            float                    f4_af_obs_ref_coeff,
                                            float                    f4_af_obs_speed_coeff,
                                            float                    f4_af_obs_mech_speed_limit_for_gain,
                                            float                    f4_af_obs_mech_speed_limit_for_model,
                                            float                    f4_af_obs_adaptive_omega,
                                            float                    f4_af_obs_speed_coeff_lpf_omega,
                                            uint8_t                  u1_af_obs_fc_div_fs,
                                            float                    f4_ctrl_period)
{
    p_af_obs->f4_k       = f4_af_obs_ref_coeff;
    p_af_obs->f4_k0_base = f4_af_obs_speed_coeff;
    p_af_obs->f4_af_obs_speed_limit_for_gain  = f4_af_obs_mech_speed_limit_for_gain * (float) p_motor->u2_mtr_pp;
    p_af_obs->f4_af_obs_speed_limit_for_model = f4_af_obs_mech_speed_limit_for_model * (float) p_motor->u2_mtr_pp;
    p_af_obs->f4_wac = f4_af_obs_adaptive_omega;
    p_af_obs->f4_af_obs_speed_coeff_lpf_omega = f4_af_obs_speed_coeff_lpf_omega;
    p_af_obs->u1_fc_div_fs = u1_af_obs_fc_div_fs;
    p_af_obs->f4_dt        = f4_ctrl_period;
}                                      /* End of function rm_motor_af_obs_gain_parameter_update */

/***********************************************************************************************************************
 * @brief Set rotor flux value.
 *
 * This function set rotor flux values into AFO by using input angle.
 *
 * @param[in,out] p_af_obs Pointer to the AFO structure.
 * @param[in]     p_motor_params Pointer to the motor parameter structure.
 * @param[in]     f4_angle Input angle.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_af_obs_flux_set (motor_af_observer_t    * p_af_obs,
                               motor_parameter_ramp_t * p_motor_params,
                               const float              f4_angle)
{
    float f4_m = p_motor_params->f4_mtr_m;

    p_af_obs->f4_ra_est = f4_m * cosf(f4_angle);
    p_af_obs->f4_rb_est = f4_m * sinf(f4_angle);
}                                      /* End of function rm_motor_af_obs_flux_set */
