/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "rm_motor_sensor_bemf_pu_bind.h"
#include "rm_motor_shared_pu_scale.h"

void rm_motor_sensor_bemf_pu_bind (motor_sensor_bemf_fixed_instance_signals_ctrl_t * p_signals,
                                   const motor_per_unit_parameter_t                * p_pu,
                                   motor_parameter_pu_t                            * p_motor_pu)
{
    float f4_pu_sf_pll = motor_pu_sf_pll(p_pu);

    p_signals->pu = *p_pu;
    p_signals->bemf_obs_ctrl.pu_elec_frequency                = p_pu->pu_elec_frequency;
    p_signals->bemf_obs_ctrl.pu_sf_res                        = motor_pu_sf_res(p_pu);
    p_signals->bemf_obs_ctrl.p_motor_pu                       = p_motor_pu;
    p_signals->ol_adjust_ctrl.bemf_obs_ctrl.pu_elec_frequency = p_pu->pu_elec_frequency;
    p_signals->ol_adjust_ctrl.bemf_obs_ctrl.pu_sf_res         = motor_pu_sf_res(p_pu);
    p_signals->ol_adjust_ctrl.bemf_obs_ctrl.p_motor_pu        = p_motor_pu;
    p_signals->pll_est_ctrl.pu_pll_kp                  = f4_pu_sf_pll;
    p_signals->pll_est_ctrl.pu_pll_kidt                = f4_pu_sf_pll;
    p_signals->ol_adjust_ctrl.pll_est_ctrl.pu_pll_kp   = f4_pu_sf_pll;
    p_signals->ol_adjust_ctrl.pll_est_ctrl.pu_pll_kidt = f4_pu_sf_pll;
    p_signals->openloop_ctrl.pu_sf_admittance          = motor_pu_sf_admittance(p_pu);
}
