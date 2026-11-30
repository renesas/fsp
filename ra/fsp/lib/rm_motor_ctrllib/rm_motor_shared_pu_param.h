/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * File Name   : rm_motor_shared_pu_param.h
 * Description : Per-Unit (PU) normalization anchor. Type definition only.
 ***********************************************************************************************************************/

#ifndef RM_MOTOR_SHARED_PU_PARAM_H
#define RM_MOTOR_SHARED_PU_PARAM_H

#ifdef CCAL_QINT                       /* fixed32 only. Never expose this type to fpu32. */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Per-Unit (PU) scale factors and their reciprocals (base quantities).
 *
 * The values originate from L1 (MDF properties) and are owned by L2. L3 algorithms never read them:
 * this header defines the contract, not the unit system itself, so L3 stays independent.
 *
 * `pu_*`   : SI -> PU multiplier  (pu_current = 1 / base_current_a)
 * `base_*` : PU -> SI multiplier, derived once by L2 (motor_scale_init()) so that the hot path
 *            never needs a floating-point division.
 */
typedef struct st_motor_per_unit_parameter
{
    /* Scale factors (SI -> PU). Supplied by L1. */
    float pu_current;                  ///< = 1 / base_current_a
    float pu_voltage;                  ///< = 1 / base_voltage_v
    float pu_mech_frequency;           ///< = 1 / base_mech_freq_rads
    float pu_elec_frequency;           ///< = 1 / base_elec_freq_rads

    /* Base quantities (PU -> SI). Derived by L2 at Open(); do not initialize from L1. */
    float base_current_a;              ///< Base current [A]
    float base_voltage_v;              ///< Base voltage [V]
    float base_mech_freq_rads;         ///< Base mechanical angular speed [rad/s]
    float base_elec_freq_rads;         ///< Base electrical angular frequency [rad/s]
    float sf_speed_mech_to_si;         ///< Combined scale factor for PU QINT -> SI speed_mech float
} motor_per_unit_parameter_t;

#endif                                 /* CCAL_QINT */

#endif                                 /* RM_MOTOR_SHARED_PU_PARAM_H */
