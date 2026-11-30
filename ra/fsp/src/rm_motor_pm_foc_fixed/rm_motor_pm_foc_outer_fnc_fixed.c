/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_pm_foc_fixed.h"
#include "rm_motor_pm_foc_outer_fnc_fixed.h"
#include "rm_motor_shared_ccal_macros.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define MOTOR_OUTER_FW_THRESHOLD_SPEED_MECH    0.01F

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @addtogroup RM_MOTOR_PM_FOC_FIXED
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Dummy function for disabled algorithms.
 *
 * This function is used as a placeholder in the function pointer table when a specific algorithm
 * (e.g., MTPA, flux weakening, speed observer) is disabled in the configuration.
 *
 * @param[in] p_ctrl  Pointer to control structure (unused)
 * @param[in] p_cfg   Pointer to configuration structure (unused)
 *
 **********************************************************************************************************************/
void motor_outer_algorithm_disabled_fixed (void * p_ctrl, void * p_cfg) {
    FSP_PARAMETER_NOT_USED(p_ctrl);
    FSP_PARAMETER_NOT_USED(p_cfg);
}

/*******************************************************************************************************************//**
 * @brief Speed observer control function.
 *
 * This function applies the speed observer algorithm to estimate the mechanical speed
 * based on q-axis current reference and measured speed. The estimated speed is stored
 * in the low-pass filtered speed variable.
 *
 * @param[in,out] p_ctrl  Pointer to motor outer control instance
 * @param[in]     p_cfg   Pointer to extended configuration
 *
 **********************************************************************************************************************/
void motor_outer_fnctbl_spdobsrv_ctrl_fixed (void * p_ctrl, void * p_cfg)
{
    motor_pm_foc_outer_fixed_instance_ctrl_t * p_instance_ctrl = (motor_pm_foc_outer_fixed_instance_ctrl_t *) p_ctrl;
    motor_pm_foc_fixed_extended_cfg_t        * p_extended_cfg  = (motor_pm_foc_fixed_extended_cfg_t *) p_cfg;

    /* speed_mech is pre-computed once per outer cycle in rm_motor_outer_cyclic (no FROM_FLOAT here) */
    p_instance_ctrl->signals.speed_mech_lpf =
        rm_motor_spdobserver(&p_instance_ctrl->signals.speed_observer_ctrl,
                             p_extended_cfg->pm_motor_parameter_pu,
                             p_instance_ctrl->p_to_inner_copy->i_q_ref,
                             p_instance_ctrl->signals.speed_mech_ccal);
}

/*******************************************************************************************************************//**
 * @brief Direct speed assignment control function.
 *
 * This function directly assigns the measured mechanical speed to the low-pass filtered speed variable
 * without applying any filtering or observer algorithm.
 *
 * @param[in,out] p_ctrl  Pointer to motor outer control instance
 * @param[in]     p_cfg   Pointer to extended configuration (unused)
 *
 **********************************************************************************************************************/
void motor_outer_fnctbl_spddirct_ctrl_fixed (void * p_ctrl, void * p_cfg)
{
    motor_pm_foc_outer_fixed_instance_ctrl_t * p_instance_ctrl = (motor_pm_foc_outer_fixed_instance_ctrl_t *) p_ctrl;

    FSP_PARAMETER_NOT_USED(p_cfg);

    /* Directly assign the pre-computed CCAL speed to the filtered speed value (no FROM_FLOAT here) */
    p_instance_ctrl->signals.speed_mech_lpf = p_instance_ctrl->signals.speed_mech_ccal;
}

/*******************************************************************************************************************//**
 * @brief Low-pass filter processing for speed.
 *
 * This function applies a first-order low-pass filter to the measured mechanical speed
 * and updates the filtered speed value in the control instance.
 *
 * @param[in,out] p_ctrl  Pointer to motor outer control instance
 * @param[in]     p_cfg   Pointer to extended configuration (unused)
 *
 **********************************************************************************************************************/
void motor_outer_fnctbl_spdlpf_ctrl_fixed (void * p_ctrl, void * p_cfg)
{
    motor_pm_foc_outer_fixed_instance_ctrl_t * p_instance_ctrl = (motor_pm_foc_outer_fixed_instance_ctrl_t *) p_ctrl;

    FSP_PARAMETER_NOT_USED(p_cfg);

    /* Apply first-order low-pass filter using pre-computed CCAL speed (no FROM_FLOAT here) */
    p_instance_ctrl->signals.speed_mech_lpf =
        rm_motor_filter_first_order_lpff(&(p_instance_ctrl->signals.speed_lpf_ctrl),
                                         p_instance_ctrl->signals.speed_mech_ccal);
}

/*******************************************************************************************************************//**
 * @brief Extended observer for disturbance torque and speed estimation.
 *
 * This function applies an extended observer to estimate mechanical speed excluding disturbance torque effects.
 * It also generates a disturbance compensation current reference for torque ripple suppression.
 *
 * @param[in,out] p_ctrl  Pointer to motor outer control instance
 * @param[in]     p_cfg   Pointer to extended configuration
 *
 **********************************************************************************************************************/
void motor_outer_fnctbl_extobsrv_ctrl_fixed (void * p_ctrl, void * p_cfg)
{
    /* Extended observer for disturbance torque / speed estimation (CCAL domain throughout) */
    ccal_num_t torque_nm;
    ccal_num_t speed_obsrv_rad;

    /* Instance */
    motor_pm_foc_outer_fixed_instance_ctrl_t * p_instance_ctrl = (motor_pm_foc_outer_fixed_instance_ctrl_t *) p_ctrl;
    motor_pm_foc_fixed_extended_cfg_t        * p_extended_cfg  = (motor_pm_foc_fixed_extended_cfg_t *) p_cfg;

    /* Calculate torque directly in the CCAL domain (same pattern as rm_motor_spdobserver's internal torque calc) */
    torque_nm = CCAL_MUL(p_instance_ctrl->p_to_inner_copy->i_q_ref,
                         p_extended_cfg->pm_motor_parameter_pu->mtr_m,
                         MTR_Q_CURRENT + MTR_Q_BEMF_CONST - MTR_Q_TORQUE);

    /* speed_mech is pre-computed once per outer cycle in rm_motor_outer_cyclic (no FROM_FLOAT here) */
    rm_motor_extobserver_start(&p_instance_ctrl->signals.extobserver_ctrl,
                               torque_nm,
                               p_instance_ctrl->signals.speed_mech_ccal);
    speed_obsrv_rad = rm_motor_extobserver_mech_speed_get(&p_instance_ctrl->signals.extobserver_ctrl);
    p_instance_ctrl->signals.speed_mech_lpf = speed_obsrv_rad;

    /* Torque command for ASR FF: result stays in CCAL domain (no TO_FLOAT consumer exists) */
    p_instance_ctrl->signals.i_q_ref_disturbance =
        CCAL_DIV(rm_motor_extobserver_disturbance_get(&p_instance_ctrl->signals.extobserver_ctrl),
                 p_extended_cfg->pm_motor_parameter_pu->mtr_m,
                 MTR_Q_TORQUE + MTR_Q_BEMF_CONST - MTR_Q_CURRENT);
}

/*******************************************************************************************************************//**
 * @brief MTPA (Maximum Torque Per Ampere) control function.
 *
 * This function applies the MTPA algorithm to optimize d- and q-axis current references
 * for maximum torque efficiency. If flux weakening is active, it integrates flux weakening
 * control with MTPA to select appropriate current commands. The function ensures that
 * d-axis current reference remains non-positive for non-salient PMSM.
 *
 * @param[in,out] p_ctrl  Pointer to motor outer control instance
 * @param[in]     p_cfg   Pointer to extended configuration
 *
 **********************************************************************************************************************/
void motor_outer_fnctbl_mtpa_ctrl_fixed (void * p_ctrl, void * p_cfg)
{
    motor_pm_foc_outer_fixed_instance_ctrl_t * p_instance_ctrl = (motor_pm_foc_outer_fixed_instance_ctrl_t *) p_ctrl;
    motor_pm_foc_fixed_extended_cfg_t        * p_extended_cfg  = (motor_pm_foc_fixed_extended_cfg_t *) p_cfg;

    uint16_t   u2_fw_status = p_instance_ctrl->signals.flux_weakening_ctrl.u2_fw_status;
    ccal_num_t id_ref_weak;
    ccal_num_t id_ref_mtpa;
    ccal_num_t iq_ref;
    ccal_num_t speed_el;

    if (p_extended_cfg->pm_motor_parameter_pu->mtr_lq <= p_extended_cfg->pm_motor_parameter_pu->mtr_ld)
    {

        /* MTPA is not effective for non-salient PMSM, just return the original references */
        return;
    }

    id_ref_weak = p_instance_ctrl->p_to_inner_copy->i_d_ref;
    iq_ref      = p_instance_ctrl->p_to_inner_copy->i_q_ref;
    id_ref_mtpa = id_ref_weak;

    rm_motor_mtpa_run(p_extended_cfg->pm_motor_parameter_pu, &id_ref_mtpa, &iq_ref);

    /* If flux weakening is active and the flux weakening control function is enabled */
    if ((MOTOR_FLUXWKN_STATE_FLUXWKN == u2_fw_status) &&
        (p_extended_cfg->outerfunc_table.fw_ctrl != &motor_outer_algorithm_disabled_fixed))
    {
        speed_el = p_instance_ctrl->signals.speed_mech_lpf;

        rm_motor_mtpa_wekn_judge(p_extended_cfg->pm_motor_parameter_pu,
                                 speed_el,
                                 p_instance_ctrl->signals.flux_weakening_ctrl.va_max,
                                 id_ref_mtpa,
                                 id_ref_weak,
                                 &id_ref_weak);
    }
    else
    {
        id_ref_weak = id_ref_mtpa;
    }

    if (id_ref_weak > CCAL_ZERO)
    {
        id_ref_weak = CCAL_ZERO;
    }

    p_instance_ctrl->p_to_inner_copy->i_d_ref = id_ref_weak;
    p_instance_ctrl->p_to_inner_copy->i_q_ref = iq_ref;
}

/*******************************************************************************************************************//**
 * @brief Flux weakening control function.
 *
 * This function applies flux weakening control to adjust d- and q-axis current references
 * for high-speed motor operation, ensuring the voltage limit is not exceeded.
 * The function overwrites the dq-axis current commands when flux weakening is enabled.
 *
 * @param[in,out] p_ctrl  Pointer to motor outer control instance
 * @param[in]     p_cfg   Pointer to extended configuration
 *
 **********************************************************************************************************************/
void motor_outer_fnctbl_fw_ctrl_fixed (void * p_ctrl, void * p_cfg)
{
    motor_pm_foc_outer_fixed_instance_ctrl_t * p_instance_ctrl = (motor_pm_foc_outer_fixed_instance_ctrl_t *) p_ctrl;
    motor_pm_foc_fixed_extended_cfg_t        * p_extended_cfg  = (motor_pm_foc_fixed_extended_cfg_t *) p_cfg;

    FSP_PARAMETER_NOT_USED(p_cfg);

    if (p_extended_cfg->data.fw_threshold_speed_mech < CCAL_ABS(p_instance_ctrl->signals.speed_mech_lpf))
    {
        /* This function over-writes the dq-axis current command in the CCAL domain.
         * rm_motor_fluxwkn_run() itself is fully CCAL internally (see rm_motor_fluxwkn.c, backlog #12-5). */
        ccal_num_t id_ref;
        ccal_num_t iq_ref;

        rm_motor_fluxwkn_set_vamax(&(p_instance_ctrl->signals.flux_weakening_ctrl),
                                   p_instance_ctrl->p_from_inner->v_ampl_max);

        id_ref = p_instance_ctrl->p_to_inner_copy->i_d_ref;
        iq_ref = p_instance_ctrl->p_to_inner_copy->i_q_ref;

        rm_motor_fluxwkn_run(&(p_instance_ctrl->signals.flux_weakening_ctrl),
                             p_extended_cfg->pm_motor_parameter_pu,
                             p_instance_ctrl->signals.speed_mech_lpf,
                             p_instance_ctrl->p_from_inner->i_d,
                             p_instance_ctrl->p_from_inner->i_q,
                             &id_ref,
                             &iq_ref);

        p_instance_ctrl->p_to_inner_copy->i_d_ref = id_ref;
        p_instance_ctrl->p_to_inner_copy->i_q_ref = iq_ref;
    }
    else
    {
        /* Do nothing */
    }
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_MOTOR_PM_FOC_FIXED)
 **********************************************************************************************************************/
