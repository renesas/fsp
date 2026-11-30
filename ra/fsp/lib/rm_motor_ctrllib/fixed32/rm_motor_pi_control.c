/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_filter.h"
#include "rm_motor_pi_control.h"
#include "rm_motor_pi_gain_calc.h"
#include "rm_motor_shared_ccal_macros.h"

/***********************************************************************************************************************
 * @brief        Calculates the output of the PI controller using the provided control structure.
 *
 * This function computes the PI (Proportional-Integral) control output based on the given error, proportional gain,
 * integral gain, and the integrator value stored in the control structure. The output and the integrator are limited
 * by the configured integral limit value.
 *
 * @param[in]    p_st_pi_ctrl - Pointer to the PI control structure.
 * @return       PI control output value.
 ***********************************************************************************************************************/
static inline ccal_num_t rm_motor_pi_limitf_abs_inline (ccal_num_t value, ccal_num_t limit_value)
{
    if (value > limit_value)
    {
        return limit_value;
    }

    if (value < (-limit_value))
    {
        return -limit_value;
    }

    return value;
}

ccal_num_t rm_motor_pi_ctrl (pi_ctrl_t * p_st_pi_ctrl)
{
    ccal_num_t err;
    ccal_num_t kp;
    ccal_num_t ki;
    ccal_num_t refp;
    ccal_num_t refi;
    ccal_num_t ref;
    ccal_num_t ilimit;

    err    = p_st_pi_ctrl->err;
    kp     = p_st_pi_ctrl->kp;
    ki     = p_st_pi_ctrl->ki;
    refi   = p_st_pi_ctrl->refi;
    ilimit = p_st_pi_ctrl->ilimit;

    refp  = (err >> p_st_pi_ctrl->u1_q_kp_shift_hi) * (kp >> p_st_pi_ctrl->u1_q_kp_shift_lo); /* Proportional part */
    refi += (err >> p_st_pi_ctrl->u1_q_ki_shift_hi) * (ki >> p_st_pi_ctrl->u1_q_ki_shift_lo); /* Integral part */

    /*** Integral part limit ***/
    refi               = rm_motor_pi_limitf_abs_inline(refi, ilimit);
    p_st_pi_ctrl->refi = refi;

    ref = refp + refi;                 /* PI output */
    ref = rm_motor_pi_limitf_abs_inline(ref, ilimit);

    return ref;
} /* End of function rm_motor_pi_ctrl */

/***********************************************************************************************************************
 * @brief        Resets the PI controller integrator value.
 *
 * @param[in]    p_st_pi_ctrl - Pointer to the PI control structure.
 * @return       None
 ***********************************************************************************************************************/
void rm_motor_pi_ctrl_reset (pi_ctrl_t * p_st_pi_ctrl)
{
    p_st_pi_ctrl->refi = CCAL_ZERO;
}                                      /* End of function rm_motor_pi_ctrl_reset */

/***********************************************************************************************************************
 * @brief        Sets the proportional gain (Kp) of the PI controller.
 *
 * @param[in]    p_st_pi_ctrl - Pointer to the PI control structure.
 * @param[in]    f4_kp        - The proportional gain value to set.
 * @return       None
 ***********************************************************************************************************************/
void rm_motor_pi_ctrl_kp_set (pi_ctrl_t * p_st_pi_ctrl, ccal_num_t kp)
{
    p_st_pi_ctrl->kp = kp;
}                                      /* End of function rm_motor_pi_ctrl_kp_set */

/***********************************************************************************************************************
 * @brief        Sets the integral gain (Ki) of the PI controller.
 *
 * @param[in]    p_st_pi_ctrl - Pointer to the PI control structure.
 * @param[in]    f4_ki        - The integral gain value to set.
 * @return       None
 ***********************************************************************************************************************/
void rm_motor_pi_ctrl_set_ki (pi_ctrl_t * p_st_pi_ctrl, ccal_num_t ki)
{
    p_st_pi_ctrl->ki = ki;
}                                      /* End of function rm_motor_pi_ctrl_ki_set */

/***********************************************************************************************************************
 * @brief        Sets the integrator value of PI control directly.
 *
 * @param[in]    p_st_pi_ctrl  - Pointer to the PI control structure.
 * @param[in]    f4_integrator - The new value to assign to the integrator.
 * @return       None
 ***********************************************************************************************************************/
void rm_motor_pi_ctrl_integrator_set (pi_ctrl_t * p_st_pi_ctrl, ccal_num_t integrator)
{
    p_st_pi_ctrl->refi = integrator;
}                                      /* End of function rm_motor_pi_ctrl_integrator_set */

/***********************************************************************************************************************
 * @brief        Sets the integral limit value for PI control.
 *
 * @param[in]    p_st_pi_ctrl - Pointer to the PI control structure.
 * @param[in]    f4_ilimit    - The integral limit value to set.
 * @return       None
 ***********************************************************************************************************************/
void rm_motor_pi_ctrl_integral_limit_set (pi_ctrl_t * p_st_pi_ctrl, ccal_num_t ilimit)
{
    p_st_pi_ctrl->ilimit = ilimit;
}                                      /* End of function rm_motor_pi_ctrl_integral_limit_set */

/***********************************************************************************************************************
 * @brief        Calculates the PI control output with asymmetric output limits.
 *
 * This function computes the PI (Proportional-Integral) controller output using the provided control structure,
 * applying separate upper and lower limits to the final output value. The integrator value is limited symmetrically
 * by the configured integral limit from the control structure, while the output is limited asymmetrically by the
 * specified upper and lower bounds.
 *
 * @param[in]    p_st_pi_ctrl - Pointer to the PI control structure.
 * @param[in]    f4_upperlim  - The upper limit for the PI controller output.
 * @param[in]    f4_lowerlim  - The lower limit for the PI controller output.
 *
 * @return       PI control output value constrained between the specified upper and lower limits.
 ***********************************************************************************************************************/
ccal_num_t rm_motor_pi_ctrl_asymmetriclim (pi_ctrl_t * p_st_pi_ctrl, ccal_num_t upperlim, ccal_num_t lowerlim)
{
    ccal_num_t err;
    ccal_num_t kp;
    ccal_num_t ki;
    ccal_num_t refp;
    ccal_num_t refi;
    ccal_num_t ref;
    ccal_num_t ilimit;

    err    = p_st_pi_ctrl->err;
    kp     = p_st_pi_ctrl->kp;
    ki     = p_st_pi_ctrl->ki;
    refi   = p_st_pi_ctrl->refi;
    ilimit = p_st_pi_ctrl->ilimit;

    refp  = CCAL_MUL(err, kp, p_st_pi_ctrl->u1_q_err + p_st_pi_ctrl->u1_q_kp - p_st_pi_ctrl->u1_q_intg); /* Proportional part */
    refi += CCAL_MUL(err, ki, p_st_pi_ctrl->u1_q_err + p_st_pi_ctrl->u1_q_ki - p_st_pi_ctrl->u1_q_intg); /* Integral part */

    /*** Integral part ***/
    refi               = rm_motor_filter_limitf_abs(refi, ilimit);
    p_st_pi_ctrl->refi = refi;

    ref = refp + refi;                 /* PI output */

    /** assymmetric limit */
    ref = rm_motor_filter_upper_limitf(ref, upperlim);
    ref = rm_motor_filter_lower_limitf(ref, lowerlim);

    return ref;
}                                      /* End of function rm_motor_pi_ctrl_asymmetriclim */

/***********************************************************************************************************************
 * @brief        Performs anti-windup control for the PI controller.
 *
 * This function implements anti-windup logic by adjusting the integral gain of the PI controller when the output
 * is saturated at the specified upper or lower bounds. It also clamps the proportional term with feedforward
 * compensation to the output limits. If the PI output exceeds the maximum limit and the integral gain is positive,
 * the integral gain is recalculated to prevent integrator windup.
 *
 * @param[in]    p_st_pi_ctrl    - Pointer to the PI control structure.
 * @param[in]    f4_ff_comp      - Feedforward compensation value for the proportional term.
 * @param[in]    f4_pi_out       - Current PI controller output value.
 * @param[in]    f4_max          - Upper output limit for the PI controller.
 * @param[in]    f4_min          - Lower output limit for the PI controller.
 *
 * @return       None
 ***********************************************************************************************************************/
void rm_motor_pi_ctrl_anti_windup (pi_ctrl_t * p_st_pi_ctrl,
                                   ccal_num_t  ff_comp,
                                   ccal_num_t  pi_out,
                                   ccal_num_t  max,
                                   ccal_num_t  min)
{
    ccal_num_t p_val = ff_comp;
    ccal_num_t i_val = p_st_pi_ctrl->refi;

    /* Calculate proportional term including feedforward compensation */
    p_val += CCAL_MUL(p_st_pi_ctrl->err,
                      p_st_pi_ctrl->kp,
                      p_st_pi_ctrl->u1_q_err + p_st_pi_ctrl->u1_q_kp - p_st_pi_ctrl->u1_q_intg); /* Proportional part */

    /* Get integral gain/value */
    i_val += CCAL_MUL(p_st_pi_ctrl->err,
                      p_st_pi_ctrl->ki,
                      p_st_pi_ctrl->u1_q_err + p_st_pi_ctrl->u1_q_ki - p_st_pi_ctrl->u1_q_intg); /* Integral part */

    /* Clamp proportional value to output limits */
    if (p_val >= max)
    {
        p_val = max;
    }
    else if (p_val <= min)
    {
        p_val = min;
    }
    else
    {
        /* Do nothing */
    }

    /* Anti-windup: Prevent integrator from winding up if output is saturated */
    if ((pi_out >= max) && (i_val > CCAL_ZERO))
    {
        i_val = max - p_val;
        rm_motor_pi_ctrl_integrator_set(p_st_pi_ctrl, i_val);
    }
    else
    {
        /* Do nothing */
    }
}                                      /* End of function rm_motor_pi_ctrl_anti_windup */
