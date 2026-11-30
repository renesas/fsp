/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/

#include "rm_motor_filter.h"
#include "rm_motor_fundlib.h"
#include "rm_motor_bemfobserver.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"
#include "RM_DSP_RA2_GCC_32BIT_func.h"

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * @brief      Limits a floating-point value to a specified absolute value.
 *
 * This function clamps the input floating-point value so that its magnitude does not exceed
 * the specified limit, preserving the sign of the original value.
 *
 * @param[in]  f4_value       Target value to be limited.
 * @param[in]  f4_limit_value Absolute limit value (must be positive).
 *
 * @return     The limited value, constrained to be within [-f4_limit_value, f4_limit_value].
 ***********************************************************************************************************************/
ccal_num_t rm_motor_filter_limitf_abs (ccal_num_t value, ccal_num_t limit_value)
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
}                                      /* End of function motor_filter_limitf_abs */

ccal_num_t rm_motor_filter_upper_limitf (ccal_num_t value, ccal_num_t max)
{
    if (value > max)
    {
        return max;
    }

    return value;
}

ccal_num_t rm_motor_filter_lower_limitf (ccal_num_t value, ccal_num_t min)
{
    if (value < min)
    {
        return min;
    }

    return value;
}

/***********************************************************************************************************************
 * @brief      Initializes the parameters of a second order low-pass filter (LPF).
 *
 * This function sets all internal state and gain variables of the second order LPF
 * structure to zero. It should be called before using the filter, to ensure that
 * all previous state data is cleared and the filter starts with a known state.
 *
 * @param[in,out] p_st_lpf Pointer to the second order LPF structure to initialize.
 *
 * @return     None.
 ***********************************************************************************************************************/
void rm_motor_filter_second_order_lpff_init (motor_fundlib_2nd_lpf_t * p_st_lpf)
{
    p_st_lpf->pre_output  = CCAL_ZERO;
    p_st_lpf->pre2_output = CCAL_ZERO;
    p_st_lpf->pre_input   = CCAL_ZERO;
    p_st_lpf->pre2_input  = CCAL_ZERO;
    p_st_lpf->gain_ka     = CCAL_ZERO;
    p_st_lpf->gain_kb     = CCAL_ZERO;
    p_st_lpf->gain_kc     = CCAL_ZERO;
}                                      /* End of function rm_motor_filter_second_order_lpff_init */

/***********************************************************************************************************************
 * @brief      Resets the internal state of a second order low-pass filter (LPF).
 *
 * This function sets all internal state variables of the second order LPF structure to zero,
 * clearing previous input and output values. It should be called to reinitialize the filter
 * state without affecting the filter gain parameters.
 *
 * @param[in,out] p_st_lpf Pointer to the second order LPF structure to reset.
 *
 * @return     None.
 ***********************************************************************************************************************/
void rm_motor_filter_second_order_lpff_reset (motor_fundlib_2nd_lpf_t * p_st_lpf)
{
    p_st_lpf->pre_output  = CCAL_ZERO;
    p_st_lpf->pre2_output = CCAL_ZERO;
    p_st_lpf->pre_input   = CCAL_ZERO;
    p_st_lpf->pre2_input  = CCAL_ZERO;
}                                      /* End of function rm_motor_filter_second_order_lpff_reset */

/***********************************************************************************************************************
 * @brief      Applies a second order low-pass filter (LPF) to the input value.
 *
 * This function processes the given input value using the configured second order LPF parameters
 * in the provided motor_fundlib_2nd_lpf_t structure. It updates the filter's internal state and returns
 * the filtered output. The filter coefficients and state variables must be properly initialized
 * before calling this function.
 *
 * @param[in,out] p_st_lpf Pointer to the second order LPF structure containing filter state and parameters.
 * @param[in]     f4_input The input value to be filtered.
 *
 * @return     The filtered output value.
 ***********************************************************************************************************************/
ccal_num_t rm_motor_filter_second_order_lpff (motor_fundlib_2nd_lpf_t * p_st_lpf, ccal_num_t f4_input)
{
    ccal_num_t f4_temp1;
    ccal_num_t f4_temp2;
    ccal_num_t f4_temp3;
    ccal_num_t f4_output;

    f4_temp1 = CCAL_MUL(p_st_lpf->gain_kb,
                        p_st_lpf->pre_output,
                        p_st_lpf->u1_q_kb + p_st_lpf->u1_q_in_out - p_st_lpf->u1_q_in_out);
    f4_temp2 = CCAL_MUL(p_st_lpf->gain_kc,
                        p_st_lpf->pre2_output,
                        p_st_lpf->u1_q_kc + p_st_lpf->u1_q_in_out - p_st_lpf->u1_q_in_out);
    f4_temp3  = f4_input + CCAL_MUL_BY_2(p_st_lpf->pre_input) + p_st_lpf->pre2_input;
    f4_output = CCAL_MUL(p_st_lpf->gain_ka,
                         ((f4_temp3 - f4_temp1) - f4_temp2),
                         p_st_lpf->u1_q_ka + p_st_lpf->u1_q_in_out - p_st_lpf->u1_q_in_out);

    p_st_lpf->pre2_input = p_st_lpf->pre_input;
    p_st_lpf->pre_input  = f4_input;

    p_st_lpf->pre2_output = p_st_lpf->pre_output;
    p_st_lpf->pre_output  = f4_output;

    return f4_output;
}                                      /* End of function rm_motor_filter_second_order_lpff */

/***********************************************************************************************************************
 * @brief      Initializes the parameters of a first order low-pass filter (LPF).
 *
 * This function sets all internal state and gain variables of the first order LPF
 * structure to zero. It should be called before using the filter, to ensure that
 * all previous state data is cleared and the filter starts with a known state.
 *
 * @param[in,out] p_st_lpf Pointer to the first order LPF structure to initialize.
 *
 * @return     None.
 ***********************************************************************************************************************/
void rm_motor_filter_first_order_lpff_init (motor_common_lpf_t * p_st_lpf)
{
    p_st_lpf->pre_output = CCAL_ZERO;
    p_st_lpf->pre_input  = CCAL_ZERO;
    p_st_lpf->omega_t    = CCAL_ZERO;
    p_st_lpf->gain_ka    = CCAL_ZERO;
    p_st_lpf->gain_kb    = CCAL_ZERO;
}                                      /* End of function motor_filter_first_order_lpff_init */

/***********************************************************************************************************************
 * @brief      Resets the internal state of a first order low-pass filter (LPF).
 *
 * This function sets all internal state variables of the first order LPF structure to zero,
 * clearing previous input and output values. It should be called to reinitialize the filter
 * state without affecting the filter gain parameters.
 *
 * @param[in,out] p_st_lpf Pointer to the first order LPF structure to reset.
 *
 * @return     None.
 ***********************************************************************************************************************/
void rm_motor_filter_first_order_lpff_reset (motor_common_lpf_t * p_st_lpf)
{
    p_st_lpf->pre_output = CCAL_ZERO;
    p_st_lpf->pre_input  = CCAL_ZERO;
}                                      /* End of function rm_motor_filter_first_order_lpff_reset */

/***********************************************************************************************************************
 * @brief      Calculates and sets gain parameters for a first order low-pass filter (LPF).
 *
 * This function computes the internal coefficients for a first order LPF based on the provided
 * natural frequency and control period. The calculated gains are stored in the motor_common_lpf_t
 * structure pointed to by p_st_lpf. This initialization is necessary before using the filter for
 * signal processing.
 *
 * @param[in,out] p_st_lpf      Pointer to the first order LPF structure to configure.
 * @param[in]     f4_omega      Natural frequency (radians/sec).
 * @param[in]     f4_ctrl_period Control period (seconds).
 *
 * @return        None.
 ***********************************************************************************************************************/
void rm_motor_filter_first_order_lpff_gain_calc (motor_common_lpf_t * p_st_lpf, float f4_omega, float f4_ctrl_period)
{
    float f_omega_t = (MOTOR_FUNDLIB_TWOPI * f4_omega) * f4_ctrl_period;
    float f_temp;

#ifdef CCAL_QINT

    /* TODO: The q values ​​of lpf  parameters are fixed */
    p_st_lpf->u1_q_ka     = MTR_Q_SPEED_LPF_CO;
    p_st_lpf->u1_q_kb     = MTR_Q_SPEED_LPF_CO;
    p_st_lpf->u1_q_in_out = MTR_Q_SPEED_MECH;
#endif

    /* TODO: The q values ​​of lpf coefficients are fixed */
    p_st_lpf->omega_t = FIX_fromfloat(f_omega_t, MTR_Q_SPEED_LPF_CO);

    f_temp = (MOTOR_FUNDLIB_MULTIPLE_2 - f_omega_t) /
             (f_omega_t + MOTOR_FUNDLIB_MULTIPLE_2);
    p_st_lpf->gain_ka = FIX_fromfloat(f_temp, MTR_Q_SPEED_LPF_CO);

    f_temp            = f_omega_t / (f_omega_t + MOTOR_FUNDLIB_MULTIPLE_2);
    p_st_lpf->gain_kb = FIX_fromfloat(f_temp, MTR_Q_SPEED_LPF_CO);
}                                      /* End of function motor_filter_first_order_lpff_gain_calc */

/***********************************************************************************************************************
 * @brief      Applies a first order low-pass filter (LPF) to the input value.
 *
 * This function processes the given input value using the configured first order LPF parameters
 * in the provided motor_common_lpf_t structure. It updates the filter's internal state and returns
 * the filtered output. The filter coefficients and state variables must be properly initialized
 * before calling this function.
 *
 * @param[in,out] p_st_lpf Pointer to the first order LPF structure containing filter state and parameters.
 * @param[in]     f4_input The input value to be filtered.
 *
 * @return     The filtered output value.
 ***********************************************************************************************************************/
ccal_num_t rm_motor_filter_first_order_lpff (motor_common_lpf_t * p_st_lpf, ccal_num_t input)
{
    ccal_num_t out_ka;
    ccal_num_t out_kb;
    ccal_num_t input_kb;

    out_ka = CCAL_MUL(p_st_lpf->gain_ka,
                      p_st_lpf->pre_output,
                      p_st_lpf->u1_q_ka + p_st_lpf->u1_q_in_out - p_st_lpf->u1_q_in_out);
    input_kb = input + p_st_lpf->pre_input;
    out_kb   = CCAL_MUL(p_st_lpf->gain_kb, input_kb, p_st_lpf->u1_q_kb + p_st_lpf->u1_q_in_out - p_st_lpf->u1_q_in_out);

    p_st_lpf->pre_input  = input;
    p_st_lpf->pre_output = out_ka + out_kb;

    return p_st_lpf->pre_output;
}                                      /* End of function motor_filter_first_order_lpff */
