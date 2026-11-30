/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 ***********************************************************************************************************************/
#include "rm_motor_vlimit.h"
#include "rm_motor_shared_ccal_macros.h"
#include "RM_DSP_RA2_GCC_32BIT_func.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Prototype definition
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * @brief        Limit the voltage vector components within the available maximum voltage.
 *               The d-axis voltage (f4_vd_ref) is given higher priority than the q-axis voltage (f4_vq_ref).
 *
 * @param[out]   f4_vd_ref   Pointer to the d-axis voltage reference (will be limited in place).
 * @param[out]   f4_vq_ref   Pointer to the q-axis voltage reference (will be limited in place).
 * @param[in]    f4_va_max   Maximum allowed magnitude of the voltage vector.
 *
 * @details      If |f4_vd_ref| exceeds f4_va_max, it will be clipped to ±f4_va_max and f4_vq_ref is set to zero.
 *               Otherwise, f4_vq_ref is limited so that the vector magnitude does not exceed f4_va_max.
 *
 * @return       None
 **********************************************************************************************************************/
void rm_motor_voltage_limit (ccal_num_t * vd_ref, ccal_num_t * vq_ref, ccal_num_t va_max)
{
    ccal_num_t vq_lim;

    /* The d-axis voltage has high priority than the q-axis */
    /* If absolute value of D-axis voltage exceeds maximum voltage, limit it to the maximum voltage */
    if (*vd_ref > va_max)
    {
        *vd_ref = va_max;
        *vq_ref = CCAL_ZERO;
    }
    else if (*vd_ref < -va_max)
    {
        *vd_ref = -va_max;
        *vq_ref = CCAL_ZERO;
    }
    else
    {
        /* The L1 diamond is wholly inside the voltage circle. Most operating points
         * take this exact fast path and avoid the fixed-point square root. */
        vq_lim = va_max - CCAL_ABS(*vd_ref);
        if ((*vq_ref > vq_lim) || (*vq_ref < -vq_lim))
        {
            vq_lim = R_motor_sqrt_dif_FIX28(va_max, *vd_ref);
            if (*vq_ref > vq_lim)
            {
                *vq_ref = vq_lim;
            }
            else if (*vq_ref < -vq_lim)
            {
                *vq_ref = -vq_lim;
            }
            else
            {
                /* Do Nothing */
            }
        }
    }
}                                      /* End of function rm_motor_voltage_limit */
