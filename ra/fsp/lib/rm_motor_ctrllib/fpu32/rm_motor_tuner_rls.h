/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_TUNER_RLS_H
#define RM_MOTOR_TUNER_RLS_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <stdint.h>

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/* 3rd order Recursive Least Squares(RLS) filter */
typedef struct st_motor_tuner_rls3
{
    float p[3][3];                     /* RLS adaptation matrix P */
    float y_est;                       /* Output estimated from the input vector and weights */
    float err;                         /* Measured output minus estimated output */
    float k[3];                        /* RLS gain vector */
    float w[3];                        /* Estimated weight coefficients */
    float k_forget;                    /* RLS forgetting factor */
} motor_tuner_rls3_t;

/* 2nd order RLS */
typedef struct st_motor_tuner_rls
{
    float y;                           /* Measured output */
    float u;                           /* Input sample; b_in in dual-input RLS */
    float a;                           /* Regressor quadratic form used with the forgetting factor */
    float b11;                         /* Correction numerator for matrix element P11 */
    float b12;                         /* Correction numerator for matrix element P12 */
    float b21;                         /* Correction numerator for matrix element P21 */
    float b22;                         /* Correction numerator for matrix element P22 */
    float p11;                         /* RLS matrix P, row 1 column 1 */
    float p12;                         /* RLS matrix P, row 1 column 2 */
    float p21;                         /* RLS matrix P, row 2 column 1 */
    float p22;                         /* RLS matrix P, row 2 column 2 */
    float y_pre;                       /* Previous measured output */
    float u_pre;                       /* Previous input sample */
    float p11_pre;                     /* Previous matrix element P11 */
    float p12_pre;                     /* Previous matrix element P12 */
    float p21_pre;                     /* Previous matrix element P21 */
    float p22_pre;                     /* Previous matrix element P22 */
    float k_forget;                    /* RLS forgetting factor */
    float k1;                          /* First component of the RLS gain vector */
    float k2;                          /* Second component of the RLS gain vector */
    float pu_1;                        /* First component of P multiplied by the regressor vector */
    float pu_2;                        /* Second component of P multiplied by the regressor vector */
    float a_est;                       /* Updated estimate of coefficient a */
    float b_est;                       /* Updated estimate of coefficient b */
    float a_est_pre;                   /* Previous estimate of coefficient a */
    float b_est_pre;                   /* Previous estimate of coefficient b */
    float v;                           /* First input a_in in dual-input RLS */
    float y_est;                       /* Estimated output */
    float err_est;                     /* Measured output minus estimated output in dual-input RLS */
} motor_tuner_rls_t;

/***********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/
void rm_motor_tuner_rls_init(motor_tuner_rls_t * p_rls, float ini_p, float ini_k_foget);
void rm_motor_tuner_rls_exec(motor_tuner_rls_t * p_rls, float u, float y, float * a_est, float * b_est);
void rm_motor_tuner_rls_set_init_ab(motor_tuner_rls_t * p_rls, float a_init, float b_init);
void rm_motor_tuner_rls2_init(motor_tuner_rls_t * p_rls,
                              float               ini_p_a,
                              float               int_p_b,
                              float               ini_k_foget,
                              float               a_init,
                              float               b_init);
void rm_motor_tuner_rls2_exec(motor_tuner_rls_t * p_rls, float a_in, float b_in, float y, float * a_est, float * b_est);
void rm_motor_tuner_rls3_init(motor_tuner_rls3_t * rls3,
                              float                ini_p_1,
                              float                int_p_2,
                              float                int_p_3,
                              float                ini_k_forget,
                              float                in_1_init,
                              float                in_2_init,
                              float                in_3_init);

void rm_motor_tuner_rls3_exec(motor_tuner_rls3_t * rls3, float * in, float y, float * weight);

#endif                                 /* RM_MOTOR_TUNER_RLS_H */
