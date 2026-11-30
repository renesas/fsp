/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SENSOR_BEMF_PU_BIND_H
#define RM_MOTOR_SENSOR_BEMF_PU_BIND_H

#include "rm_motor_sensor_bemf_fixed.h"

void rm_motor_sensor_bemf_pu_bind(motor_sensor_bemf_fixed_instance_signals_ctrl_t * p_signals,
                                  const motor_per_unit_parameter_t                * p_pu,
                                  motor_parameter_pu_t                            * p_motor_pu);

#endif                                 /* RM_MOTOR_SENSOR_BEMF_PU_BIND_H */
