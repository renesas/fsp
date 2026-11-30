/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_fundlib.h"
#include "rm_motor_opl2less.h"
#include "rm_motor_opl_damp_ctrl.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"
#include "RM_DSP_RA2_GCC_32BIT_func.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     OL2LESS_MULTIPLE_TWO    (2)

/***********************************************************************************************************************
 * Local helper definitions
 **********************************************************************************************************************/

static ccal_num_t rm_motor_opl2less_safe_div_qint (ccal_num_t num, ccal_num_t den, uint8_t u1_q_shift)
{
#if defined(CCAL_QINT)
    ccal_num_t den_safe = den;

    if (u1_q_shift > 0U)
    {
        uint8_t    u1_den_shift = (uint8_t) (u1_q_shift >> 1);
        ccal_num_t den_min      = (ccal_num_t) (1L << u1_den_shift);
        ccal_num_t abs_den      = CCAL_ABS(den_safe);

        if (CCAL_ZERO == den_safe)
        {
            den_safe = (num < CCAL_ZERO) ? -den_min : den_min;
        }
        else if (abs_den < den_min)
        {
            den_safe = (den_safe < CCAL_ZERO) ? -den_min : den_min;
        }
        else
        {
            /* Do nothing */
        }
    }

    return CCAL_DIV(num, den_safe, u1_q_shift);
#else

    return CCAL_DIV(num, den, u1_q_shift);
#endif
}

/***********************************************************************************************************************
 * @brief Calculates the Iq reference for sensor-less switch control in motor applications.
 *
 * This function determines the appropriate q-axis current (Iq) reference value during the transition
 * from open-loop to sensor-less control. It uses motor electrical parameters and phase error
 * to compute the required Iq for maintaining desired torque and proper synchronization.
 *
 * @param[in] f4_ed             d-axis Back Electromotive Force (BEMF)
 * @param[in] f4_eq             q-axis Back Electromotive Force (BEMF)
 * @param[in] f4_id             d-axis current reference
 * @param[in] f4_torque_current Torque current in open-loop mode
 * @param[in] f4_phase_err      Phase error [rad] between the real motor axis and controlled axis
 *
 * @return                      Calculated Iq reference value
 ***********************************************************************************************************************/
ccal_num_t rm_motor_opl2less_iq_calc (ccal_num_t ed,
                                      ccal_num_t eq,
                                      ccal_num_t id,
                                      ccal_num_t torque_current,
                                      ccal_num_t phase_err)
{
    ccal_num_t  temp0;
    ccal_num_t  temp1;
    ccal_num_t  temp_iq_ref;
    st_sincos28 st_sincos;

    /*
     * TODO : Division by 0 may occur because the result of cos is used for division.
     *        f4_phase_err limit processing should be implemented.
     */
    st_sincos.angle_rad = phase_err;
    R_motor_sincos_FIX28(&st_sincos);

    /*
     * TODO : CCAL_DIV uses 64-bit integer arithmetic,
     *        so it needs to be modified to 32-bit integer arithmetic.
     */
    temp0 = rm_motor_opl2less_safe_div_qint(ed, eq, MTR_Q_CURRENT + MTR_Q_CURRENT - MTR_Q_CURRENT);
    temp0 = CCAL_MUL(id, temp0, MTR_Q_CURRENT + MTR_Q_CURRENT - MTR_Q_CURRENT);
    temp1 = rm_motor_opl2less_safe_div_qint(torque_current,
                                            st_sincos.cos,
                                            MTR_Q_CURRENT + MTR_Q_SIN_COS_DSP - MTR_Q_CURRENT);
    temp_iq_ref = temp1 - temp0;

    return temp_iq_ref;
}                                      /* End of function rm_motor_speed_opl2less_iq_calc */

/***********************************************************************************************************************
 * @brief Calculates the torque current required to eliminate phase error during the transition from open-loop to sensor-less (FOC) control.
 *
 * This function determines the necessary torque-producing current based on the motor's physical parameters, the transition duration,
 * the reference d-axis current in open-loop mode, and the phase error (filtered with a low-pass filter). It helps ensure smooth
 * synchronization by compensating for accumulated phase error when switching control modes.
 *
 * @param[in] p_motor              Pointer to motor parameter/ramp data structure (motor_parameter_pu_t)
 * @param[in] f4_opl2less_sw_time  Transition period [s] from open-loop to sensor-less (FOC) control
 * @param[in] f4_ol_id_ref         d-axis current reference in open-loop drive mode
 * @param[in] f4_phase_err_rad_lpf Phase error [rad], low-pass filtered
 *
 * @return     Torque current required [A] for phase error compensation during transition
 ***********************************************************************************************************************/
ccal_num_t rm_motor_opl2less_torque_current_calc (const motor_parameter_pu_t * p_motor,
                                                  ccal_num_t                   opl2less_sw_time,
                                                  ccal_num_t                   ol_id_ref,
                                                  ccal_num_t                   phase_err_rad_lpf)
{
    ccal_num_t  temp0;
    ccal_num_t  temp1;
    ccal_num_t  delta_i_gamma;
    ccal_num_t  init_phase_err_rad;
    ccal_num_t  opl_torque_current;
    st_sincos28 st_sincos;

    init_phase_err_rad  = phase_err_rad_lpf;
    st_sincos.angle_rad = init_phase_err_rad;
    R_motor_sincos_FIX28(&st_sincos);

    /* Torque current calculation for switching open-loop to sensor-less */
    temp0 = CCAL_DIV(p_motor->mtr_j,
                     p_motor->u2_mtr_pp * p_motor->mtr_m,
                     MTR_Q_CURRENT + MTR_Q_BEMF_CONST - MTR_Q_INERTIA);
    temp1 = CCAL_MUL(opl2less_sw_time, opl2less_sw_time, MTR_Q_SWTIME + MTR_Q_SWTIME - MTR_Q_SWTIME);
    temp1 = rm_motor_opl2less_safe_div_qint((OL2LESS_MULTIPLE_TWO * init_phase_err_rad),
                                            temp1,
                                            MTR_Q_ANGLE + MTR_Q_SWTIME - MTR_Q_ANGLE);
    delta_i_gamma      = CCAL_MUL(temp0, temp1, MTR_Q_INERTIA + MTR_Q_ANGLE - MTR_Q_CURRENT);
    opl_torque_current = CCAL_MUL(ol_id_ref, st_sincos.sin, MTR_Q_CURRENT + MTR_Q_SIN_COS_DSP - MTR_Q_CURRENT);

    opl_torque_current += delta_i_gamma;

    return opl_torque_current;
}                                      /* End of function rm_motor_speed_opl2less_torque_current_calc */
