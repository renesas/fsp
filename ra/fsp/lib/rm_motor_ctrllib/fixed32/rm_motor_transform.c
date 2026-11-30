/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_transform.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"
#include "RM_DSP_RA2_GCC_32BIT_func.h"

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * @brief Perform absolute coordinate transformation from UVW 3-phase system to dq-axis.
 *
 * This function transforms the UVW-phase quantities to the dq-axis values using the provided sine and cosine of the rotor angle.
 *
 * @param[in]  f_sin   Sine of the rotor angle.
 * @param[in]  f_cos   Cosine of the rotor angle.
 * @param[in]  f_uvw   Pointer to input array containing [U, V, W] phase quantities.
 * @param[out] f_dq    Pointer to output array where [D, Q] axis values will be stored.
 **********************************************************************************************************************/
void rm_motor_transform_uvw_dq_abs_trigo (const ccal_num_t   sin,
                                          const ccal_num_t   cos,
                                          const ccal_num_t * uvw,
                                          ccal_num_t       * dq)
{
#ifdef USE_DSP_FUNC
    st_coordinate28 uw2dq;

    uw2dq.ph_u         = uvw[0];
    uw2dq.ph_v         = uvw[1];
    uw2dq.ph_w         = uvw[2];
    uw2dq.st_angle.sin = sin;
    uw2dq.st_angle.cos = cos;

    R_motor_uw2dq_abs_FIX28(&uw2dq);

    dq[0] = uw2dq.ax_d;
    dq[1] = uw2dq.ax_q;
#else
    ccal_num_t temp0   = 0;
    ccal_num_t temp1   = 0;
    ccal_num_t temp2   = 0;
    ccal_num_t temp3   = 0;
    ccal_num_t u       = uvw[0];
    ccal_num_t v_sub_w = uvw[1] - uvw[2];
    ccal_num_t dq_temp0;
    ccal_num_t dq_temp1;

    temp0 = CCAL_MUL(cos, MOTOR_FUNDLIB_INV_SQRT_2, MTR_Q_SIN_COS_DSP + MOTOR_FUNDLIB_CONST_Q - MOTOR_FUNDLIB_CONST_Q);
    temp1 = CCAL_MUL(sin, MOTOR_FUNDLIB_INV_SQRT_2, MTR_Q_SIN_COS_DSP + MOTOR_FUNDLIB_CONST_Q - MOTOR_FUNDLIB_CONST_Q);
    temp2 = CCAL_MUL(temp0,
                     MOTOR_FUNDLIB_SQRT_3_PU,
                     MOTOR_FUNDLIB_CONST_Q + MOTOR_FUNDLIB_CONST_Q - MOTOR_FUNDLIB_CONST_Q);
    temp3 = CCAL_MUL(temp1,
                     MOTOR_FUNDLIB_SQRT_3_PU,
                     MOTOR_FUNDLIB_CONST_Q + MOTOR_FUNDLIB_CONST_Q - MOTOR_FUNDLIB_CONST_Q);

    /* TODO: The q values ​​of f_uvw and f_dq are fixed */
    dq_temp0 = CCAL_MUL(u, temp2, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);
    dq_temp1 = CCAL_MUL(v_sub_w, temp1, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);
    dq[0]    = dq_temp0 + dq_temp1;
    dq_temp0 = CCAL_MUL(u, (-temp3), MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);
    dq_temp1 = CCAL_MUL(v_sub_w, temp0, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);
    dq[1]    = dq_temp0 + dq_temp1;
#endif
}                                      /* End of function rm_motor_transform_uvw_dq_abs_trigo */

/***********************************************************************************************************************
 * @brief Perform absolute coordinate transformation from dq-axis to UVW 3-phase system.
 *
 * This function transforms the dq-axis quantities to the three-phase UVW values using the provided sine and cosine of the rotor angle.
 *
 * @param[in]  f_sin   Sine of the rotor angle.
 * @param[in]  f_cos   Cosine of the rotor angle.
 * @param[in]  f_dq    Pointer to input array containing [D, Q] axis values.
 * @param[out] f_uvw   Pointer to output array where [U, V, W] phase quantities will be stored.
 **********************************************************************************************************************/
void rm_motor_transform_dq_uvw_abs_trigo (const ccal_num_t   sin,
                                          const ccal_num_t   cos,
                                          const ccal_num_t * dq,
                                          ccal_num_t       * uvw)
{
#ifdef USE_DSP_FUNC
    st_coordinate28 dq2uvw;

    dq2uvw.ax_d         = dq[0];
    dq2uvw.ax_q         = dq[1];
    dq2uvw.st_angle.sin = sin;
    dq2uvw.st_angle.cos = cos;

    R_motor_dq2uvw_abs_FIX28(&dq2uvw);

    uvw[0] = dq2uvw.ph_u;
    uvw[1] = dq2uvw.ph_v;
    uvw[2] = dq2uvw.ph_w;
#else
    ccal_num_t cos_div_sqrt3 = 0;
    ccal_num_t sin_div_sqrt3 = 0;
    ccal_num_t output_d      = 0;
    ccal_num_t output_q      = 0;
    ccal_num_t input_d       = dq[0];
    ccal_num_t input_q       = dq[1];
    ccal_num_t coeff;

    cos_div_sqrt3 = CCAL_MUL(cos,
                             MOTOR_FUNDLIB_INV_SQRT_3,
                             MTR_Q_SIN_COS_DSP + MOTOR_FUNDLIB_CONST_Q - MOTOR_FUNDLIB_CONST_Q);
    sin_div_sqrt3 = CCAL_MUL(sin,
                             MOTOR_FUNDLIB_INV_SQRT_3,
                             MTR_Q_SIN_COS_DSP + MOTOR_FUNDLIB_CONST_Q - MOTOR_FUNDLIB_CONST_Q);

    /* TODO: The q values ​​of f_dq and f_uvw are fixed */
    output_d  = CCAL_MUL(input_d, cos_div_sqrt3, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);
    output_q  = CCAL_MUL(input_q, sin_div_sqrt3, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);
    output_d -= output_q;
    uvw[0]    = CCAL_MUL(output_d, MOTOR_FUNDLIB_SQRT_2_PU, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);

    coeff     = -cos_div_sqrt3 + sin;
    output_d  = CCAL_MUL(input_d, coeff, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);
    coeff     = sin_div_sqrt3 + cos;
    output_q  = CCAL_MUL(input_q, coeff, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);
    output_d += output_q;
    uvw[1]    = CCAL_MUL(output_d, MOTOR_FUNDLIB_INV_SQRT_2, MTR_Q_CURRENT + MOTOR_FUNDLIB_CONST_Q - MTR_Q_CURRENT);

    uvw[2] = -(uvw[0] + uvw[1]);
#endif
}                                      /* End of function rm_motor_transform_dq_uvw_abs_trigo */

/***********************************************************************************************************************
 * @brief       Calculate sine and cosine values for a given angle.
 *
 * This function computes the sine and cosine of the provided angle using a fixed-point DSP library function.
 * @param[in]   angle    The angle in radians for which sine and cosine values are to be calculated.
 * @param[out]  sin      Pointer to store the calculated sine value.
 * @param[out]  cos      Pointer to store the calculated cosine value.
 **********************************************************************************************************************/
void rm_motor_transform_sincos (const ccal_num_t angle, ccal_num_t * sin, ccal_num_t * cos)
{
    st_sincos28 st_sincos;

    st_sincos.angle_rad = angle;
    R_motor_sincos_FIX28(&st_sincos);

    *sin = st_sincos.sin;
    *cos = st_sincos.cos;
}
