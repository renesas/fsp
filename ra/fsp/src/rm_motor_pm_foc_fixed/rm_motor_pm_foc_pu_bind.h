/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_PM_FOC_PU_BIND_H
#define RM_MOTOR_PM_FOC_PU_BIND_H

#include "rm_motor_pm_foc_fixed.h"

void rm_motor_pm_foc_pu_bind_inner(motor_pm_foc_inner_fixed_instance_ctrl_t * p_ctrl,
                                   const motor_per_unit_parameter_t         * p_pu,
                                   motor_parameter_pu_t                     * p_motor_pu);
void rm_motor_pm_foc_pu_bind_outer(motor_pm_foc_outer_fixed_instance_ctrl_t * p_ctrl,
                                   const motor_per_unit_parameter_t         * p_pu);

#endif                                 /* RM_MOTOR_PM_FOC_PU_BIND_H */
