/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include "rm_motor_opl_damp_ctrl.h"
#include "rm_motor_filter.h"
#include "rm_motor_fundlib.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * @brief Open-loop damping control for motor speed.
 *
 * This function applies open-loop damping control using the provided control structure and parameters.
 *
 * @param[in]  p_opl_damp    Pointer to the damping control structure.
 * @param[in]  f4_ed         d-axis BEMF.
 * @param[in]  f4_speed_ref  Reference speed.
 *
 * @return Feedback value for reference speed.
 ***********************************************************************************************************************/
ccal_num_t rm_motor_opl_damp_ctrl (motor_oldamp_sub_t * p_opl_damp, ccal_num_t ed, ccal_num_t speed_ref)
{
    ccal_num_t temp0;
    ccal_num_t temp_ed_lpf_output;
    ccal_num_t temp_delta_ed;
    ccal_num_t temp_damp_comp_gain;
    ccal_num_t temp_damp_comp_speed;

    /* HPF for ed */
    temp_ed_lpf_output = rm_motor_filter_first_order_lpff(&p_opl_damp->st_ed_lpf, ed);
    temp_delta_ed      = ed - temp_ed_lpf_output;

    /* Calculate feedback speed */
    if (speed_ref < CCAL_ZERO)
    {
        temp_damp_comp_gain = -(p_opl_damp->damp_comp_gain);
    }
    else if (speed_ref > CCAL_ZERO)
    {
        temp_damp_comp_gain = p_opl_damp->damp_comp_gain;
    }
    else
    {
        temp_damp_comp_gain = CCAL_ZERO;
    }

    /* ed (hence delta_ed) is a d-axis BEMF in voltage-PU (Q = MTR_Q_VOLTAGE), supplied by the L2 boundary.
     * Use MTR_Q_VOLTAGE here (== MTR_Q_CURRENT numerically, both 28,
     * but voltage is the correct unit). */
    temp_damp_comp_speed =
        CCAL_MUL(temp_delta_ed, temp_damp_comp_gain, MTR_Q_VOLTAGE + MTR_Q_DAMP_K - MTR_Q_AFREQ_ELEC);

    /* Feedback speed limit */
    temp0 = CCAL_MUL(speed_ref,
                     p_opl_damp->fb_speed_limit_rate,
                     MTR_Q_AFREQ_ELEC + MTR_Q_DAMP_SL_RATE - MTR_Q_AFREQ_ELEC);
    temp0                = CCAL_ABS(temp0);
    temp_damp_comp_speed = rm_motor_fundlib_limitfabs(temp_damp_comp_speed, temp0);

    return temp_damp_comp_speed;
}                                      /* End of function rm_motor_speed_opl_damp_ctrl */

/***********************************************************************************************************************
 * @brief Initializes open-loop damping control.
 *
 * Sets the initial feedback speed limiter rate and resets the internal state of the open-loop damping control structure.
 *
 * @param[in,out] p_opl_damp             Pointer to the open-loop damping control structure.
 * @param[in]     f4_fb_speed_limit_rate Rate of reference speed for feedback speed limiter.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_opl_damp_init (motor_oldamp_sub_t * p_opl_damp, ccal_num_t fb_speed_limit_rate)
{
    /* Setup initial limiters */
    rm_motor_opl_damp_set_limit(p_opl_damp, fb_speed_limit_rate);
}                                      /* End of function rm_motor_opl_damp_init */

/***********************************************************************************************************************
 * @brief Resets the internal state of the open-loop damping control (excluding gains and limiters).
 *
 * This function clears the previous input and output values of the ed low-pass filter in the open-loop
 * damping control structure. Gains and limiters are not affected.
 *
 * @param[in,out] p_opl_damp Pointer to the open-loop damping control structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_opl_damp_reset (motor_oldamp_sub_t * p_opl_damp)
{
    p_opl_damp->st_ed_lpf.pre_output = CCAL_ZERO;
    p_opl_damp->st_ed_lpf.pre_input  = CCAL_ZERO;
}                                      /* End of function rm_motor_speed_opl_damp_reset */

/***********************************************************************************************************************
 * @brief Designs and sets open-loop damping control gains.
 *
 * This function calculates and sets the gains required for open-loop damping control in motor applications.
 * The gains are determined using the provided motor parameters and control settings.
 *
 * @param[in,out] p_opl_damp        Pointer to the open-loop damping control structure.
 * @param[in]     u2_pp             Number of pole pairs.
 * @param[in]     f4_ke             Magnetic flux [Wb].
 * @param[in]     f4_j              Inertia [kgm^2].
 * @param[in]     f4_zeta           Damping ratio of open-loop damping control.
 * @param[in]     f4_ed_hpf_fc      Cutoff frequency of HPF for ed [Hz].
 * @param[in]     f4_opl_current    The current (Id reference) [A] in open-loop.
 * @param[in]     f4_id_down_speed  Sensor-less control switch speed [rad/s].
 * @param[in]     f4_tc             Control period [s].
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_opl_damp_r_set_gain (motor_oldamp_sub_t * p_opl_damp,
                                   uint16_t             u2_pp,
                                   float                f4_ke,
                                   float                f4_j,
                                   float                f4_zeta,
                                   float                f4_ed_hpf_fc,
                                   float                f4_opl_current,
                                   float                f4_id_down_speed,
                                   float                f4_tc)
{
    float f4_temp0;

#ifdef CCAL_QINT

    /* TODO: The q values ​​of lpf  parameters are fixed */
    p_opl_damp->st_ed_lpf.u1_q_ka     = MTR_Q_DAMP_HPF_CO;
    p_opl_damp->st_ed_lpf.u1_q_kb     = MTR_Q_DAMP_HPF_CO;
    p_opl_damp->st_ed_lpf.u1_q_in_out = MTR_Q_VOLTAGE; /* ed is voltage-PU (== MTR_Q_CURRENT numerically, both 28) */
#endif

    /* Setup gains */
    f4_temp0  = MOTOR_FUNDLIB_MULTIPLE_2 * (u2_pp * f4_zeta);
    f4_temp0 *= sqrtf((f4_ke * f4_opl_current) / f4_j);

    /* (4) damp_comp_gain maps a d-axis BEMF [V] to a speed compensation [rad/s], i.e. units [afreq/voltage].
     * Convert the SI design gain into the per-unit (PU) system before quantizing:
     *   gain_pu = gain_si * PU_SF_AFREQ / PU_SF_VOLTAGE.
     * (Without this the compensation speed was PU_BASE_FREQ_Hz/PU_BASE_VOLTAGE_V (~42x) too large, leaving a
     * large steady-state offset between mc_speed_rad and its reference during open-loop.) */
    p_opl_damp->damp_comp_gain =
        FIX_fromfloat((f4_temp0 / (f4_ke * f4_id_down_speed)) * p_opl_damp->pu_sf_admittance, MTR_Q_DAMP_K);

    f4_temp0 = (MOTOR_FUNDLIB_TWOPI * f4_ed_hpf_fc) * f4_tc;
    p_opl_damp->st_ed_lpf.omega_t = FIX_fromfloat(f4_temp0, MTR_Q_DAMP_HPF_CO);
    p_opl_damp->st_ed_lpf.gain_ka =
        FIX_fromfloat((MOTOR_FUNDLIB_MULTIPLE_2 - f4_temp0) / (MOTOR_FUNDLIB_MULTIPLE_2 + f4_temp0), MTR_Q_DAMP_HPF_CO);
    p_opl_damp->st_ed_lpf.gain_kb = FIX_fromfloat(f4_temp0 / (MOTOR_FUNDLIB_MULTIPLE_2 + f4_temp0), MTR_Q_DAMP_HPF_CO);
}                                      /* End of function rm_motor_opl_damp_r_set_gain */

/***********************************************************************************************************************
 * @brief Sets open-loop damping control limiters.
 *
 * This function configures the feedback speed limiter rate in the open-loop damping control structure.
 *
 * @param[in,out] p_opl_damp   Pointer to the open-loop damping control structure.
 * @param[in]     f4_limit_rate Rate of reference speed for feedback speed limiter.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_opl_damp_set_limit (motor_oldamp_sub_t * p_opl_damp, ccal_num_t limit_rate)
{
    /* Setup limiters */
    p_opl_damp->fb_speed_limit_rate = limit_rate;
}                                      /* End of function rm_motor_speed_opl_damp_set_limit */
