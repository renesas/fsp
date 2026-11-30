/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SHARED_PU_SCALE_H
#define RM_MOTOR_SHARED_PU_SCALE_H

#include "rm_motor_shared_pu_param.h"

#ifdef CCAL_QINT

 #include "rm_motor_shared_qformat.h"
 #include "rm_motor_shared_qmacros.h"
 #include "rm_motor_fundlib.h"

static inline void motor_scale_init (motor_per_unit_parameter_t * p_pu)
{
    p_pu->base_current_a      = 1.0F / p_pu->pu_current;
    p_pu->base_voltage_v      = 1.0F / p_pu->pu_voltage;
    p_pu->base_mech_freq_rads = 1.0F / p_pu->pu_mech_frequency;
    p_pu->base_elec_freq_rads = 1.0F / p_pu->pu_elec_frequency;
    p_pu->sf_speed_mech_to_si = p_pu->base_mech_freq_rads * (1.0F / (float) (1UL << MTR_Q_SPEED_MECH));
}

static inline float motor_pu_sf_res (const motor_per_unit_parameter_t * p_pu)
{
    return p_pu->pu_voltage / p_pu->pu_current;
}

static inline float motor_pu_sf_ind (const motor_per_unit_parameter_t * p_pu)
{
    return p_pu->pu_voltage / p_pu->pu_current / p_pu->pu_elec_frequency;
}

static inline float motor_pu_sf_flux (const motor_per_unit_parameter_t * p_pu)
{
    return p_pu->pu_voltage / p_pu->pu_elec_frequency;
}

static inline float motor_pu_sf_torque_mech (const motor_per_unit_parameter_t * p_pu)
{
    return p_pu->pu_current * p_pu->pu_voltage / p_pu->pu_mech_frequency;
}

static inline float motor_pu_sf_asr_mech (const motor_per_unit_parameter_t * p_pu)
{
    return p_pu->pu_current / p_pu->pu_mech_frequency;
}

static inline float motor_pu_sf_admittance (const motor_per_unit_parameter_t * p_pu)
{
    return p_pu->pu_elec_frequency / p_pu->pu_voltage;
}

static inline float motor_pu_sf_pll (const motor_per_unit_parameter_t * p_pu)
{
    return p_pu->pu_elec_frequency;
}

static inline ccal_num_t motor_scale_curr_from_si (const motor_per_unit_parameter_t * p_pu, float f4_value)
{
    return FIX_fromfloat(f4_value * p_pu->pu_current, MTR_Q_CURRENT);
}

static inline ccal_num_t motor_scale_volt_from_si (const motor_per_unit_parameter_t * p_pu, float f4_value)
{
    return FIX_fromfloat(f4_value * p_pu->pu_voltage, MTR_Q_VOLTAGE);
}

static inline ccal_num_t motor_scale_afreq_elec_from_si (const motor_per_unit_parameter_t * p_pu, float f4_value)
{
    return FIX_fromfloat(f4_value * p_pu->pu_elec_frequency, MTR_Q_AFREQ_ELEC);
}

static inline ccal_num_t motor_scale_speed_mech_from_si (const motor_per_unit_parameter_t * p_pu, float f4_value)
{
    return FIX_fromfloat(f4_value * p_pu->pu_mech_frequency, MTR_Q_SPEED_MECH);
}

static inline ccal_num_t motor_scale_res_from_si (const motor_per_unit_parameter_t * p_pu, float f4_value)
{
    return FIX_fromfloat(f4_value * p_pu->pu_voltage / p_pu->pu_current, MTR_Q_RESISTANCE);
}

static inline ccal_num_t motor_scale_ind_from_si (const motor_per_unit_parameter_t * p_pu, float f4_value)
{
    return FIX_fromfloat(f4_value * p_pu->pu_voltage / p_pu->pu_current / p_pu->pu_elec_frequency, MTR_Q_INDUCTANCE);
}

static inline ccal_num_t motor_scale_flux_from_si (const motor_per_unit_parameter_t * p_pu, float f4_value)
{
    return FIX_fromfloat(f4_value * p_pu->pu_voltage / p_pu->pu_elec_frequency, MTR_Q_BEMF_CONST);
}

static inline ccal_num_t motor_scale_inertia_from_si (const motor_per_unit_parameter_t * p_pu, float f4_value)
{
    return FIX_fromfloat(f4_value * p_pu->pu_voltage / p_pu->pu_current / p_pu->pu_elec_frequency, MTR_Q_INERTIA);
}

static inline float motor_scale_curr_to_si (const motor_per_unit_parameter_t * p_pu, ccal_num_t value)
{
    return FIX_tofloat(value, MTR_Q_CURRENT) * p_pu->base_current_a;
}

static inline float motor_scale_volt_to_si (const motor_per_unit_parameter_t * p_pu, ccal_num_t value)
{
    return FIX_tofloat(value, MTR_Q_VOLTAGE) * p_pu->base_voltage_v;
}

static inline float motor_scale_afreq_elec_to_si (const motor_per_unit_parameter_t * p_pu, ccal_num_t value)
{
    return FIX_tofloat(value, MTR_Q_AFREQ_ELEC) * p_pu->base_elec_freq_rads;
}

static inline float motor_scale_angle_to_si (ccal_num_t value)
{
    return FIX_tofloat(value, MTR_Q_ANGLE);
}

static inline float motor_scale_speed_mech_to_si (const motor_per_unit_parameter_t * p_pu, ccal_num_t value)
{
    return (float) value * p_pu->sf_speed_mech_to_si;
}

static inline float motor_scale_ctrl_time_to_si (const motor_per_unit_parameter_t * p_pu, ccal_num_t value)
{
    return FIX_tofloat(value, MTR_Q_CTRL_TIME) * p_pu->pu_elec_frequency;
}

static inline float motor_scale_raw_time_to_si (ccal_num_t value)
{
    return FIX_tofloat(value, MTR_Q_ANGLE);
}

static inline void rm_motor_param_si_to_pu (const motor_parameter_si_t       * p_si,
                                            const motor_per_unit_parameter_t * p_pu,
                                            motor_parameter_pu_t             * p_out)
{
    p_out->u2_mtr_pp           = p_si->u2_mtr_pp;
    p_out->mtr_r               = motor_scale_res_from_si(p_pu, p_si->f4_mtr_r);
    p_out->mtr_ld              = motor_scale_ind_from_si(p_pu, p_si->f4_mtr_ld);
    p_out->mtr_lq              = motor_scale_ind_from_si(p_pu, p_si->f4_mtr_lq);
    p_out->mtr_m               = motor_scale_flux_from_si(p_pu, p_si->f4_mtr_m);
    p_out->mtr_j               = motor_scale_inertia_from_si(p_pu, p_si->f4_mtr_j);
    p_out->mtr_nominal_current = motor_scale_curr_from_si(p_pu, p_si->f4_mtr_nominal_current);
}

#endif                                 /* CCAL_QINT */

#endif                                 /* RM_MOTOR_SHARED_PU_SCALE_H */
