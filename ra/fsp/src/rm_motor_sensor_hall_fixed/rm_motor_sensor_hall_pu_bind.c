/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "rm_motor_sensor_hall_pu_bind.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_pu_scale.h"

/* Electrical speed thresholds are declared in SI [rad/s elec] and quantized once here so that the
 * carrier-rate path stays integer-only on the FPU-less RA2T1. */
#define MOTOR_SENSOR_HALL_PU_BIND_AVOID_ZERO_DIV_RADS     (0.01F)
#define MOTOR_SENSOR_HALL_PU_BIND_SPEED_LIMIT_MIN_RADS    (1.0F)

/* Exclusive upper bound of Q(MTR_Q_AFREQ_ELEC) in PU: (INT32_MAX + 1) / 2^MTR_Q_AFREQ_ELEC. */
#define MOTOR_SENSOR_HALL_PU_BIND_AFREQ_ELEC_PU_LIMIT     ((float) (1UL << (31 - MTR_Q_AFREQ_ELEC)))

static ccal_num_t rm_motor_sensor_hall_pu_bind_afreq_elec_sat(const motor_per_unit_parameter_t * p_pu,
                                                              float                              f4_value_rads);

void rm_motor_sensor_hall_pu_bind (motor_sensor_hall_fixed_instance_signals_ctrl_t * p_signals,
                                   const motor_per_unit_parameter_t                * p_pu,
                                   const motor_sensor_hall_fixed_extended_cfg_t    * p_extended_cfg)
{
    p_signals->pu = *p_pu;

    p_signals->speed_avoid_zero_div =
        motor_scale_afreq_elec_from_si(p_pu, MOTOR_SENSOR_HALL_PU_BIND_AVOID_ZERO_DIV_RADS);
    p_signals->speed_limit_min =
        motor_scale_afreq_elec_from_si(p_pu, MOTOR_SENSOR_HALL_PU_BIND_SPEED_LIMIT_MIN_RADS);

    /* The configured threshold is SI, so it follows the runtime PU anchor of the inner loop. */
    p_signals->speed_mix_switch_threshold =
        rm_motor_sensor_hall_pu_bind_afreq_elec_sat(p_pu, p_extended_cfg->speed_mix_switch_threshold);
    p_signals->angle_correct = FIX_fromfloat(p_extended_cfg->angle_correct, MTR_Q_ANGLE);
}

/* SI [rad/s elec] -> Q(MTR_Q_AFREQ_ELEC) PU, saturated to [0, INT32_MAX] because FIX_fromfloat() is
 * undefined when the scaled value does not fit in int32_t (user-configurable value). */
static ccal_num_t rm_motor_sensor_hall_pu_bind_afreq_elec_sat (const motor_per_unit_parameter_t * p_pu,
                                                               float                              f4_value_rads)
{
    ccal_num_t ret;
    float      f4_value_pu = f4_value_rads * p_pu->pu_elec_frequency;

    if (!(f4_value_pu > 0.0F))
    {
        ret = CCAL_ZERO;
    }
    else if (f4_value_pu >= MOTOR_SENSOR_HALL_PU_BIND_AFREQ_ELEC_PU_LIMIT)
    {
        ret = INT32_MAX;
    }
    else
    {
        ret = motor_scale_afreq_elec_from_si(p_pu, f4_value_rads);
    }

    return ret;
}
