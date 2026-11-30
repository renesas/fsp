/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_FUNDLIB_H
 #define RM_MOTOR_FUNDLIB_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
 #include <stdint.h>
 #include "rm_motor_shared_ccal_types.h"
 #include "rm_motor_shared_constants.h"

 #ifdef __cplusplus
extern "C" {
 #endif

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* First order LPF structure */
typedef struct motor_common_lpf
{
 #ifdef CCAL_QINT
    ccal_num_t pre_output;             ///< Previous value of output (CCAL)
    ccal_num_t pre_input;              ///< Previous value of input (CCAL)
    ccal_num_t omega_t;                ///< Calculate value (CCAL)
    ccal_num_t gain_ka;                ///< LPF gain (CCAL)
    ccal_num_t gain_kb;                ///< LPF gain (CCAL)
    uint8_t    u1_q_ka;                ///< Q-format for gain_ka
    uint8_t    u1_q_kb;                ///< Q-format for gain_kb
    uint8_t    u1_q_in_out;            ///< Q-format for input/output
 #else
    float f4_pre_output;               ///< Previous value of output
    float f4_pre_input;                ///< Previous value of input
    float f4_omega_t;                  ///< Calculate value
    float f4_gain_ka;                  ///< LPF gain
    float f4_gain_kb;                  ///< LPF gain
 #endif
} motor_common_lpf_t;

/* Motor parameters, source form (rule B).
 * SI units, float. Written by L1 (generated configuration / ICS) and L2 only; L3 never sees it.
 * This is the single point of truth: motor_parameter_pu_t is derived from it. */
typedef struct st_motor_parameter_si
{
    uint16_t u2_mtr_pp;                ///< Pole pairs
    float    f4_mtr_r;                 ///< Resistance [ohm]
    float    f4_mtr_ld;                ///< Inductance for d-axis [H]
    float    f4_mtr_lq;                ///< Inductance for q-axis [H]
    float    f4_mtr_m;                 ///< Magnet flux [Wb]
    float    f4_mtr_j;                 ///< Rotor inertia [kgm^2]
    float    f4_mtr_nominal_current;   ///< Rated current [Arms]
} motor_parameter_si_t;

/* Motor parameters, derived form (rule B).
 * PU / Q-format. Derived by L2 (rm_motor_param_si_to_pu()); L3 only reads it.
 * Never write these fields from L1: go through motor_parameter_si_t + parameterUpdate(). */
typedef struct st_motor_parameter_pu
{
    uint16_t   u2_mtr_pp;              ///< Pole pairs
    ccal_num_t mtr_r;                  ///< Resistance (PU, MTR_Q_RESISTANCE)
    ccal_num_t mtr_ld;                 ///< Inductance for d-axis (PU, MTR_Q_INDUCTANCE)
    ccal_num_t mtr_lq;                 ///< Inductance for q-axis (PU, MTR_Q_INDUCTANCE)
    ccal_num_t mtr_m;                  ///< Magnet flux (PU, MTR_Q_BEMF_CONST)
    ccal_num_t mtr_j;                  ///< Rotor inertia (legacy PU scaling, retained in Phase 4)
    ccal_num_t mtr_nominal_current;    ///< Rated current (PU, MTR_Q_CURRENT)
} motor_parameter_pu_t;

/* Design parameter structure */
typedef struct motor_design_param
{
    float omega;                       ///< Natural frequency[Hz] for loop gain design (SI, design input)
    float zeta;                        ///< Damping ratio for loop gain design (dimensionless, design input)
} motor_design_param_t;

/* Second order LPF structure */
typedef struct st_motor_fundlib_2nd_lpf
{
 #ifdef CCAL_QINT
    ccal_num_t pre_output;             /* Previous value of output */
    ccal_num_t pre2_output;            /* Before last value of output */
    ccal_num_t pre_input;              /* Previous value of input */
    ccal_num_t pre2_input;             /* Before last value of input */
    ccal_num_t gain_ka;                /* LPF gain */
    ccal_num_t gain_kb;                /* LPF gain */
    ccal_num_t gain_kc;                /* LPF gain */
    uint8_t    u1_q_ka;                /* Q-format of gain ka */
    uint8_t    u1_q_kb;                /* Q-format of gain kb */
    uint8_t    u1_q_kc;                /* Q-format of gain kc */
    uint8_t    u1_q_in_out;            /* Q-format of pre-out and pre-input */
 #else
    float f4_pre_output;               /* Previous value of output */
    float f4_pre2_output;              /* Before last value of output */
    float f4_pre_input;                /* Previous value of input */
    float f4_pre2_input;               /* Before last value of input */
    float f4_omega_t;                  /* Calculate value */
    float f4_omega2_t;                 /* Calculate value */
    float f4_omega2_t2;                /* Calculate value */
    float f4_gain_ka;                  /* LPF gain */
    float f4_gain_kb;                  /* LPF gain */
    float f4_gain_kc;                  /* LPF gain */
 #endif
} motor_fundlib_2nd_lpf_t;

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/
ccal_num_t rm_motor_fundlib_limitfabs(ccal_num_t value, ccal_num_t limit_value);

ccal_num_t rm_motor_sample_delay_comp(ccal_num_t angle_rad,
                                      ccal_num_t speed_rad,
                                      ccal_num_t ctrl_period,
                                      ccal_num_t magnitude);
ccal_num_t rm_motor_sample_delay_comp_precalc(ccal_num_t angle_rad,
                                              ccal_num_t speed_rad,
                                              ccal_num_t ctrl_period_magnitude);

 #ifdef __cplusplus
}
 #endif

#endif                                 // RM_MOTOR_FUNDLIB_H
