/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_fundlib.h"
#include "rm_motor_decoupling.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Prototype definition
 ***********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Decoupling control to cancel interference voltage caused by the magnet and inductance.
 *
 * This function applies decoupling compensation to the d-axis and q-axis reference voltages
 * in Field Oriented Control (FOC) for motors. It calculates and subtracts the cross-coupling
 * voltage terms caused by motor inductances and permanent magnet flux linkage.
 *
 * @param[in]  id          d-axis current (A)
 * @param[in]  iq          q-axis current (A)
 * @param[in]  speed_rad   Electrical angular speed (rad/s)
 * @param[out] vd_ref      Pointer to d-axis reference voltage (V)
 * @param[out] vq_ref      Pointer to q-axis reference voltage (V)
 * @param[in]  p_mtr       Pointer to motor parameter structure
 *
 * @return     None
 **********************************************************************************************************************/
void rm_motor_decoupling (ccal_num_t                   id,
                          ccal_num_t                   iq,
                          ccal_num_t                   speed_rad,
                          ccal_num_t                 * vd_ref,
                          ccal_num_t                 * vq_ref,
                          const motor_parameter_pu_t * p_mtr)
{
    ccal_num_t temp0;

    temp0    = CCAL_MUL(p_mtr->mtr_lq, iq, MTR_Q_INDUCTANCE + MTR_Q_CURRENT - MTR_Q_BEMF_CONST); /* Lq * Iq */
    temp0    = CCAL_MUL(speed_rad, temp0, MTR_Q_AFREQ_ELEC + MTR_Q_BEMF_CONST - MTR_Q_VOLTAGE);  /* Speed * Lq * Iq */
    *vd_ref -= temp0;                                                                            /* Vd - Speed * Lq * Iq */

    temp0    = CCAL_MUL(p_mtr->mtr_ld, id, MTR_Q_INDUCTANCE + MTR_Q_CURRENT - MTR_Q_BEMF_CONST); /* Ld * id */
    temp0    = temp0 + p_mtr->mtr_m;                                                             /* Ld * Id + Flux */
    temp0    = CCAL_MUL(speed_rad, temp0, MTR_Q_AFREQ_ELEC + MTR_Q_BEMF_CONST - MTR_Q_VOLTAGE);  /* Speed * (Ld * id + Flux) */
    *vq_ref += temp0;                                                                            /* Vq + Speed*(Ld * id + Flux) */
} /* End of function motor_inner_decoupling */
