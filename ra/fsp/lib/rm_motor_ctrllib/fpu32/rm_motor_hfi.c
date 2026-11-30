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
#include "rm_motor_hfi.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define MOTOR_HFI_PF_LIMIT        (65535.0F)  /* Absolute limit of the accumulated polarity detection value */
#define MOTOR_HFI_L_DIFF_LIMIT    (0.000001F) /* Minimum absolute Lq - Ld for angle error calculation [H] */
#define MOTOR_HFI_ID_PEAK_TH      (0.001F)    /* Minimum absolute d-axis current peak for PF calculation [A] */
#define MOTOR_HFI_DIV_TH          (0.1F)      /* Minimum absolute sample divisor before substitution with 1 */

/* Number of control cycles per half injection period that rm_motor_hfi_save_current() records
 * (its switch covers u1_pulse_cnt 0..3). */
#define MOTOR_HFI_SAMPLED_MAX     ((uint8_t) 4)

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/
static void rm_motor_hfi_angle_speed_set_gain(motor_hfi_pll_est_t * p_hfi_pll_est, float f4_kp, float f4_ki);

/***********************************************************************************************************************
 * @brief Set the HFI state initial variables.
 *
 * This function initialize the internal state variables of the HFI
 *
 * @param[in,out] p_hfi      Pointer to the HFI control.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_hfi_init (motor_hfi_est_t * p_hfi)
{
    rm_motor_hfi_reset(p_hfi);
}                                      /* End of function rm_motor_hfi_init */

/***********************************************************************************************************************
 * @brief Reset the HFI state variables (excluding gains and limiters).
 *
 * This function resets the internal state variables of the HFI
 *
 * @param[in,out] p_hfi      Pointer to the HFI control.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_hfi_reset (motor_hfi_est_t * p_hfi)
{
    uint8_t i;

    for (i = 0; i < MOTOR_HFI_TABLE_SIZE; i++)
    {
        p_hfi->f4_array_id_p[i] = 0.0F;
        p_hfi->f4_array_id_n[i] = 0.0F;
        p_hfi->f4_array_iq_p[i] = 0.0F;
        p_hfi->f4_array_iq_n[i] = 0.0F;
    }

    p_hfi->u1_pulse_cnt     = 0;
    p_hfi->u1_pulse_freq    = 1;
    p_hfi->u1_pulse_sign    = 0;
    p_hfi->f4_delta_id      = 0.0F;
    p_hfi->f4_delta_iq      = 0.0F;
    p_hfi->f4_id_peak_p     = 0.0F;
    p_hfi->f4_id_peak_n     = 0.0F;
    p_hfi->f4_delta_ang     = 0.0F;
    p_hfi->u2_ang_est_count = 0;
    p_hfi->f4_div_ang       = 0.0F;
    p_hfi->f4_last_ang      = 0.0F;

    p_hfi->u1_cur_chg_cnt = 0;
    p_hfi->u1_div_ang_cnt = 0;

    p_hfi->u1_pf_calculated     = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_hfi->u1_posest_calculated = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_hfi->f4_pf_last_idc_minus = 0.0F;
    p_hfi->f4_pf_last_idc_plus  = 0.0F;
    p_hfi->f4_pf                = 0.0F;
    p_hfi->u1_pf_start_cnt      = 0;
    p_hfi->f4_volt_pulse_inj    = 0.0F;
}                                      /* End of function rm_motor_hfi_reset */

/***********************************************************************************************************************
 * @brief Update HFI parameters.
 *
 * This function updates HFI parameters including injected voltage.
 *
 * @param[in,out] p_hfi                 Pointer to the HFI control.
 * @param[in]  f4_boot_pulse_vd_inj     The voltage of the HFI at boot [V].
 * @param[in]  f4_drive_pulse_vd_inj    The voltage of the HFI at drive [V].
 * @param[in]  u1_boot_pulse_freq       The ratio of the HFI frequency at boot to the current control frequency.
 * @param[in]  u1_drive_pulse_freq      The ratio of the HFI frequency at boot to the current control frequency.
 * @param[in]  f4_ctrl_period           Control period (seconds).
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_hfi_parameter_update (motor_hfi_est_t * p_hfi,
                                    float             f4_boot_pulse_vd_inj,
                                    float             f4_drive_pulse_vd_inj,
                                    uint8_t           u1_boot_pulse_freq,
                                    uint8_t           u1_drive_pulse_freq,
                                    float             f4_ctrl_period)
{
    p_hfi->f4_boot_pulse_vd_inj  = f4_boot_pulse_vd_inj;
    p_hfi->f4_drive_pulse_vd_inj = f4_drive_pulse_vd_inj;
    p_hfi->u1_boot_pulse_freq    = u1_boot_pulse_freq;
    p_hfi->u1_drive_pulse_freq   = u1_drive_pulse_freq;
    p_hfi->f4_ctrl_period        = f4_ctrl_period;
}                                      /* End of function rm_motor_hfi_parameter_update */

/***********************************************************************************************************************
 * @brief Save the detected current during pulse injection.
 *
 * This function stores the detected current in HFI into the current tables for dq-axis
 *
 * @param[in,out] p_hfi      Pointer to the HFI control.
 * @param[in]     f4_id_ad   d-axis detected current.
 * @param[in]     f4_iq_ad   q-axis detected current.
 *
 * @return        None.
 ***********************************************************************************************************************/
void rm_motor_hfi_save_current (motor_hfi_est_t * p_hfi, float f4_id_ad, float f4_iq_ad)
{
    uint8_t u1_pulse_no = (uint8_t) ((p_hfi->u1_pulse_sign * 10) + p_hfi->u1_pulse_cnt);

    switch (u1_pulse_no)
    {
        case 0:
        case 1:
        case 2:
        case 3:
        {
            p_hfi->f4_array_id_n[p_hfi->u1_pulse_cnt] = f4_id_ad;
            p_hfi->f4_array_iq_n[p_hfi->u1_pulse_cnt] = f4_iq_ad;

            break;
        }

        case 10:
        case 11:
        case 12:
        case 13:
        {
            p_hfi->f4_array_id_p[p_hfi->u1_pulse_cnt] = f4_id_ad;
            p_hfi->f4_array_iq_p[p_hfi->u1_pulse_cnt] = f4_iq_ad;

            break;
        }

        default:
        {
            break;
        }
    }
}                                      /* End of function rm_motor_hfi_save_current */

/***********************************************************************************************************************
 * @brief Switch the polarity of the injected voltage
 *
 * This function switch the polarity of the injected voltage by counting control cycle
 * and perform the process related with detected current and PF
 *
 * @param[in,out] p_hfi      Pointer to the HFI control.
 *
 * @return        None.
 ***********************************************************************************************************************/
void rm_motor_hfi_vd_pulse_injection (motor_hfi_est_t * p_hfi)
{
    float f4_pulse_volt = 0.0F;

    p_hfi->u1_pulse_cnt++;

    if (p_hfi->u1_pulse_cnt >= p_hfi->u1_pulse_freq)
    {
        p_hfi->u1_pulse_cnt = 0;

        if (p_hfi->u1_pulse_sign == 0)
        {
            p_hfi->u1_pulse_sign = 1;
        }
        else
        {
            p_hfi->u1_pulse_sign = 0;
        }

        rm_motor_hfi_calc_current(p_hfi);
        rm_motor_hfi_calc_pf(p_hfi);
    }
    else
    {
        /* Do nothing */
    }

    if (0 == p_hfi->u1_pulse_sign)
    {
        f4_pulse_volt = -1.0F * p_hfi->f4_volt_pulse_inj;
    }
    else
    {
        f4_pulse_volt = p_hfi->f4_volt_pulse_inj;
    }

    p_hfi->f4_ref_pulse_inj = f4_pulse_volt;
}                                      /* End of function rm_motor_hfi_vd_pulse_injection */

/***********************************************************************************************************************
 * @brief Calculate the peak, averaged, delta current during HFI.
 *
 * This function calculate the peak, averaged, delta current during HFI for dq-axis
 *
 * @param[in,out] p_hfi      Pointer to the HFI control.
 *
 * @return        None.
 ***********************************************************************************************************************/
void rm_motor_hfi_calc_current (motor_hfi_est_t * p_hfi)
{
    float f4_id_sum_p = 0.0F;
    float f4_id_sum_n = 0.0F;
    float f4_iq_sum_p = 0.0F;
    float f4_iq_sum_n = 0.0F;

    float f4_id_peak_p = 0.0F;
    float f4_id_peak_n = 0.0F;

    float f4_div = p_hfi->u1_pulse_freq;

    /* rm_motor_hfi_save_current() only stores the first MOTOR_HFI_SAMPLED_MAX control
     * cycles of each half period, so the peak search below must stop there: beyond it the table
     * still holds whatever rm_motor_hfi_reset() left behind. */
    uint8_t u1_sampled = p_hfi->u1_pulse_freq;
    uint8_t i;

    if (u1_sampled > MOTOR_HFI_SAMPLED_MAX)
    {
        u1_sampled = MOTOR_HFI_SAMPLED_MAX;
    }
    else if (0U == u1_sampled)
    {
        u1_sampled = 1U;
    }
    else
    {
        /* Do nothing */
    }

    for (i = 0; i < p_hfi->u1_pulse_freq; i++)
    {
        f4_id_sum_p += p_hfi->f4_array_id_p[i];
        f4_id_sum_n += p_hfi->f4_array_id_n[i];
        f4_iq_sum_p += p_hfi->f4_array_iq_p[i];
        f4_iq_sum_n += p_hfi->f4_array_iq_n[i];
    }

    /* Peak of the injected d-axis ripple, on its positive and on its negative side.
     *
     * rm_motor_hfi_calc_pf() resolves the rotor polarity by comparing |peak| between the two
     * sides, and the asymmetry it reads is only the few-percent difference that magnetic
     * saturation produces. Taking one fixed table slot as "the peak" lands on the ripple
     * extremes only while the current feedback is aligned with the injection to within a single
     * control cycle; with any further feedback latency it lands part-way up the ramp instead,
     * where saturation skews the two sides the opposite way. The polarity is then resolved
     * backwards and the initial position comes out 180 deg off. Searching the sampled cycles for
     * the real extremes is what these two fields are defined to hold, and it does not depend on
     * where in the ripple the sampling instant happens to fall. */
    f4_id_peak_p = p_hfi->f4_array_id_p[0];
    f4_id_peak_n = p_hfi->f4_array_id_p[0];

    for (i = 0; i < u1_sampled; i++)
    {
        f4_id_peak_p = fmaxf(f4_id_peak_p, fmaxf(p_hfi->f4_array_id_p[i], p_hfi->f4_array_id_n[i]));
        f4_id_peak_n = fminf(f4_id_peak_n, fminf(p_hfi->f4_array_id_p[i], p_hfi->f4_array_id_n[i]));
    }

    if (MOTOR_HFI_DIV_TH > fabsf(f4_div))
    {
        f4_div = 1.0F;
    }

    p_hfi->f4_id_ad_ave = (f4_id_sum_p + f4_id_sum_n) / (f4_div * MOTOR_FUNDLIB_MULTIPLE_2);
    p_hfi->f4_iq_ad_ave = (f4_iq_sum_p + f4_iq_sum_n) / (f4_div * MOTOR_FUNDLIB_MULTIPLE_2);

    p_hfi->f4_id_peak_p = f4_id_peak_p;
    p_hfi->f4_id_peak_n = f4_id_peak_n;

    /* Angle-error terms, which stay on the first sampled cycle of each half period. Unlike the
     * peaks above these are a *signed* difference between the two halves -- that is the
     * sin(2*dtheta) content rm_motor_hfi_calc_dtheta() hands to the PLL -- so an extreme search
     * would destroy the sign the angle loop runs on. */
    p_hfi->f4_delta_id = 0.5F * (p_hfi->f4_array_id_p[0] - p_hfi->f4_array_id_n[0]);
    p_hfi->f4_delta_iq = 0.5F * (p_hfi->f4_array_iq_p[0] - p_hfi->f4_array_iq_n[0]);
}                                      /* End of function rm_motor_hfi_calc_current */

/***********************************************************************************************************************
 * @brief Calculate PF.
 *
 * This function calculate PF for polarity detection.
 * PF reperesents the change in current response resulting from magnetic saturation.
 *
 * @param[in,out] p_hfi      Pointer to the HFI control.
 *
 * @return        None.
 ***********************************************************************************************************************/
void rm_motor_hfi_calc_pf (motor_hfi_est_t * p_hfi)
{
    float f4_delta_pf = 0.0F;

    if (MOTOR_FUNDLIB_FLAG_SET == p_hfi->u1_pf_calculated)
    {
        return;
    }

    if ((MOTOR_HFI_ID_PEAK_TH > fabsf(p_hfi->f4_id_peak_p)) || (MOTOR_HFI_ID_PEAK_TH > fabsf(p_hfi->f4_id_peak_n)))
    {
        return;
    }

    if (MOTOR_HFI_PF_START_CNT >= p_hfi->u1_pf_start_cnt)
    {
        p_hfi->u1_pf_start_cnt++;

        return;
    }

    if (p_hfi->f4_id_peak_n < 0.0F)
    {
        p_hfi->f4_pf_last_idc_plus  = p_hfi->f4_id_peak_p;
        p_hfi->f4_pf_last_idc_minus = p_hfi->f4_id_peak_n;
    }
    else
    {
        p_hfi->f4_pf_last_idc_plus  = p_hfi->f4_id_peak_n;
        p_hfi->f4_pf_last_idc_minus = p_hfi->f4_id_peak_p;
    }

    f4_delta_pf = fabsf(p_hfi->f4_pf_last_idc_minus) - fabsf(p_hfi->f4_pf_last_idc_plus);

    p_hfi->f4_pf += f4_delta_pf;

    if (p_hfi->f4_pf > MOTOR_HFI_PF_LIMIT)
    {
        p_hfi->f4_pf = MOTOR_HFI_PF_LIMIT;
    }
    else if (p_hfi->f4_pf < -MOTOR_HFI_PF_LIMIT)
    {
        p_hfi->f4_pf = -MOTOR_HFI_PF_LIMIT;
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function rm_motor_hfi_calc_pf */

/***********************************************************************************************************************
 * @brief Calculate estimation error of angle.
 *
 * This function calculates the estimation error of angle when using HFI
 *
 * @param[in,out] p_hfi      Pointer to the HFI control.
 * @param[in]     f4_ld      d-axis inductance.
 * @param[in]     f4_lq      q-axis inductance.
 *
 * @return        None.
 ***********************************************************************************************************************/
void rm_motor_hfi_calc_dtheta (motor_hfi_est_t * p_hfi, float f4_ld, float f4_lq)
{
    float f4_l_diff = f4_lq - f4_ld;
    float f4_delt_cur;

    if (MOTOR_HFI_L_DIFF_LIMIT > fabsf(f4_l_diff))
    {
        p_hfi->f4_delta_ang = 0.0F;
    }
    else
    {
        f4_delt_cur         = ((f4_ld * f4_lq) / (f4_l_diff * p_hfi->f4_volt_pulse_inj * p_hfi->f4_ctrl_period));
        p_hfi->f4_delta_ang = f4_delt_cur * p_hfi->f4_delta_iq;
    }
}                                      /* End of function rm_motor_hfi_calc_dtheta */

/***********************************************************************************************************************
 * @brief Calculates the motor electrical speed using a Phase-Locked Loop (PLL) based on the phase error for HFI control.
 *
 * This function updates the speed estimation using a PLL algorithm. It takes the input phase error between
 * the estimated and actual rotor electrical angles, and applies the proportional-integral (PI) control
 * using the PLL estimator gains to compute the new estimated speed. The integral component is accumulated
 * in the estimator structure, and the result is stored in the provided speed pointer.
 *
 * @param[in,out] p_hfi_pll_est     Pointer to the PLL estimator structure for HFI.
 * @param[in]     f4_phase_err      Estimated phase error (radians).
 * @param[out]    p_f4_speed        Pointer to store the computed electrical speed (rad/s).
 *
 * @return        None
 ***********************************************************************************************************************/
void rm_motor_hfi_pll (motor_hfi_pll_est_t * p_hfi_pll_est, float f4_phase_err, float * p_f4_speed)
{
    float f4_temp0;
    float f4_temp1;

    f4_temp0 = -f4_phase_err;

    /* Speed calculation */
    f4_temp1 = f4_temp0 * p_hfi_pll_est->f4_kp_est_speed;
    p_hfi_pll_est->f4_i_est_speed += (f4_temp0 * p_hfi_pll_est->f4_ki_est_speed);
    *p_f4_speed = f4_temp1 + p_hfi_pll_est->f4_i_est_speed;
}                                      /* End of function rm_motor_hfi_pll */

/***********************************************************************************************************************
 * @brief Calculates and sets PLL estimator gains for motor electrical speed estimation for HFI control.
 *
 * This function computes the proportional and integral gains for the Phase-Locked Loop (PLL) speed estimator
 * based on the provided design parameters (natural frequency and damping ratio) and control period.
 * The calculated gains are then set in the PLL estimator structure.
 *
 * @param[in,out] p_hfi_pll_est     Pointer to the PLL estimator structure for HFI.
 * @param[in]     f4_pll_est_moega  Natural frequency of PLL speed estimate loop for HFI [Hz]
 * @param[in]     f4_oll_est_zeta   Damping ratio of PLL speed estimate loop
 * @param[in]     f4_ctrl_period    Control period (seconds).
 *
 * @return     None
 ***********************************************************************************************************************/
void rm_motor_hfi_pll_gain_calc (motor_hfi_pll_est_t * p_hfi_pll_est,
                                 float                 f4_pll_est_omega,
                                 float                 f4_pll_est_zeta,
                                 float                 f4_ctrl_period)
{
    float f4_temp0;
    float f4_kp_speed_estimation;
    float f4_ki_speed_estimation;

    /* PLL Speed estimate loop gain */
    f4_temp0               = MOTOR_FUNDLIB_TWOPI * f4_pll_est_omega;
    f4_kp_speed_estimation = MOTOR_FUNDLIB_MULTIPLE_2 * (f4_temp0 * f4_pll_est_zeta);
    f4_ki_speed_estimation = (f4_temp0 * f4_temp0) * f4_ctrl_period;

    /* Set gains */
    rm_motor_hfi_angle_speed_set_gain(p_hfi_pll_est, f4_kp_speed_estimation, f4_ki_speed_estimation);
}                                      /* End of function rm_motor_hfi_pll_gain_calc */

/***********************************************************************************************************************
 * @brief Resets the integral component of the PLL speed estimator for HFI.
 *
 * This function sets the integral term of the PLL estimator to zero, effectively resetting the accumulated
 * error in speed estimation. It does not modify any gains or limiter settings in the PLL estimator structure.
 *
 * @param[in,out] p_hfi_pll_est Pointer to the PLL estimator structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_hfi_pll_reset (motor_hfi_pll_est_t * p_hfi_pll_est)
{
    p_hfi_pll_est->f4_i_est_speed = 0.0F;
}                                      /* End of function rm_motor_hfi_pll_reset */

/***********************************************************************************************************************
 * @brief Sets the proportional and integral gains for the PLL angle/speed estimator for HFI.
 *
 * This function assigns the provided proportional (Kp) and integral (Ki) gains to the PLL estimator structure,
 * which are used in the speed and angle estimation control loop.
 *
 * @param[in,out] p_hfi_pll_est Pointer to the PLL estimator structure.
 * @param[in]     f4_kp     Proportional gain for the PLL estimator.
 * @param[in]     f4_ki     Integral gain for the PLL estimator.
 *
 * @return        None
 ***********************************************************************************************************************/
static void rm_motor_hfi_angle_speed_set_gain (motor_hfi_pll_est_t * p_hfi_pll_est, float f4_kp, float f4_ki)
{
    /* Setup gains */
    p_hfi_pll_est->f4_kp_est_speed = f4_kp;
    p_hfi_pll_est->f4_ki_est_speed = f4_ki;
}                                      /* End of function rm_motor_hfi_angle_speed_set_gain */
