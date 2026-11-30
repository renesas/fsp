/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_PI_CONTROL_H
 #define RM_MOTOR_PI_CONTROL_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
 #include "rm_motor_shared_ccal_types.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Structure definitions
 ***********************************************************************************************************************/
 #ifdef CCAL_QINT

/* QINT version: all dynamic fields stored in PU fixed-point (ccal_num_t) */
typedef struct st_pi_ctrl
{
    float      pu_sf_kp;               /* Proportional gain PU scale factor */
    float      pu_sf_kidt;             /* Integral gain PU scale factor */
    uint8_t    u1_q_kp;                /* Q-format of proportional gain */
    uint8_t    u1_q_ki;                /* Q-format of integral gain */
    uint8_t    u1_q_err;               /* Q-format of error value */
    uint8_t    u1_q_intg;              /* Q-format of integral term */
    uint8_t    u1_q_kp_shift;          /* Precomputed right shift for proportional term */
    uint8_t    u1_q_ki_shift;          /* Precomputed right shift for integral term */
    uint8_t    u1_q_kp_shift_hi;       /* Precomputed high right shift for proportional term */
    uint8_t    u1_q_kp_shift_lo;       /* Precomputed low right shift for proportional term */
    uint8_t    u1_q_ki_shift_hi;       /* Precomputed high right shift for integral term */
    uint8_t    u1_q_ki_shift_lo;       /* Precomputed low right shift for integral term */
    ccal_num_t err;                    /* Error */
    ccal_num_t kp;                     /* Gain of proportional term */
    ccal_num_t ki;                     /* Gain of integral term */
    ccal_num_t refi;                   /* Buffer of integral term */
    ccal_num_t ilimit;                 /* Limit of integral term */
} pi_ctrl_t;
 #else

/* Float version: original layout used by fpu32 implementation
 * Note: This is a temporary fix for the issue in which the mbd_build makefile builds all contents under the lib directory.
 * The fix is required until each project's makefile is modified to correctly select the appropriate folders using QINT and FLOAT. Once those changes are made, this workaround can be removed.
 */
typedef struct st_pi_ctrl
{
    float f4_err;                      /* Error */
    float f4_kp;                       /* Gain of proportional term */
    float f4_ki;                       /* Gain of integral term */
    float f4_refi;                     /* Buffer of integral term */
    float f4_ilimit;                   /* Limit of integral term */
} pi_ctrl_t;
 #endif

static inline void rm_motor_pi_ctrl_shift_update (pi_ctrl_t * p_st_pi_ctrl)
{
    uint8_t kp_shift = (uint8_t) (p_st_pi_ctrl->u1_q_err + p_st_pi_ctrl->u1_q_kp - p_st_pi_ctrl->u1_q_intg);
    uint8_t ki_shift = (uint8_t) (p_st_pi_ctrl->u1_q_err + p_st_pi_ctrl->u1_q_ki - p_st_pi_ctrl->u1_q_intg);
    p_st_pi_ctrl->u1_q_kp_shift    = kp_shift;
    p_st_pi_ctrl->u1_q_ki_shift    = ki_shift;
    p_st_pi_ctrl->u1_q_kp_shift_hi = kp_shift >> 1;
    p_st_pi_ctrl->u1_q_kp_shift_lo = kp_shift - (kp_shift >> 1);
    p_st_pi_ctrl->u1_q_ki_shift_hi = ki_shift >> 1;
    p_st_pi_ctrl->u1_q_ki_shift_lo = ki_shift - (ki_shift >> 1);
}

/***********************************************************************************************************************
 * Global function definitions
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

ccal_num_t rm_motor_pi_ctrl(pi_ctrl_t * p_st_pi_ctrl);
void       rm_motor_pi_ctrl_reset(pi_ctrl_t * p_st_pi_ctrl);
void       rm_motor_pi_ctrl_kp_set(pi_ctrl_t * p_st_pi_ctrl, ccal_num_t kp);
void       rm_motor_pi_ctrl_set_ki(pi_ctrl_t * p_st_pi_ctrl, ccal_num_t ki);
void       rm_motor_pi_ctrl_integrator_set(pi_ctrl_t * p_st_pi_ctrl, ccal_num_t integrator);
void       rm_motor_pi_ctrl_integral_limit_set(pi_ctrl_t * p_st_pi_ctrl, ccal_num_t ilimit);
ccal_num_t rm_motor_pi_ctrl_asymmetriclim(pi_ctrl_t * p_st_pi_ctrl, ccal_num_t upperlim, ccal_num_t lowerlim);
void       rm_motor_pi_ctrl_anti_windup(pi_ctrl_t * p_st_pi_ctrl,
                                        ccal_num_t  ff_comp,
                                        ccal_num_t  pi_out,
                                        ccal_num_t  max,
                                        ccal_num_t  min);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_PI_CONTROL_H */
