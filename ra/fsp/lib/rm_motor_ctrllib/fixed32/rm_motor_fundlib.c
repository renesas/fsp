/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_fundlib.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * @brief Limit a float value to the specified absolute limit.
 *
 * This function constrains the input value to the range [-f4_limit_value, f4_limit_value].
 * If the absolute value of f4_value exceeds f4_limit_value, it is set to the corresponding
 * positive or negative limit.
 *
 * @param[in]  f4_value       Target value to be limited.
 * @param[in]  f4_limit_value Absolute limit.
 *
 * @return Limited value within [-f4_limit_value, f4_limit_value].
 ***********************************************************************************************************************/
ccal_num_t rm_motor_fundlib_limitfabs (ccal_num_t value, ccal_num_t limit_value)
{
    ccal_num_t temp = value;
    if (temp > limit_value)
    {
        temp = limit_value;
    }
    else if (temp < -limit_value)
    {
        temp = -limit_value;
    }
    else
    {
        /* Do Nothing */
    }

    return temp;
}                                      /* End of function r_motor_fundlib_limitfabs */

/***********************************************************************************************************************
 * @brief Compensates for current control sampling delay in motor angle calculation.
 *
 * This function adjusts the given motor angle (electrical) by compensating for the sampling delay
 * based on the motor speed, control period, and a magnification value. The result is wrapped to
 * the range [0, 2π).
 *
 * @param[in]  f4_angle_rad   Motor angle (electrical) in radians.
 * @param[in]  f4_speed_rad   Motor speed (electrical) in radians per second.
 * @param[in]  f4_ctrl_period Motor current control period.
 * @param[in]  f4_magnitude   Period magnification value for sampling delay compensation.
 *
 * @return Compensated motor angle (electrical) in radians.
 **********************************************************************************************************************/
ccal_num_t rm_motor_sample_delay_comp (ccal_num_t angle_rad,
                                       ccal_num_t speed_rad,
                                       ccal_num_t ctrl_period,
                                       ccal_num_t magnitude)
{
    /* TODO: The q values ​​of arguments are fixed */
    ccal_num_t ctrl_period_magnitude = CCAL_MUL(ctrl_period,
                                                magnitude,
                                                MTR_Q_CTRL_TIME + MTR_Q_V_PHASE_LEAD_COEF -
                                                MTR_Q_CTRL_TIME);

    return rm_motor_sample_delay_comp_precalc(angle_rad, speed_rad, ctrl_period_magnitude);
}                                      /* End of function rm_motor_sample_delay_comp */

ccal_num_t rm_motor_sample_delay_comp_precalc (ccal_num_t angle_rad,
                                               ccal_num_t speed_rad,
                                               ccal_num_t ctrl_period_magnitude)
{
    ccal_num_t comp_angle_rad;

    comp_angle_rad  = CCAL_MUL(speed_rad, ctrl_period_magnitude, MTR_Q_AFREQ_ELEC + MTR_Q_CTRL_TIME - MTR_Q_ANGLE);
    comp_angle_rad += angle_rad;

    /* Limit angle value of one rotation */
    if (comp_angle_rad >= MOTOR_FUNDLIB_TWOPI_LIM)
    {
        comp_angle_rad -= MOTOR_FUNDLIB_TWOPI_LIM;
    }
    else if (comp_angle_rad < CCAL_ZERO)
    {
        comp_angle_rad += MOTOR_FUNDLIB_TWOPI_LIM;
    }
    else
    {
        /* Do nothing */
    }

    return comp_angle_rad;
}                                      /* End of function rm_motor_sample_delay_comp_precalc */
