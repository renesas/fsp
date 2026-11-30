/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <stdint.h>
#include "rm_motor_fluxwkn.h"
#include "rm_motor_shared_ccal_macros.h"
#include "RM_DSP_RA2_GCC_32BIT_func.h"

/***********************************************************************************************************************
 * Macro definitions
 *
 * PU/Q derivation notes (2026-07-03, backlog #12-5):
 * All PU domains below use Q28 (current/voltage/mechanical speed/electrical frequency/flux), which
 * matches the DSP helpers R_motor_sqrt_sum_FIX28()/R_motor_sqrt_dif_FIX28() exactly -- those operate on a fixed Q28
 * ("FIX28") format regardless of which physical PU quantity is passed in, the same way rm_motor_vlimit.c already
 * calls R_motor_sqrt_dif_FIX28(va_max, *vd_ref) directly on Q28 voltage values with no rescaling. So every
 * sqrt call below (current-current and flux-flux) passes its Q28 operands straight through, unscaled.
 *
 * Cross-domain products/divisions were re-derived from the PU scale factors and, in every case,
 * the physical-unit relationship (Ohm's law, V=L*dI/dt, flux=L*I)
 * makes the PU_SF factors cancel exactly -- i.e. the CCAL_MUL/CCAL_DIV third argument only needs to express the
 * Q-format bookkeeping (Qa + Qb - Qresult), no extra scale constant. Squared-current intermediates use
 * MTR_Q_FW_I_SQ (27, already reserved in the scaling header for this module) instead of the native Q28 to keep
 * headroom against the DSP helpers' declared +-4.0 PU operating range (4.0^2 = 16 already needs 5 integer bits).
 *
 * f4_va_max is kept (float) as a compatibility monitor field; fixed-path outer control consumes va_max.
 *********************************************************************************************************************/

/***********************************************************************************************************************
 * Prototype definitions
 ***********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Sets the maximum available voltage ratio for the flux-weakening module.
 *
 * Updates the voltage ratio parameter for the flux-weakening module, ensuring the value is within valid bounds.
 * If the provided ratio is outside the allowed range, the module status is set to indicate an invalid ratio.
 *
 * @param[in,out]  p_fluxwkn    Pointer to the flux-weakening module structure
 * @param[in]      f4_vfw_ratio Maximum ratio of voltage available for flux-weakening operation (range: [VFWRATIO_MIN, 1.0])
 *
 * @retval         None
 **********************************************************************************************************************/
static void rm_motor_fluxwkn_set_v_fwratio (motor_flux_weakening_t * p_fluxwkn, float f4_vfw_ratio)
{
    if ((f4_vfw_ratio >= MOTOR_FLUXWKN_DEF_VFWRATIO_MIN) && (f4_vfw_ratio <= 1.0F))
    {
        p_fluxwkn->vfw_ratio = FIX_fromfloat(f4_vfw_ratio, MOTOR_FUNDLIB_CONST_Q);

        if (MOTOR_FLUXWKN_STATE_INVALID_VFWRATIO == p_fluxwkn->u2_fw_status)
        {
            p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_BYPASSED;
        }
    }
    else
    {
        p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_INVALID_VFWRATIO;
    }
}                                      /* End of function rm_motor_fluxwkn_set_v_fwratio */

/*******************************************************************************************************************//**
 * @brief Checks if the flux-weakening module status indicates any error (including invalid parameter error).
 *
 * Evaluates the status of the flux-weakening module to determine if any error condition is present,
 * including invalid parameter errors and runtime errors.
 *
 * @param[in]  p_fluxwkn   Pointer to the flux-weakening module structure
 *
 * @retval     1 if status indicates error, 0 otherwise
 **********************************************************************************************************************/
static uint8_t rm_motor_fluxwkn_is_error (motor_flux_weakening_t * p_fluxwkn)
{
    return (p_fluxwkn->u2_fw_status & MOTOR_FLUXWKN_CHK_MASK) != 0;
}                                      /* End of function rm_motor_fluxwkn_is_error */

/*******************************************************************************************************************//**
 * @brief Checks if the flux-weakening module status indicates an invalid parameter error.
 *
 * Evaluates the status of the flux-weakening module to determine if an invalid parameter error is present.
 *
 * @param[in]  p_fluxwkn   Pointer to the flux-weakening module structure
 *
 * @retval     1 if status indicates invalid parameter error, 0 otherwise
 **********************************************************************************************************************/
static uint8_t rm_motor_fluxwkn_is_invalid_parameter (motor_flux_weakening_t * p_fluxwkn)
{
    return (p_fluxwkn->u2_fw_status & MOTOR_FLUXWKN_CHK_MASK) == MOTOR_FLUXWKN_INVALID_CHK;
}                                      /* End of function rm_motor_fluxwkn_is_invalid_parameter */

/*******************************************************************************************************************//**
 * @brief Initializes the flux-weakening module.
 *
 * Sets up the flux-weakening module with motor parameters, current and voltage limits, and the default voltage margin.
 * All other parameters are initialized to their default values.
 *
 * @param[in]  p_fluxwkn   Pointer to flux-weakening module structure
 * @param[in]  ia_max Maximum magnitude of current vector
 * @param[in]  va_max Maximum magnitude of voltage vector
 * @param[in]  p_mtr       Pointer to motor parameter data structure
 *
 * @retval     None
 **********************************************************************************************************************/
void rm_motor_fluxwkn_init (motor_flux_weakening_t     * p_fluxwkn,
                            ccal_num_t                   ia_max,
                            ccal_num_t                   va_max,
                            const motor_parameter_pu_t * p_mtr)
{
    /* Set up motor */
    rm_motor_fluxwkn_set_motor(p_fluxwkn, p_mtr);

    /* Set up circle limitation of current vector and voltage vector */
    rm_motor_fluxwkn_set_vamax(p_fluxwkn, va_max);
    rm_motor_fluxwkn_set_iamax(p_fluxwkn, ia_max);

    /* Set up flux-weakening voltage margin */
    rm_motor_fluxwkn_set_v_fwratio(p_fluxwkn, MOTOR_FLUXWKN_DEF_VFWRATIO);
}                                      /* End of function rm_motor_fluxwkn_init */

/*******************************************************************************************************************//**
 * @brief Resets the flux-weakening module status.
 *
 * Resets the module status to BYPASSED if all parameters are valid; otherwise, leaves the status unchanged.
 *
 * @param[in]  p_fluxwkn   Pointer to the flux-weakening module structure
 *
 * @retval     None
 **********************************************************************************************************************/
void rm_motor_fluxwkn_reset (motor_flux_weakening_t * p_fluxwkn)
{
    /* Reset only when parameters are valid */
    if (0 == rm_motor_fluxwkn_is_invalid_parameter(p_fluxwkn))
    {
        p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_BYPASSED;
    }
}                                      /* End of function rm_motor_fluxwkn_reset */

/*******************************************************************************************************************//**
 * @brief Executes the flux-weakening control algorithm.
 *
 * Calculates optimal d-axis and q-axis current references for flux-weakening operation,
 * enforcing current and voltage limits. Returns the module status.
 *
 * @param[in]     p_fluxwkn        Pointer to the flux-weakening module structure
 * @param[in]     p_mtr            Pointer to motor parameter structure
 * @param[in]     speed_mech  Mechanical rotor speed, PU (MTR_Q_SPEED_MECH)
 * @param[in]     id          Measured d-axis current, PU (MTR_Q_CURRENT)
 * @param[in]     iq          Measured q-axis current, PU (MTR_Q_CURRENT)
 * @param[in,out] p_id_ref    Pointer to d-axis current reference (computed fresh; input value is not read)
 * @param[in,out] p_iq_ref    Pointer to q-axis current reference (input value is read and then clamped)
 *
 * @retval      Module status as uint16_t
 **********************************************************************************************************************/
uint16_t rm_motor_fluxwkn_run (motor_flux_weakening_t     * p_fluxwkn,
                               const motor_parameter_pu_t * p_mtr,
                               ccal_num_t                   speed_mech,
                               ccal_num_t                   id,
                               ccal_num_t                   iq,
                               ccal_num_t                 * p_id_ref,
                               ccal_num_t                 * p_iq_ref)
{
    ccal_num_t idref;
    ccal_num_t iqref;
    ccal_num_t v_om;
    ccal_num_t id_est;
    ccal_num_t iq_max_abs;
    ccal_num_t flux_abs;
    ccal_num_t flux_q;
    ccal_num_t flux_d;
    ccal_num_t temp;
    ccal_num_t currentmag;
    ccal_num_t x_l;
    ccal_num_t i_temp;
    ccal_num_t i_temp_sq;
    ccal_num_t id_demag_sq;
    ccal_num_t ia_max_sq;
    ccal_num_t speed_el = speed_mech;

    /* Check if any error have occurred */
    if (rm_motor_fluxwkn_is_error(p_fluxwkn))
    {
        return p_fluxwkn->u2_fw_status;
    }

    /* Calculate Voltage vector limit exclude resistance voltage vector */
    currentmag = R_motor_sqrt_sum_FIX28(id, iq);
    temp       = CCAL_MUL(p_mtr->mtr_r, currentmag, MTR_Q_RESISTANCE + MTR_Q_CURRENT - MTR_Q_VOLTAGE);
    v_om       = CCAL_MUL(p_fluxwkn->va_max - temp,
                          p_fluxwkn->vfw_ratio,
                          MTR_Q_VOLTAGE + MOTOR_FUNDLIB_CONST_Q - MTR_Q_VOLTAGE);

    /* Store the Vom for monitoring */
    p_fluxwkn->v_fw = v_om;

    /* omega * Ld (reactance domain, MTR_Q_RESISTANCE) and Vom / (omega * Ld) (current domain) */
    x_l    = CCAL_MUL(speed_el, p_mtr->mtr_ld, MTR_Q_AFREQ_ELEC + MTR_Q_INDUCTANCE - MTR_Q_RESISTANCE);
    i_temp = CCAL_DIV(v_om, x_l, MTR_Q_VOLTAGE + MTR_Q_RESISTANCE - MTR_Q_CURRENT);

    /* Calculate d-axis value of the intersection between voltage limit circle and current limit circle
     * (squared terms use MTR_Q_FW_I_SQ for headroom against the DSP sqrt helpers' +-4.0 PU input range) */
    i_temp_sq   = CCAL_MUL(i_temp, i_temp, (2 * MTR_Q_CURRENT) - MTR_Q_FW_I_SQ);
    id_demag_sq = CCAL_MUL(p_fluxwkn->id_demag, p_fluxwkn->id_demag, (2 * MTR_Q_CURRENT) - MTR_Q_FW_I_SQ);
    ia_max_sq   = CCAL_MUL(p_fluxwkn->ia_max, p_fluxwkn->ia_max, (2 * MTR_Q_CURRENT) - MTR_Q_FW_I_SQ);
    temp        = i_temp_sq - id_demag_sq - ia_max_sq;
    id_est      = CCAL_DIV(temp, -CCAL_MUL_BY_2(p_fluxwkn->id_demag), MTR_Q_FW_I_SQ + MTR_Q_CURRENT - MTR_Q_CURRENT);

    /* Calculate q-axis current limit */
    if (id_est > CCAL_ZERO)
    {
        /* If id_est > 0, flux-weakening is not necessary at max torque, maximum Iq is only limited by current limit
         * and maximum iq is determined by ia_max */
        iq_max_abs = p_fluxwkn->ia_max;
    }
    else if (id_est < p_fluxwkn->id_demag)
    {
        /* Since more current on minus d-axis dose not benefit, maximum Iq is only limited by the voltage limit circle */
        x_l        = CCAL_MUL(speed_el, p_mtr->mtr_lq, MTR_Q_AFREQ_ELEC + MTR_Q_INDUCTANCE - MTR_Q_RESISTANCE);
        iq_max_abs = CCAL_ABS(CCAL_DIV(v_om, x_l, MTR_Q_VOLTAGE + MTR_Q_RESISTANCE - MTR_Q_CURRENT));
    }
    else
    {
        /* Normal flux-weakening, at max torque */
        iq_max_abs = R_motor_sqrt_dif_FIX28(p_fluxwkn->ia_max, id_est);
    }

    /* Limit Iq reference */
    iqref = *p_iq_ref;
    if (iqref > iq_max_abs)
    {
        iqref = iq_max_abs;
    }
    else if (iqref < (-iq_max_abs))
    {
        iqref = -iq_max_abs;
    }
    else
    {
        /* Do nothing */
    }

    /* Calculate Id reference */
    flux_abs = CCAL_DIV(v_om, speed_el, MTR_Q_VOLTAGE + MTR_Q_AFREQ_ELEC - MTR_Q_BEMF_CONST);
    flux_q   = CCAL_MUL(p_mtr->mtr_lq, iqref, MTR_Q_INDUCTANCE + MTR_Q_CURRENT - MTR_Q_BEMF_CONST);
    flux_d   = R_motor_sqrt_dif_FIX28(flux_abs, flux_q);
    idref    = CCAL_DIV(flux_d - p_mtr->mtr_m, p_mtr->mtr_ld, MTR_Q_BEMF_CONST + MTR_Q_INDUCTANCE - MTR_Q_CURRENT);

    if (idref <= p_fluxwkn->id_min)
    {
        idref = p_fluxwkn->id_min;
        p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_IDSAT;
    }
    else if (idref >= CCAL_ZERO)
    {
        idref = CCAL_ZERO;
        p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_BYPASSED;
    }
    else
    {
        p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_FLUXWKN;
    }

    *p_id_ref = idref;
    *p_iq_ref = iqref;

    return p_fluxwkn->u2_fw_status;
}                                      /* End of function rm_motor_fluxwkn_run */

/*******************************************************************************************************************//**
 * @brief Sets the motor parameters for the flux-weakening module.
 *
 * Assigns the provided motor parameter structure to the flux-weakening module and computes
 * the demagnetizing current based on the motor's flux and inductance values, if all parameters are valid.
 * Updates the module status accordingly.
 *
 * @param[in,out] p_fluxwkn Pointer to the flux-weakening module structure.
 * @param[in]     p_mtr     Pointer to the motor parameter structure.
 *
 * @retval None
 ***********************************************************************************************************************/
void rm_motor_fluxwkn_set_motor (motor_flux_weakening_t * p_fluxwkn, const motor_parameter_pu_t * p_mtr)
{
    uint8_t u1_is_valid_motor;

    /* Check if any motor parameter is obviously invalid (QINT/CCAL domain). */
    u1_is_valid_motor = (0 != p_mtr);
    u1_is_valid_motor = u1_is_valid_motor && (p_mtr->mtr_m > CCAL_ZERO);
    u1_is_valid_motor = u1_is_valid_motor && (p_mtr->mtr_ld > CCAL_ZERO);
    u1_is_valid_motor = u1_is_valid_motor && (p_mtr->mtr_lq > CCAL_ZERO);
    u1_is_valid_motor = u1_is_valid_motor && (p_mtr->mtr_r > CCAL_ZERO);

    if (u1_is_valid_motor)
    {
        p_fluxwkn->id_demag =
            -CCAL_DIV(p_mtr->mtr_m, p_mtr->mtr_ld, MTR_Q_BEMF_CONST + MTR_Q_INDUCTANCE - MTR_Q_CURRENT);

        if (MOTOR_FLUXWKN_STATE_INVALID_MOTOR == p_fluxwkn->u2_fw_status)
        {
            p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_BYPASSED;
        }
    }
    else
    {
        p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_INVALID_MOTOR;
    }
}                                      /* End of function rm_motor_fluxwkn_set_motor */

/*******************************************************************************************************************//**
 * @brief Sets the maximum allowable magnitude of the current vector for the flux-weakening module.
 *
 * This function updates the maximum current (ia_max) used by the flux-weakening algorithm.
 * It also adjusts the minimum allowable d-axis current (id_min) based on ia_max and the demagnetizing current.
 * If the input value is invalid (non-positive), the module status is updated to indicate an error.
 *
 * @param[in,out] p_fluxwkn Pointer to the flux-weakening module structure.
 * @param[in]     f4_ia_max Maximum allowable magnitude of the current vector.
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_fluxwkn_set_iamax (motor_flux_weakening_t * p_fluxwkn, ccal_num_t f4_ia_max)
{
    if (f4_ia_max > CCAL_ZERO)
    {
        p_fluxwkn->ia_max = f4_ia_max;

        /* Limit minimum d-axis current with min(-f4_ia_max,f4_id_demag) */
        if (p_fluxwkn->id_demag > (-p_fluxwkn->ia_max))
        {
            p_fluxwkn->id_min = p_fluxwkn->id_demag;
        }
        else
        {
            p_fluxwkn->id_min = -p_fluxwkn->ia_max;
        }

        if (MOTOR_FLUXWKN_STATE_INVALID_IAMAX == p_fluxwkn->u2_fw_status)
        {
            p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_BYPASSED;
        }
    }
    else
    {
        p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_INVALID_IAMAX;
    }
}                                      /* End of function rm_motor_fluxwkn_set_iamax */

/*******************************************************************************************************************//**
 * @brief Sets the maximum allowable magnitude of the voltage vector for the flux-weakening module.
 *
 * This function updates the maximum voltage (va_max) used by the flux-weakening algorithm.
 * If the input value is invalid (non-positive), the module status is updated to indicate an error.
 *
 * @param[in,out] p_fluxwkn Pointer to the flux-weakening module structure.
 * @param[in]     f4_va_max Maximum allowable magnitude of the voltage vector.
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_fluxwkn_set_vamax (motor_flux_weakening_t * p_fluxwkn, ccal_num_t f4_va_max)
{
    if (f4_va_max > CCAL_ZERO)
    {
        p_fluxwkn->f4_va_max = FIX_tofloat(f4_va_max, MTR_Q_VOLTAGE) / p_fluxwkn->pu_voltage;
        p_fluxwkn->va_max    = f4_va_max;

        if (MOTOR_FLUXWKN_STATE_INVALID_VAMAX == p_fluxwkn->u2_fw_status)
        {
            p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_BYPASSED;
        }
    }
    else
    {
        p_fluxwkn->u2_fw_status = MOTOR_FLUXWKN_STATE_INVALID_VAMAX;
    }
}                                      /* End of function rm_motor_fluxwkn_set_vamax */

/*******************************************************************************************************************//**
 * @brief Checks if the flux-weakening module is in bypass mode.
 *
 * This function examines the status of the flux-weakening module pointed to by p_fluxwkn.
 * If the module is in bypass mode (MOTOR_SPEED_FLUXWKN_STATE_BYPASSED), it returns 0.
 * Otherwise, it returns 1 to indicate the module is not bypassed.
 *
 * @param[in] p_fluxwkn Pointer to the flux-weakening module structure.
 *
 * @return 0 if bypassed, 1 if not bypassed.
 ***********************************************************************************************************************/
uint8_t rm_motor_fluxwkn_check_bypass (motor_flux_weakening_t * p_fluxwkn)
{
    uint8_t ret = 0;
    if (MOTOR_FLUXWKN_STATE_BYPASSED != p_fluxwkn->u2_fw_status)
    {
        ret = 1;
    }

    return ret;
}                                      /* End of function rm_motor_fluxwkn_check_bypass */
