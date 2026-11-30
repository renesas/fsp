/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "rm_motor_pm_foc_pu_bind.h"
#include "rm_motor_shared_pu_scale.h"

void rm_motor_pm_foc_pu_bind_inner (motor_pm_foc_inner_fixed_instance_ctrl_t * p_ctrl,
                                    const motor_per_unit_parameter_t         * p_pu,
                                    motor_parameter_pu_t                     * p_motor_pu)
{
    p_ctrl->signals.id_pi_ctrl.pu_sf_kp         = motor_pu_sf_res(p_pu);
    p_ctrl->signals.id_pi_ctrl.pu_sf_kidt       = motor_pu_sf_res(p_pu);
    p_ctrl->signals.iq_pi_ctrl.pu_sf_kp         = motor_pu_sf_res(p_pu);
    p_ctrl->signals.iq_pi_ctrl.pu_sf_kidt       = motor_pu_sf_res(p_pu);
    p_ctrl->signals.to_pos_speed.p_motor_params = p_motor_pu;
}

void rm_motor_pm_foc_pu_bind_outer (motor_pm_foc_outer_fixed_instance_ctrl_t * p_ctrl,
                                    const motor_per_unit_parameter_t         * p_pu)
{
    float f4_pu_sf_asr = motor_pu_sf_asr_mech(p_pu);

    p_ctrl->signals.speed_pi_ctrl.pu_sf_kp                = f4_pu_sf_asr;
    p_ctrl->signals.speed_pi_ctrl.pu_sf_kidt              = f4_pu_sf_asr;
    p_ctrl->signals.flux_weakening_ctrl.pu_voltage        = p_pu->pu_voltage;
    p_ctrl->signals.speed_observer_ctrl.pu_mech_frequency = p_pu->pu_mech_frequency;
    p_ctrl->signals.extobserver_ctrl.pu_mech_frequency    = p_pu->pu_mech_frequency;
    p_ctrl->signals.extobserver_ctrl.pu_current           = p_pu->pu_current;
    p_ctrl->signals.extobserver_ctrl.pu_sf_torque         = motor_pu_sf_torque_mech(p_pu);
}
