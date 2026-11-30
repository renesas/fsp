/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_mtpa.h"
#include "rm_motor_fundlib.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"
#include "RM_DSP_RA2_GCC_32BIT_func.h"

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief  Determines whether to use Maximum Torque Per Ampere (MTPA) or Flux-Weakening control based on motor speed and current references.
 *
 * This function selects between MTPA and flux-weakening control modes by comparing the motor's electrical speed with the calculated
 * flux-weakening threshold and the d-axis current references. It outputs the appropriate d-axis current reference for the selected mode.
 *
 * @param[in]  p_mtr           Pointer to the motor parameter structure.
 * @param[in]  speed_el        Electrical speed of the motor in [rad/s].
 * @param[in]  va_max          Maximum magnitude of the voltage vector.
 * @param[in]  idref_mtpa      Reference d-axis current for MTPA control.
 * @param[in]  idref_weak      Reference d-axis current for Flux-weakening control.
 * @param[out] p_id_ref        Pointer to the d-axis current reference output.
 *
 * @retval     0               Always returns 0.
 ***********************************************************************************************************************/
uint16_t rm_motor_mtpa_wekn_judge (const motor_parameter_pu_t * p_mtr,
                                   ccal_num_t                   speed_el,
                                   ccal_num_t                   va_max,
                                   ccal_num_t                   idref_mtpa,
                                   ccal_num_t                   idref_weak,
                                   ccal_num_t                 * p_id_ref)
{
    uint16_t   u2_output_type = 0;
    ccal_num_t wc;

    wc = CCAL_DIV(va_max, p_mtr->mtr_m, MTR_Q_VOLTAGE + MTR_Q_BEMF_CONST - MTR_Q_AFREQ_ELEC);

    if (speed_el < wc)
    {
        if (idref_mtpa > idref_weak)
        {
            u2_output_type = 0;
        }
        else
        {
            u2_output_type = 1;
        }
    }
    else
    {
        u2_output_type = 0;
    }

    switch (u2_output_type)
    {
        case 0:
        {
            *p_id_ref = idref_weak;
            break;
        }

        case 1:
        {
            *p_id_ref = idref_mtpa;
            break;
        }
    }

    return 0;
}                                      /* End of function rm_motor_mtpa_wekn_judge */

/*******************************************************************************************************************//**
 * Calculates the Maximum Torque Per Ampere (MTPA) current reference for the motor.
 *
 * This function computes the optimal d-axis current (Idref) for MTPA control based on motor parameters and
 * the provided q-axis current reference (Iqref). If the maximum torque per ampere is positive, it applies
 * the MTPA algorithm; otherwise, it sets the d-axis current to zero.
 *
 * @param[in]  p_mtr           Pointer to the motor parameter structure.
 * @param[out] p_id_ref        Pointer to the d-axis current reference variable (output).
 * @param[in]  p_iq_ref        Pointer to the q-axis current reference variable (input).
 *
 * @retval     0               Always returns 0.
 **********************************************************************************************************************/
uint16_t rm_motor_mtpa_run (const motor_parameter_pu_t * p_mtr, ccal_num_t * p_id_ref, ccal_num_t * p_iq_ref)
{
    ccal_num_t idref;
    ccal_num_t iqref;
    ccal_num_t max_ta;
    ccal_num_t ld_lq_diff;

    ld_lq_diff = p_mtr->mtr_lq - p_mtr->mtr_ld;
    iqref      = *p_iq_ref;

    if (ld_lq_diff <= CCAL_ZERO)
    {
        *p_id_ref = CCAL_ZERO;

        return 0;
    }

    max_ta = CCAL_DIV(p_mtr->mtr_m, CCAL_MUL_BY_2(ld_lq_diff), MTR_Q_BEMF_CONST + MTR_Q_INDUCTANCE - MTR_Q_CURRENT);

    if (max_ta > CCAL_ZERO)
    {
        idref = max_ta - (ccal_num_t) R_motor_sqrt_sum_FIX28((FIX28) max_ta, (FIX28) iqref);
    }
    else
    {
        idref = CCAL_ZERO;
    }

    *p_id_ref = idref;

    return 0;
}                                      /* End of function rm_motor_mtpa_run */
