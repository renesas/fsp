/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_fundlib.h"
#include "rm_motor_spdobserver.h"
#include "rm_motor_filter.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/
#define     MOTOR_SPEED_OBSERVER_HPF_OMEGA    (1.0F) /* natural frequency for speed observer HPF */

/***********************************************************************************************************************
 * Prototype definition of static functions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * @brief Initializes the internal variables of the speed observer.
 *
 * This function sets all internal state variables of the speed observer structure to their default values,
 * preparing it for operation. It also initializes the associated first-order low-pass filter.
 *
 * @param[in,out] p_sob  Pointer to the speed observer structure.
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_spdobserver_init (motor_spdobserver_t * p_sob)
{
    /* speed observer */
    p_sob->speed_rad             = CCAL_ZERO;
    p_sob->ref_torque            = CCAL_ZERO;
    p_sob->ref_pre_torque        = CCAL_ZERO;
    p_sob->ref_speed_rad         = CCAL_ZERO;
    p_sob->ref_pre_speed_rad     = CCAL_ZERO;
    p_sob->hpf_ref_speed_rad     = CCAL_ZERO;
    p_sob->hpf_ref_pre_speed_rad = CCAL_ZERO;
    p_sob->f4_hpf_omega          = MOTOR_SPEED_OBSERVER_HPF_OMEGA;
    rm_motor_filter_second_order_lpff_init(&p_sob->st_lpf);
}                                      /* End of function rm_motor_spdobserver_init */

/***********************************************************************************************************************
 * @brief Resets the internal variables of the speed observer.
 *
 * This function clears all state variables within the speed observer structure, preparing it for a fresh estimation cycle.
 * It also resets the associated second-order low-pass filter.
 *
 * @param[in,out] p_sob  Pointer to the speed observer structure.
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_spdobserver_reset (motor_spdobserver_t * p_sob)
{
    /* speed observer */
    p_sob->speed_rad             = CCAL_ZERO;
    p_sob->ref_torque            = CCAL_ZERO;
    p_sob->ref_pre_torque        = CCAL_ZERO;
    p_sob->ref_speed_rad         = CCAL_ZERO;
    p_sob->ref_pre_speed_rad     = CCAL_ZERO;
    p_sob->hpf_ref_speed_rad     = CCAL_ZERO;
    p_sob->hpf_ref_pre_speed_rad = CCAL_ZERO;
    rm_motor_filter_second_order_lpff_reset(&p_sob->st_lpf);
}                                      /* End of function rm_motor_spdobserver_reset */

/***********************************************************************************************************************
 * @brief Calculates and sets the gain parameters for the motor speed observer.
 *
 * This function computes the necessary gain values for both the high-pass filter (HPF) and the second-order low-pass filter (LPF) used in the speed observer.
 * The calculations are based on the observer's natural frequency, damping ratio, and the control period of the speed loop.
 *
 * @param[in,out] p_sob               Pointer to the speed observer structure.
 * @param[in]     f4_observer_omega   Observer natural frequency [Hz].
 * @param[in]     f4_observer_zeta    Observer damping ratio.
 * @param[in]     f4_outer_ctrl_period Control period for speed loop [s].
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_spdobserver_gain_calc (motor_spdobserver_t * p_sob,
                                     float                 f4_observer_omega,
                                     float                 f4_observer_zeta,
                                     float                 f4_outer_ctrl_period)
{
    float f4_temp0;
    float f4_temp1;
    float f4_temp2;
    float f4_omega_t;
    float f4_omega2_t;
    float f4_omega2_t2;
    float f4_base_frequency = 1.0F / p_sob->pu_mech_frequency;

    /* speed observer HPF */
    f4_temp0      = MOTOR_FUNDLIB_TWOPI * p_sob->f4_hpf_omega;
    f4_temp1      = MOTOR_FUNDLIB_MULTIPLE_2 / f4_outer_ctrl_period;
    p_sob->hpf_k1 = FIX_fromfloat((1.0F / (f4_temp0 + f4_temp1)) / p_sob->pu_mech_frequency, MTR_Q_SPEED_HPF);
    p_sob->hpf_k2 = FIX_fromfloat(f4_temp1 / f4_base_frequency, MTR_Q_SPEED_HPF);
    p_sob->hpf_k3 = FIX_fromfloat(-(1.0F - f4_temp1) / f4_base_frequency, MTR_Q_SPEED_HPF);

    /* speed observer */
    f4_omega_t   = (MOTOR_FUNDLIB_TWOPI * f4_observer_omega) * f4_outer_ctrl_period;
    f4_omega2_t  = f4_omega_t * (MOTOR_FUNDLIB_TWOPI * f4_observer_omega);
    f4_omega2_t2 = f4_omega2_t * f4_outer_ctrl_period;

    f4_temp0  = f4_observer_zeta * f4_omega_t;
    p_sob->k1 = FIX_fromfloat(((MOTOR_FUNDLIB_MULTIPLE_2 * (f4_temp0 + 1.0F)) / f4_omega2_t) /
                              p_sob->pu_mech_frequency,
                              MTR_Q_SPEED_LPF_CO);
    p_sob->k2 = FIX_fromfloat(((MOTOR_FUNDLIB_MULTIPLE_2 * (f4_temp0 - 1.0F)) / f4_omega2_t) /
                              p_sob->pu_mech_frequency,
                              MTR_Q_SPEED_LPF_CO);

#ifdef CCAL_QINT
    p_sob->st_lpf.u1_q_ka     = MTR_Q_SPEED_LPF_CO;
    p_sob->st_lpf.u1_q_kb     = MTR_Q_SPEED_LPF_CO;
    p_sob->st_lpf.u1_q_kc     = MTR_Q_SPEED_LPF_CO;
    p_sob->st_lpf.u1_q_in_out = MTR_Q_SPEED_MECH;
#endif
    f4_temp0              = MOTOR_FUNDLIB_MULTIPLE_4 / f4_omega2_t2;
    f4_temp1              = MOTOR_FUNDLIB_MULTIPLE_4 * f4_observer_zeta;
    f4_temp2              = (f4_temp1 / f4_omega_t) + 1.0F;
    f4_temp1              = -f4_temp1 / f4_omega_t;
    p_sob->st_lpf.gain_ka = FIX_fromfloat(1.0F / (f4_temp0 + f4_temp2), p_sob->st_lpf.u1_q_ka);
    p_sob->st_lpf.gain_kb = FIX_fromfloat(MOTOR_FUNDLIB_MULTIPLE_2 - (MOTOR_FUNDLIB_MULTIPLE_8 / f4_omega2_t2),
                                          p_sob->st_lpf.u1_q_kb);
    p_sob->st_lpf.gain_kc = FIX_fromfloat((MOTOR_FUNDLIB_MULTIPLE_4 / f4_omega2_t2) + (f4_temp1 + 1.0F),
                                          p_sob->st_lpf.u1_q_kc);
}                                      /* End of function rm_motor_spdobserver_gain_calc */

/***********************************************************************************************************************
 * @brief Speed observer function.
 *
 * Calculates the estimated speed of the motor using a high-pass filter (HPF) and a second-order low-pass filter (LPF).
 *
 * @param[in,out] p_sob       Pointer to the speed observer structure.
 * @param[in]     p_motor     Pointer to the motor parameter structure.
 * @param[in]     f4_iq_ref   Reference iq current [A].
 * @param[in]     f4_speed_mech Mechanical Motor speed [rad/s].
 *
 * @return Estimated mechanical speed from the observer [rad/s].
 ***********************************************************************************************************************/
ccal_num_t rm_motor_spdobserver (motor_spdobserver_t  * p_sob,
                                 motor_parameter_pu_t * p_motor,
                                 ccal_num_t             iq_ref,
                                 ccal_num_t             speed_rad)
{
    ccal_num_t temp0;
    ccal_num_t temp1;
    ccal_num_t temp2;
    ccal_num_t sob_ref_speed;

    /* HPF */
    p_sob->ref_pre_torque = p_sob->ref_torque;
    p_sob->ref_torque     = CCAL_MUL(iq_ref, p_motor->mtr_m, MTR_Q_CURRENT + MTR_Q_BEMF_CONST - MTR_Q_TORQUE);
    temp1                 = CCAL_MUL(p_sob->hpf_k2,
                                     (p_sob->ref_torque - p_sob->ref_pre_torque),
                                     MTR_Q_SPEED_HPF + MTR_Q_TORQUE - MTR_Q_SPEED_MECH);
    p_sob->hpf_ref_pre_speed_rad = p_sob->hpf_ref_speed_rad;
    temp2 = CCAL_MUL(p_sob->hpf_k3,
                     p_sob->hpf_ref_pre_speed_rad,
                     MTR_Q_SPEED_HPF + MTR_Q_SPEED_MECH - MTR_Q_SPEED_MECH);
    p_sob->hpf_ref_speed_rad = CCAL_MUL(p_sob->hpf_k1,
                                        (temp1 + temp2),
                                        MTR_Q_SPEED_HPF + MTR_Q_SPEED_MECH - MTR_Q_SPEED_MECH);

    temp0 = CCAL_DIV((p_motor->u2_mtr_pp << MTR_Q_PP), p_motor->mtr_j, MTR_Q_PP + MTR_Q_INERTIA - MTR_Q_PP);
    temp1 = CCAL_MUL(temp0, p_sob->hpf_ref_speed_rad, MTR_Q_PP + MTR_Q_SPEED_MECH - MTR_Q_SPEED_MECH);
    temp2 = CCAL_MUL(temp0, p_sob->hpf_ref_pre_speed_rad, MTR_Q_PP + MTR_Q_SPEED_MECH - MTR_Q_SPEED_MECH);

    /* 2nd LPF */
    temp1 = CCAL_MUL(p_sob->k1, temp1, MTR_Q_SPEED_LPF_CO + MTR_Q_SPEED_MECH - MTR_Q_SPEED_MECH);
    temp2 = CCAL_MUL(p_sob->k2, temp2, MTR_Q_SPEED_LPF_CO + MTR_Q_SPEED_MECH - MTR_Q_SPEED_MECH);
    p_sob->ref_pre_speed_rad = p_sob->ref_speed_rad;
    p_sob->ref_speed_rad     = temp1 + temp2 - p_sob->ref_pre_speed_rad;

    p_sob->speed_rad = p_sob->ref_speed_rad + speed_rad;

    /* 2nd order LPF */
    sob_ref_speed = rm_motor_filter_second_order_lpff(&p_sob->st_lpf, p_sob->speed_rad);

    return sob_ref_speed;
}                                      /* End of function rm_motor_spdobserver */
