/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef R_MOTOR_EXTOBSERVER_H
 #define R_MOTOR_EXTOBSERVER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
 #include "rm_motor_fundlib.h"
 #include "rm_motor_shared_ccal_types.h"
 #include "rm_motor_shared_qformat.h"

/***********************************************************************************************************************
 * Global structure
 ***********************************************************************************************************************/

/* Main structure */
typedef struct st_motor_extobserver
{
 #ifdef CCAL_QINT
    float pu_mech_frequency;                /* Mechanical angular-speed PU scale factor */
    float pu_current;                       /* Current PU scale factor */
    float pu_sf_torque;                     /* Torque PU scale factor */
 #endif

    /* Design-time-only parameters (SI, float). Read solely by rm_motor_extobserver_natural_freq_set()/
     * rm_motor_extobserver_inertia_set() to (re)compute the CCAL gains below; never touched by the
     * per-cycle hot path (rm_motor_extobserver_start()). */
    float f4_inertia_kgms2;                 /* The total inertia of system */
    float f4_ctrl_period_s;                 /* The interval of estimator execution */
    float f4_natural_freq_hz;               /* The natural frequency [Hz] */

    /* Runtime (CCAL/PU) state and gains, consumed by rm_motor_extobserver_start(). The disturbance-
     * estimator gain and the inertia reciprocal are pre-multiplied by the (fixed) control period at
     * design time -- same "gain*dt" idiom used elsewhere for PI controllers (kidt) -- so the per-cycle
     * recursion needs no extra period multiply. */
    ccal_num_t         gain_distb_est_dt;   /* Disturbance-estimator gain * dt (Q_MTR_Q_EXTOBS_GAIN_DISTB_DT) */
    ccal_num_t         gain_speed_est_dt;   /* Speed-estimator gain * dt, dimensionless (Q_MTR_Q_EXTOBS_GAIN_SPD_DT) */
    ccal_num_t         inv_inertia_dt;      /* (1/J) * dt (Q_MTR_Q_EXTOBS_INV_INERTIA_DT) */
    ccal_num_t         estimated_distb;     /* The estimated disturbance torque, PU (MTR_Q_TORQUE) */
    ccal_num_t         estimated_speed;     /* The estimated speed, PU (MTR_Q_SPEED_MECH) */
    ccal_num_t         nominal_cur_peak;    /* Nominal current peak, PU (MTR_Q_CURRENT) */
    ccal_num_t         nominal_cur;         /* Nominal current, PU (MTR_Q_CURRENT) */
    ccal_num_t         outputlim_start_rad; /* PU (MTR_Q_SPEED_MECH) */
    ccal_num_t         outputlim_end_rad;   /* PU (MTR_Q_SPEED_MECH) */
    motor_common_lpf_t st_lpf;              /* The LPF (operates in the AFREQ domain) */
} motor_extobserver_t;

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

void rm_motor_extobserver_init(motor_extobserver_t * p_st_extobs,
                               float                 f4_natural_freq_hz,
                               float                 f4_ctrl_period_s,
                               float                 f4_inertia_kgms2,
                               float                 f4_outputlim_start,
                               float                 f4_outputlim_end,
                               float                 f4_nominal_current);
void rm_motor_extobserver_reset(motor_extobserver_t * p_st_extobs);
void rm_motor_extobserver_start(motor_extobserver_t * p_st_extobs, ccal_num_t torque_cmd_nm,
                                ccal_num_t speed_rad);
ccal_num_t rm_motor_extobserver_mech_speed_get(motor_extobserver_t * p_st_extobs);
ccal_num_t rm_motor_extobserver_disturbance_get(motor_extobserver_t * p_st_extobs);
void       rm_motor_extobserver_natural_freq_set(motor_extobserver_t * p_st_extobs,
                                                 float                 f4_natural_freq_hz,
                                                 float                 f4_ctrl_period_s);
void       rm_motor_extobserver_init_speed_set(motor_extobserver_t * p_st_extobs, ccal_num_t speed_rad);
void       rm_motor_extobserver_inertia_set(motor_extobserver_t * p_st_extobs, float f4_inertia_kgms2);
void       rm_motor_extobserver_current_limit_set(motor_extobserver_t * p_st_extobs, float f4_nominal_current);
ccal_num_t rm_motor_extobserver_disturbance_current_limit(motor_extobserver_t * p_st_extobs,
                                                          ccal_num_t            speed_rad,
                                                          ccal_num_t            disturb_current);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* R_MOTOR_EXTOBSERVER_H */
