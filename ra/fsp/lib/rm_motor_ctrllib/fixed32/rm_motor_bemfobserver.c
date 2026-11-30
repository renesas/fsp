/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_fundlib.h"
#include "rm_motor_bemfobserver.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/
static void rm_motor_bemf_obs_set_gain(motor_bemf_observer_t * p_bemf_obs,
                                       float                   f4_dt,
                                       float                   f4_k1_d,
                                       float                   f4_k2_d,
                                       float                   f4_k1_q,
                                       float                   f4_k2_q);

static void rm_motor_bemf_obs_angle_speed_set_gain(motor_pll_est_t * p_pll_est, float f4_kp, float f4_ki);

static __attribute__((always_inline)) inline ccal_num_t rm_motor_bemf_obs_limit (ccal_num_t value, ccal_num_t limit)
{
    if (value > limit)
    {
        value = limit;
    }
    else if (value < -limit)
    {
        value = -limit;
    }

    return value;
}

/***********************************************************************************************************************
 * @brief Estimate voltage disturbance on the dq-axis using the BEMF observer.
 *
 * This function estimates the voltage disturbances on both the d-axis and q-axis of the motor using the Back
 * Electromotive Force (BEMF) observer algorithm. It updates the internal state of the observer based on the provided
 * voltage references and detected currents. The estimation is performed for both d and q axes by calculating the
 * estimated current and voltage disturbance, applying appropriate limits, and updating the observer state variables.
 *
 * @param[in,out] p_bemf_obs   Pointer to the BEMF observer structure.
 * @param[in]     f4_vd_ref    d-axis voltage reference.
 * @param[in]     f4_vq_ref    q-axis voltage reference.
 * @param[in]     f4_id        d-axis detected current.
 * @param[in]     f4_iq        q-axis detected current.
 *
 * @return        None.
 ***********************************************************************************************************************/
void rm_motor_bemf_obs_observer (motor_bemf_observer_t * p_bemf_obs,
                                 motor_parameter_pu_t  * p_motor_params,
                                 ccal_num_t              vd_ref,
                                 ccal_num_t              vq_ref,
                                 ccal_num_t              id,
                                 ccal_num_t              iq)
{
    ccal_num_t              temp0;
    ccal_num_t              temp1;
    ccal_num_t              r;
    motor_bemf_obs_axis_t * paxis;

    /***************************************/
    /* Estimate d-axis voltage disturbance */
    /***************************************/
    paxis = &(p_bemf_obs->st_d_axis);
    r     = p_motor_params->mtr_r;

    /* Estimate d-axis current */
    temp0  = (paxis->i_pre - paxis->i_est_pre);
    temp1  = paxis->l_k_e_obs_1;
    temp0  = CCAL_MUL(temp0, temp1, MTR_Q_CURRENT + MTR_Q_INDUCTANCE - MTR_Q_VOLTAGE);
    temp0 -= CCAL_MUL(paxis->i_est_pre, r, MTR_Q_CURRENT + MTR_Q_RESISTANCE - MTR_Q_VOLTAGE);
    temp0 += (vd_ref + paxis->d_est_pre);
    temp1  = paxis->dt_by_l;
    temp0  = CCAL_MUL(temp0, temp1, MTR_Q_VOLTAGE + MTR_Q_RECIR - MTR_Q_CURRENT);
    temp0 += paxis->i_est_pre;

    /* limitation */
    temp0 = rm_motor_bemf_obs_limit(temp0, paxis->d_est_limit);

    /* Store estimated current */
    paxis->i_est_pre = temp0;

    /* Estimate d-axis voltage disturbance */
    temp0  = id - temp0;
    temp1  = paxis->k_e_obs_2_dt;
    temp0  = CCAL_MUL(temp0, temp1, MTR_Q_CURRENT + MTR_Q_INDUCTANCE - MTR_Q_VOLTAGE);
    temp0 += paxis->d_est_pre;

    paxis->d_est = temp0;

    /* Store estimated voltage disturbance */
    paxis->d_est_pre = temp0;

    /* Store current */
    paxis->i_pre = id;

    /***************************************/
    /* Estimate q-axis voltage disturbance */
    /***************************************/
    paxis = &(p_bemf_obs->st_q_axis);

    /* Estimate q-axis current */
    temp0  = (paxis->i_pre - paxis->i_est_pre);
    temp1  = paxis->l_k_e_obs_1;
    temp0  = CCAL_MUL(temp0, temp1, MTR_Q_CURRENT + MTR_Q_INDUCTANCE - MTR_Q_VOLTAGE);
    temp0 -= CCAL_MUL(paxis->i_est_pre, r, MTR_Q_CURRENT + MTR_Q_RESISTANCE - MTR_Q_VOLTAGE);
    temp0 += (vq_ref + paxis->d_est_pre);
    temp1  = paxis->dt_by_l;
    temp0  = CCAL_MUL(temp0, temp1, MTR_Q_VOLTAGE + MTR_Q_RECIR - MTR_Q_CURRENT);
    temp0 += paxis->i_est_pre;

    /* limitation */
    temp0 = rm_motor_bemf_obs_limit(temp0, paxis->d_est_limit);

    /* Store estimated current */
    paxis->i_est_pre = temp0;

    /* Estimate q-axis voltage disturbance */
    temp0  = iq - temp0;
    temp1  = paxis->k_e_obs_2_dt;
    temp0  = CCAL_MUL(temp0, temp1, MTR_Q_CURRENT + MTR_Q_INDUCTANCE - MTR_Q_VOLTAGE);
    temp0 += paxis->d_est_pre;

    paxis->d_est = temp0;

    /* Store estimated voltage disturbance */
    paxis->d_est_pre = temp0;

    /* Store current */
    paxis->i_pre = iq;
}                                      /* End of function rm_motor_estimate_bemf_observer */

/***********************************************************************************************************************
 * @brief Calculate d-axis Back Electromotive Force (BEMF).
 *
 * This function computes the d-axis BEMF based on the current motor speed and the detected q-axis current.
 * It uses the motor parameters from the BEMF observer structure, specifically the q-axis inductance and
 * the previously estimated d-axis voltage disturbance.
 *
 * @param[in]  p_bemf_obs    Pointer to the BEMF observer structure.
 * @param[in]  f4_speed_rad  Motor speed in radians per second.
 * @param[in]  f4_iq         Detected q-axis current.
 *
 * @return     D-axis BEMF value.
 ***********************************************************************************************************************/
ccal_num_t rm_motor_bemf_obs_calc_d (motor_bemf_observer_t * p_bemf_obs,
                                     motor_parameter_pu_t  * p_motor_params,
                                     ccal_num_t              speed_rad,
                                     ccal_num_t              iq)
{
    ccal_num_t temp;
    ccal_num_t flux_lqiq;

    flux_lqiq = CCAL_MUL(p_motor_params->mtr_lq, iq, MTR_Q_INDUCTANCE + MTR_Q_CURRENT - MTR_Q_VOLTAGE);
    temp      = CCAL_MUL(speed_rad, flux_lqiq, MTR_Q_AFREQ_ELEC + MTR_Q_VOLTAGE - MTR_Q_VOLTAGE);
    temp     -= p_bemf_obs->st_d_axis.d_est;

    return temp;
}                                      /* End of function rm_motor_estimate_bemf_calc_d */

/***********************************************************************************************************************
 * @brief Calculate q-axis Back Electromotive Force (BEMF).
 *
 * This function computes the q-axis BEMF based on the current motor speed and the detected d-axis current.
 * It uses the motor parameters from the BEMF observer structure, specifically the d-axis inductance and
 * the previously estimated q-axis voltage disturbance.
 *
 * @param[in]  p_bemf_obs    Pointer to the BEMF observer structure.
 * @param[in]  f4_speed_rad  Motor speed in radians per second.
 * @param[in]  f4_id         Detected d-axis current.
 *
 * @return     Q-axis BEMF value.
 ***********************************************************************************************************************/
ccal_num_t rm_motor_bemf_obs_calc_q (motor_bemf_observer_t * p_bemf_obs,
                                     motor_parameter_pu_t  * p_motor_params,
                                     ccal_num_t              speed_rad,
                                     ccal_num_t              id)
{
    ccal_num_t temp;
    ccal_num_t flux_ldid;

    flux_ldid = CCAL_MUL(p_motor_params->mtr_ld, id, MTR_Q_INDUCTANCE + MTR_Q_CURRENT - MTR_Q_VOLTAGE);
    temp      = CCAL_MUL(speed_rad, -flux_ldid, MTR_Q_AFREQ_ELEC + MTR_Q_VOLTAGE - MTR_Q_VOLTAGE);
    temp     -= p_bemf_obs->st_q_axis.d_est;

    return temp;
}                                      /* End of function rm_motor_estimate_bemf_calc_q */

/***********************************************************************************************************************
 * @brief Reset the BEMF observer state variables (excluding gains and limiters).
 *
 * This function resets the internal state variables of the Back Electromotive Force (BEMF) observer,
 * including previous current, estimated current, and voltage disturbance values for both the d-axis
 * and q-axis. The observer gains and limiters are not affected by this reset.
 *
 * @param[in] p_bemf_obs Pointer to the BEMF observer structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_bemf_obs_reset (motor_bemf_observer_t * p_bemf_obs)
{
    p_bemf_obs->st_d_axis.k_e_obs_1 = CCAL_ZERO;
    p_bemf_obs->st_d_axis.k_e_obs_2 = CCAL_ZERO;
    p_bemf_obs->st_d_axis.i_pre     = CCAL_ZERO;
    p_bemf_obs->st_d_axis.i_est_pre = CCAL_ZERO;
    p_bemf_obs->st_d_axis.d_est     = CCAL_ZERO;
    p_bemf_obs->st_d_axis.d_est_pre = CCAL_ZERO;
    p_bemf_obs->st_q_axis.k_e_obs_1 = CCAL_ZERO;
    p_bemf_obs->st_q_axis.k_e_obs_2 = CCAL_ZERO;
    p_bemf_obs->st_q_axis.i_pre     = CCAL_ZERO;
    p_bemf_obs->st_q_axis.i_est_pre = CCAL_ZERO;
    p_bemf_obs->st_q_axis.d_est     = CCAL_ZERO;
    p_bemf_obs->st_q_axis.d_est_pre = CCAL_ZERO;
}                                      /* End of function rm_motor_estimate_bemf_obs_reset */

/***********************************************************************************************************************
 * @brief Build BEMF observer runtime caches from generated coefficients and motor parameters.
 *
 * @param[in]     p_motor     Pointer to the runtime motor parameters.
 * @param[in,out] p_bemf_obs Pointer to the BEMF observer structure containing generated coefficients.
 *
 * @return     None
 ***********************************************************************************************************************/
void rm_motor_bemf_obs_gain_calc (motor_parameter_si_t  * p_motor,
                                  motor_bemf_observer_t * p_bemf_obs,
                                  float                   f4_e_obs_omega,
                                  float                   f4_e_obs_zeta,
                                  float                   f4_ctrl_period)
{
    float f4_omega_rad;
    float f4_omega_rad_square;
    float f4_r_div_ld;
    float f4_k_ed_obs_1;
    float f4_k_ed_obs_2;
    float f4_k_eq_obs_1;
    float f4_k_eq_obs_2;
    float f4_mtr_ld = p_motor->f4_mtr_ld;
    float f4_mtr_lq = p_motor->f4_mtr_lq;
    float f4_mtr_r  = p_motor->f4_mtr_r;
    motor_parameter_pu_t * p_motor_pu = p_bemf_obs->p_motor_pu;

    /***** BEMF observer gain *****/
    f4_omega_rad        = MOTOR_FUNDLIB_TWOPI * f4_e_obs_omega;
    f4_omega_rad_square = f4_omega_rad * f4_omega_rad;
    f4_r_div_ld         = f4_mtr_r / f4_mtr_ld;
    f4_k_ed_obs_1       = (MOTOR_FUNDLIB_MULTIPLE_2 * (f4_e_obs_zeta * f4_omega_rad)) - f4_r_div_ld;
    f4_k_ed_obs_2       = f4_omega_rad_square * f4_mtr_ld;
    f4_r_div_ld         = f4_mtr_r / f4_mtr_lq;
    f4_k_eq_obs_1       = (MOTOR_FUNDLIB_MULTIPLE_2 * (f4_e_obs_zeta * f4_omega_rad)) - f4_r_div_ld;
    f4_k_eq_obs_2       = f4_omega_rad_square * f4_mtr_lq;

    /* Set gains */
    rm_motor_bemf_obs_set_gain(p_bemf_obs, f4_ctrl_period, f4_k_ed_obs_1, f4_k_ed_obs_2, f4_k_eq_obs_1, f4_k_eq_obs_2);

    p_bemf_obs->st_d_axis.dt_by_l = CCAL_DIV(p_bemf_obs->dt,
                                             p_motor_pu->mtr_ld,
                                             MTR_Q_RECIR + MTR_Q_INDUCTANCE - MTR_Q_CTRL_TIME);
    p_bemf_obs->st_q_axis.dt_by_l = CCAL_DIV(p_bemf_obs->dt,
                                             p_motor_pu->mtr_lq,
                                             MTR_Q_RECIR + MTR_Q_INDUCTANCE - MTR_Q_CTRL_TIME);
    p_bemf_obs->st_d_axis.l_k_e_obs_1 =
        CCAL_MUL(p_motor_pu->mtr_ld,
                 p_bemf_obs->st_d_axis.k_e_obs_1,
                 MTR_Q_INDUCTANCE + MTR_Q_BEMF_GAIN - MTR_Q_INDUCTANCE);
    p_bemf_obs->st_q_axis.l_k_e_obs_1 =
        CCAL_MUL(p_motor_pu->mtr_lq,
                 p_bemf_obs->st_q_axis.k_e_obs_1,
                 MTR_Q_INDUCTANCE + MTR_Q_BEMF_GAIN - MTR_Q_INDUCTANCE);
    p_bemf_obs->st_d_axis.k_e_obs_2_dt =
        CCAL_MUL(p_bemf_obs->st_d_axis.k_e_obs_2, p_bemf_obs->dt, MTR_Q_CTRL_TIME + MTR_Q_BEMF_GAIN - MTR_Q_INDUCTANCE);
    p_bemf_obs->st_q_axis.k_e_obs_2_dt =
        CCAL_MUL(p_bemf_obs->st_q_axis.k_e_obs_2, p_bemf_obs->dt, MTR_Q_CTRL_TIME + MTR_Q_BEMF_GAIN - MTR_Q_INDUCTANCE);

    /* Limit calculation */
    p_bemf_obs->st_d_axis.d_est_limit = p_motor_pu->mtr_nominal_current;
    p_bemf_obs->st_q_axis.d_est_limit = p_motor_pu->mtr_nominal_current;
}                                      /* End of function rm_motor_bemf_obs_runtime_cache_set */

/***********************************************************************************************************************
 * @brief Calculates the motor electrical speed using a Phase-Locked Loop (PLL) based on the phase error.
 *
 * This function updates the speed estimation using a PLL algorithm. It takes the input phase error between
 * the estimated and actual rotor electrical angles, and applies the proportional-integral (PI) control
 * using the PLL estimator gains to compute the new estimated speed. The integral component is accumulated
 * in the estimator structure, and the result is stored in the provided speed pointer.
 *
 * @param[in,out] p_pll_est   Pointer to the PLL estimator structure.
 * @param[in]     f4_phase_err Estimated phase error (radians).
 * @param[out]    p_f4_speed   Pointer to store the computed electrical speed (rad/s).
 *
 * @return        None
 ***********************************************************************************************************************/
void rm_motor_bemf_obs_pll (motor_pll_est_t * p_pll_est, ccal_num_t phase_err, ccal_num_t * p_speed)
{
    ccal_num_t temp_err;
    ccal_num_t temp_kp;
    ccal_num_t temp_ki;

    temp_err = -phase_err;

    /* Speed calculation*/
    temp_kp = (temp_err >> p_pll_est->sar_kp_hi) * (p_pll_est->kp_est_speed >> p_pll_est->sar_kp_lo);

    temp_ki = ((temp_err >> MTR_Q_PLL_ERR_PRESHIFT) * p_pll_est->ki_est_speed) >> p_pll_est->sar_ki;

    p_pll_est->i_est_speed += temp_ki;
    *p_speed                = temp_kp + p_pll_est->i_est_speed;
}                                      /* End of function rm_motor_estimate_speed_pll */

// Replace initialization with a fixed generated configuration value

/***********************************************************************************************************************
 * @brief Calculates and sets PLL estimator gains for motor electrical speed estimation.
 *
 * This function computes the proportional and integral gains for the Phase-Locked Loop (PLL) speed estimator
 * based on the provided design parameters (natural frequency and damping ratio) and control period.
 * The calculated gains are then set in the PLL estimator structure.
 *
 * note:This function is only called during initialization, so its effect on speed improvement is minimal.
 * Furthermore, it cannot output values ​​without a float,
 * so we will avoid unnecessarily converting to fixed-point numbers.
 * If you still choose to do so, do so with caution.
 *
 * @param[in]  p_design_params Pointer to the structure containing PLL design parameters.
 * @param[in]  p_pll_est       Pointer to the PLL estimator structure.
 * @param[in]  f4_ctrl_period  Control period (seconds).
 *
 * @return     None
 ***********************************************************************************************************************/
void rm_motor_bemf_obs_pll_gain_calc (motor_pll_est_t * p_pll_est,
                                      float             f4_pll_est_omega,
                                      float             f4_pll_est_zeta,
                                      float             f4_ctrl_period)
{
    float f4_temp0;
    float f4_kp_speed_estimation;
    float f4_ki_speed_estimation;

    /***** PLL Speed estimate loop gain *****/
    f4_temp0               = MOTOR_FUNDLIB_TWOPI * f4_pll_est_omega;
    f4_kp_speed_estimation = MOTOR_FUNDLIB_MULTIPLE_2 * (f4_temp0 * f4_pll_est_zeta);
    f4_ki_speed_estimation = (f4_temp0 * f4_temp0) * f4_ctrl_period;

    /* Set gains */
    rm_motor_bemf_obs_angle_speed_set_gain(p_pll_est, f4_kp_speed_estimation, f4_ki_speed_estimation);
}                                      /* End of function rm_motor_estimate_speed_gain_calc */

/***********************************************************************************************************************
 * @brief Resets the integral component of the PLL speed estimator.
 *
 * This function sets the integral term of the PLL estimator to zero, effectively resetting the accumulated
 * error in speed estimation. It does not modify any gains or limiter settings in the PLL estimator structure.
 *
 * @param[in,out] p_pll_est Pointer to the PLL estimator structure to reset.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_bemf_obs_pll_reset (motor_pll_est_t * p_pll_est)
{
    p_pll_est->i_est_speed = CCAL_ZERO;
}                                      /* End of function rm_motor_estimate_speed_reset */

/***********************************************************************************************************************
 * @brief Sets the Back Electromotive Force (BEMF) observer gains for d-axis and q-axis.
 *
 * This function assigns the control period and observer gains for both the d-axis and q-axis in the BEMF observer
 * structure. These gains are used for BEMF estimation in field-oriented control of motors.
 *
 * @param[in,out] p_bemf_obs Pointer to the BEMF observer structure to configure.
 * @param[in]     f4_dt      Control period (seconds).
 * @param[in]     f4_k1_d    Observer gain 1 for d-axis.
 * @param[in]     f4_k2_d    Observer gain 2 for d-axis.
 * @param[in]     f4_k1_q    Observer gain 1 for q-axis.
 * @param[in]     f4_k2_q    Observer gain 2 for q-axis.
 *
 * @return        None
 ***********************************************************************************************************************/
static void rm_motor_bemf_obs_set_gain (motor_bemf_observer_t * p_bemf_obs,
                                        float                   f4_dt,
                                        float                   f4_k1_d,
                                        float                   f4_k2_d,
                                        float                   f4_k1_q,
                                        float                   f4_k2_q)
{
    /* Setup control period */

    /* (2) The observer integrates in the per-unit (PU) system, so the time step must be expressed as PU time
     * (t / t_base = t / PU_SF_AFREQ = t * PU_BASE_FREQ_Hz). The shared ccal control period is passed in as raw
     * SI seconds (kept that way for the PLL integral-gain design in rm_motor_bemf_obs_pll_gain_calc), so convert
     * it here. With PU time, the current-estimate term v_pu*(dt/L_pu) and the disturbance term i_pu*(k2*dt) both
     * resolve to PU. (Raw SI dt made the current-estimate increment ~PU_BASE_FREQ_Hz too small.) */
    p_bemf_obs->dt = FIX_fromfloat(f4_dt / p_bemf_obs->pu_elec_frequency, MTR_Q_CTRL_TIME);

    /* Setup gains */

    /* (3) The observer design gains are in SI units and must be converted to the PU system before quantization:
     *   k_e_obs_1 [1/s]   (angular-frequency-like term)  -> * PU_SF_AFREQ
     *   k_e_obs_2 [ohm/s] (impedance-rate term)          -> * PU_SF_AFREQ * (PU_SF_VOLTAGE / PU_SF_CURRENT)
     * where (PU_SF_VOLTAGE / PU_SF_CURRENT) is the resistance scale factor. */
    p_bemf_obs->st_d_axis.k_e_obs_1 =
        FIX_fromfloat(f4_k1_d * p_bemf_obs->pu_elec_frequency, MTR_Q_BEMF_GAIN);
    p_bemf_obs->st_d_axis.k_e_obs_2 =
        FIX_fromfloat(f4_k2_d * p_bemf_obs->pu_elec_frequency * p_bemf_obs->pu_sf_res, MTR_Q_BEMF_GAIN);
    p_bemf_obs->st_q_axis.k_e_obs_1 =
        FIX_fromfloat(f4_k1_q * p_bemf_obs->pu_elec_frequency, MTR_Q_BEMF_GAIN);
    p_bemf_obs->st_q_axis.k_e_obs_2 =
        FIX_fromfloat(f4_k2_q * p_bemf_obs->pu_elec_frequency * p_bemf_obs->pu_sf_res, MTR_Q_BEMF_GAIN);
}                                      /* End of function motor_bemf_obs_set_gain */

/***********************************************************************************************************************
 * @brief Sets the proportional and integral gains for the PLL angle/speed estimator.
 *
 * This function assigns the provided proportional (Kp) and integral (Ki) gains to the PLL estimator structure,
 * which are used in the speed and angle estimation control loop.
 *
 * @param[in,out] p_pll_est Pointer to the PLL estimator structure to configure.
 * @param[in]     f4_kp     Proportional gain for the PLL estimator.
 * @param[in]     f4_ki     Integral gain for the PLL estimator.
 *
 * @return        None
 ***********************************************************************************************************************/
static void rm_motor_bemf_obs_angle_speed_set_gain (motor_pll_est_t * p_pll_est, float f4_kp, float f4_ki)
{
    /* Setup gains */
    p_pll_est->kp_est_speed = FIX_fromfloat(f4_kp * p_pll_est->pu_pll_kp, p_pll_est->q_pll_kp);
    p_pll_est->ki_est_speed = FIX_fromfloat(f4_ki * p_pll_est->pu_pll_kidt, p_pll_est->q_pll_kidt);

    uint8_t sar_kp = (uint8_t) (MTR_Q_ANGLE + p_pll_est->q_pll_kp - MTR_Q_AFREQ_ELEC);
    p_pll_est->sar_kp_hi = sar_kp >> 1;
    p_pll_est->sar_kp_lo = sar_kp - p_pll_est->sar_kp_hi;
    p_pll_est->sar_ki    = (uint8_t) (MTR_Q_ANGLE + p_pll_est->q_pll_kidt - MTR_Q_AFREQ_ELEC - MTR_Q_PLL_ERR_PRESHIFT);
}

/* End of function rm_motor_bemf_obs_angle_speed_set_gain */
