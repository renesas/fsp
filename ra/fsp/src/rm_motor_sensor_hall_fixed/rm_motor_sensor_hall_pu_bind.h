/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SENSOR_HALL_PU_BIND_H
 #define RM_MOTOR_SENSOR_HALL_PU_BIND_H

 #include "rm_motor_sensor_hall_fixed.h"

 #ifdef __cplusplus
extern "C" {
 #endif

void rm_motor_sensor_hall_pu_bind(motor_sensor_hall_fixed_instance_signals_ctrl_t * p_signals,
                                  const motor_per_unit_parameter_t                * p_pu,
                                  const motor_sensor_hall_fixed_extended_cfg_t    * p_extended_cfg);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_SENSOR_HALL_PU_BIND_H */
