/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <limits.h>
#include <math.h>
#include "rm_motor_fundlib.h"
#include "rm_motor_pi_control.h"
#include "rm_motor_pi_gain_calc.h"
#include "rm_motor_shared_ccal_macros.h"

static ccal_num_t rm_motor_pi_fromfloat_gain_calc (float f4_value, uint8_t u1_q_target)
{
    float f4_scaled = ldexpf(f4_value, (int) u1_q_target);

    if (f4_scaled > (float) INT32_MAX)
    {
        return INT32_MAX;
    }

    if (f4_scaled < (float) INT32_MIN)
    {
        return INT32_MIN;
    }

    return (ccal_num_t) f4_scaled;
}

/***********************************************************************************************************************
 * @brief      Calculates PI control gains for d-axis and q-axis currents.
 *
 * @param[in]  st_motor         Pointer to the motor parameter structure.
 * @param[in]  st_design_params Pointer to the motor design parameter structure.
 * @param[in]  st_pi_id         Pointer to the PI controller structure for d-axis current.
 * @param[in]  st_pi_iq         Pointer to the PI controller structure for q-axis current.
 * @param[in]  f4_ctrl_period Control period for current loop [s].
 *
 * @return     None.
 ***********************************************************************************************************************/
void rm_motor_pi_gain_calc (motor_parameter_si_t * st_motor,
                            motor_design_param_t * st_design_params,
                            pi_ctrl_t            * st_pi_id,
                            pi_ctrl_t            * st_pi_iq,
                            float                  f4_ctrl_period)
{
    float f4_temp0;
    float f4_temp1;
    float f4_mtr_r;
    float f4_mtr_ld;
    float f4_mtr_lq;
    float f4_omega;
    float f4_zeta;

    /* Motor parameters are taken in their SI (source) form: the PU/Q round trip that used to
     * happen here (quantize in the L1 initializer, restore with a unit-conversion macro) is gone. */
    f4_omega  = st_design_params->omega;
    f4_zeta   = st_design_params->zeta;
    f4_mtr_r  = st_motor->f4_mtr_r;
    f4_mtr_ld = st_motor->f4_mtr_ld;
    f4_mtr_lq = st_motor->f4_mtr_lq;

#ifdef CCAL_QINT

    /* Keep intermediate math in SI-domain float to avoid overflow from very large
     * constants in high-Q fixed-point conversion. Quantize only at the final output. */

    /* D-axis q-axis current PI gain */
    f4_temp0 = MOTOR_FUNDLIB_MULTIPLE_2 * f4_zeta;
    f4_temp1 = MOTOR_FUNDLIB_TWOPI * f4_omega;
    f4_temp0 = f4_temp0 * f4_temp1;
    f4_temp1 = (f4_temp1 * f4_temp1) * f4_ctrl_period;

    st_pi_id->kp = rm_motor_pi_fromfloat_gain_calc((((f4_temp0 * f4_mtr_ld) - f4_mtr_r) * st_pi_id->pu_sf_kp),
                                                   st_pi_id->u1_q_kp);
    st_pi_id->ki = rm_motor_pi_fromfloat_gain_calc(((f4_temp1 * f4_mtr_ld) * st_pi_id->pu_sf_kidt), st_pi_id->u1_q_ki);
    st_pi_iq->kp = rm_motor_pi_fromfloat_gain_calc((((f4_temp0 * f4_mtr_lq) - f4_mtr_r) * st_pi_iq->pu_sf_kp),
                                                   st_pi_iq->u1_q_kp);
    st_pi_iq->ki = rm_motor_pi_fromfloat_gain_calc(((f4_temp1 * f4_mtr_lq) * st_pi_iq->pu_sf_kidt), st_pi_iq->u1_q_ki);
    rm_motor_pi_ctrl_shift_update(st_pi_id);
    rm_motor_pi_ctrl_shift_update(st_pi_iq);
#else

    /* D-axis q-axis current PI gain */
    f4_temp0 = MOTOR_FUNDLIB_MULTIPLE_2 * f4_zeta;
    f4_temp1 = MOTOR_FUNDLIB_TWOPI * f4_omega;
    f4_temp0 = f4_temp0 * f4_temp1;
    f4_temp1 = (f4_temp1 * f4_temp1) * f4_ctrl_period;

    st_pi_id->f4_kp = (f4_temp0 * f4_mtr_ld) - f4_mtr_r;
    st_pi_id->f4_ki = f4_temp1 * f4_mtr_ld;
    st_pi_iq->f4_kp = (f4_temp0 * f4_mtr_lq) - f4_mtr_r;
    st_pi_iq->f4_ki = f4_temp1 * f4_mtr_lq;
#endif
}                                      /* End of function rm_motor_pi_gain_calc */
