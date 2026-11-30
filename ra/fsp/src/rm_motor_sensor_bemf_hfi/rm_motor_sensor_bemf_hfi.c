/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include <stdio.h>
#include "bsp_api.h"
#include "rm_motor_sensor_bemf_hfi_cfg.h"
#include "rm_motor_sensor_bemf_hfi.h"
#include "rm_motor_mc_lib.h"
#include "rm_motor_sensor_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_SENSOR_BEMF_HFI_OPEN           (0X4D534248ULL) /* "MSBH" */

/* Id reference status */
#define     MOTOR_OPENLOOP_ID_UP                 (0)
#define     MOTOR_OPENLOOP_ID_CONST              (1)
#define     MOTOR_OPENLOOP_ID_DOWN               (2)
#define     MOTOR_OPENLOOP_ID_ZERO_CONST         (3)
#define     MOTOR_OPENLOOP_ID_FLUXWKN            (4)
#define     MOTOR_OPENLOOP_ID_OPENLOOP           (5)

/* Iq reference status */
#define     MOTOR_OPENLOOP_IQ_ZERO_CONST         (0)
#define     MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT    (1)
#define     MOTOR_OPENLOOP_IQ_AUTO_ADJ           (2)
#define     MOTOR_OPENLOOP_IQ_DOWN               (3)

/* ESTMODE status using HFI */
#define     MOTOR_HFI_ESTMODE_POWEROFF           (0)
#define     MOTOR_HFI_ESTMODE_INIT               (1)
#define     MOTOR_HFI_ESTMODE_POSEST             (2)
#define     MOTOR_HFI_ESTMODE_DRIVE_SLOW         (3)
#define     MOTOR_HFI_ESTMODE_DRIVE_MID          (4)
#define     MOTOR_HFI_ESTMODE_DRIVE_HIGH         (5)
#define     MOTOR_HFI_ESTMODE_DRIVE_MID_M        (6)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static void rm_motor_sensor_bemf_hfi_est_status_select(motor_sensor_ctrl_t              * p_ctrl,
                                                       motor_sensor_input_inner_t * const p_input_inner);
static void rm_motor_sensor_bemf_hfi_set_outer_mode(motor_sensor_ctrl_t * p_ctrl);
static void rm_motor_sensor_bemf_hfi_update_polarity(motor_sensor_ctrl_t * p_ctrl);
static void rm_motor_sensor_bemf_hfi_vd_pulse_set(motor_sensor_ctrl_t * p_ctrl);
static void rm_motor_sensor_bemf_hfi_process(motor_sensor_ctrl_t              * p_ctrl,
                                             motor_sensor_input_inner_t * const p_input_inner,
                                             motor_sensor_input_outer_t * const p_input_outer);

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_sensor_api_t g_motor_sensor_on_motor_sensor_bemf_hfi =
{
    .open             = RM_MOTOR_SENSOR_BEMF_HFI_Open,
    .close            = RM_MOTOR_SENSOR_BEMF_HFI_Close,
    .reset            = RM_MOTOR_SENSOR_BEMF_HFI_Reset,
    .parameterUpdate  = RM_MOTOR_SENSOR_BEMF_HFI_ParameterUpdate,
    .angleSpeedInit   = RM_MOTOR_SENSOR_BEMF_HFI_AngleSpeedInit,
    .angleSpeedCalc   = RM_MOTOR_SENSOR_BEMF_HFI_AngleSpeedCalc,
    .positionSpeedGet = RM_MOTOR_SENSOR_BEMF_HFI_PositionSpeedGet,
};

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSOR_BEMF_HFI
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Angle Estimation module. Implements @ref motor_sensor_api_t::open.
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_hfi_example.c RM_MOTOR_SENSOR_BEMF_HFI_Open
 *
 * @retval FSP_SUCCESS              RM_MOTOR_SENSOR_BEMF_HFI successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_HFI_Open (motor_sensor_ctrl_t * const p_ctrl, motor_sensor_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_HFI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ASSERT(p_cfg != NULL);
    motor_sensor_bemf_hfi_extended_cfg_t * p_extended_cfg = (motor_sensor_bemf_hfi_extended_cfg_t *) p_cfg->p_extend;
    FSP_ASSERT(p_extended_cfg != NULL);
#endif

    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_HFI_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->signals.state_id_ref         = MOTOR_OPENLOOP_ID_UP;
    p_instance_ctrl->signals.state_iq_ref         = MOTOR_OPENLOOP_IQ_ZERO_CONST;
    p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_ID_UP_REF;
    p_instance_ctrl->signals.state_estmode        = MOTOR_HFI_ESTMODE_INIT;

    p_instance_ctrl->signals.speed_el_lpf         = 0.0F;
    p_instance_ctrl->signals.inner_control_period = 0.0F;
    p_instance_ctrl->signals.outer_control_period = 0.0F;

    p_instance_ctrl->signals.angle_el             = 0.0F;
    p_instance_ctrl->signals.speed_pi_status_flag = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_instance_ctrl->signals.to_inner.sensor_error_flag = MOTOR_SENSOR_ERROR_NONE;

    p_instance_ctrl->open = MOTOR_SENSOR_BEMF_HFI_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Angle Estimation module. Implements @ref motor_sensor_api_t::close.
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_hfi_example.c RM_MOTOR_SENSOR_BEMF_HFI_Close
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_HFI_Close (motor_sensor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_HFI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_HFI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_bemf_obs_reset(&(p_instance_ctrl->signals.bemf_obs_ctrl));
    rm_motor_bemf_obs_pll_reset(&(p_instance_ctrl->signals.pll_est_ctrl));
    rm_motor_hfi_reset(&(p_instance_ctrl->signals.hfi_ctrl));
    rm_motor_hfi_pll_reset(&(p_instance_ctrl->signals.hfi_pll_est_ctrl));

    p_instance_ctrl->signals.speed_pi_status_flag       = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.to_inner.sensor_error_flag = MOTOR_SENSOR_ERROR_NONE;

    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of Angle Estimation module. Implements @ref motor_sensor_api_t::reset
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_hfi_example.c RM_MOTOR_SENSOR_BEMF_HFI_Reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_HFI_Reset (motor_sensor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_HFI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_HFI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_bemf_obs_reset(&(p_instance_ctrl->signals.bemf_obs_ctrl));
    rm_motor_bemf_obs_pll_reset(&(p_instance_ctrl->signals.pll_est_ctrl));
    rm_motor_hfi_reset(&(p_instance_ctrl->signals.hfi_ctrl));
    rm_motor_hfi_pll_reset(&(p_instance_ctrl->signals.hfi_pll_est_ctrl));

    p_instance_ctrl->signals.speed_el                   = 0.0F;
    p_instance_ctrl->signals.angle_el                   = 0.0F;
    p_instance_ctrl->signals.angle_err_el               = 0.0F;
    p_instance_ctrl->signals.speed_pi_status_flag       = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.speed_el_lpf               = 0.0F;
    p_instance_ctrl->signals.state_id_ref               = MOTOR_OPENLOOP_ID_UP;
    p_instance_ctrl->signals.state_iq_ref               = MOTOR_OPENLOOP_IQ_ZERO_CONST;
    p_instance_ctrl->signals.state_estmode              = MOTOR_HFI_ESTMODE_INIT;
    p_instance_ctrl->signals.speed_ref_el_ctrl          = 0.0F;
    p_instance_ctrl->signals.to_inner.v_d_ref_inj       = 0.0F;
    p_instance_ctrl->signals.to_inner.v_q_ref_inj       = 0.0F;
    p_instance_ctrl->signals.to_inner.i_d_ref_ow        = 0.0F;
    p_instance_ctrl->signals.to_inner.i_q_ref_ow        = 0.0F;
    p_instance_ctrl->signals.to_inner.mode_sensor       = MOTOR_CTRLMODE_ID_UP_REF;
    p_instance_ctrl->signals.to_inner.sensor_error_flag = MOTOR_SENSOR_ERROR_NONE;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Angle&Speed Estimation. Implements @ref motor_sensor_api_t::parameterUpdate
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_hfi_example.c RM_MOTOR_SENSOR_BEMF_HFI_ParameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data is update.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_HFI_ParameterUpdate (motor_sensor_ctrl_t * const      p_ctrl,
                                                    motor_sensor_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_HFI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_cfg != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_HFI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_cfg->p_extend);
#endif
    motor_sensor_bemf_hfi_extended_cfg_t * p_extended_cfg = (motor_sensor_bemf_hfi_extended_cfg_t *) p_cfg->p_extend;

    p_instance_ctrl->p_cfg = p_cfg;

    rm_motor_bemf_obs_gain_calc(p_instance_ctrl->p_from_inner->p_motor_params,
                                &(p_instance_ctrl->signals.bemf_obs_ctrl),
                                p_extended_cfg->e_obs_omega,
                                p_extended_cfg->e_obs_zeta,
                                p_instance_ctrl->signals.inner_control_period);

    rm_motor_bemf_obs_pll_gain_calc(&(p_instance_ctrl->signals.pll_est_ctrl),
                                    p_extended_cfg->pll_est_omega,
                                    p_extended_cfg->pll_est_zeta,
                                    p_instance_ctrl->signals.inner_control_period);

    rm_motor_hfi_parameter_update(&(p_instance_ctrl->signals.hfi_ctrl),
                                  p_extended_cfg->hfi_pulsevolt_boot,
                                  p_extended_cfg->hfi_pulsevolt_drive,
                                  p_extended_cfg->hfi_pulsefreq_boot,
                                  p_extended_cfg->hfi_pulsefreq_drive,
                                  p_instance_ctrl->signals.inner_control_period);

    rm_motor_hfi_pll_gain_calc(&(p_instance_ctrl->signals.hfi_pll_est_ctrl),
                               p_extended_cfg->hfi_pll_est_omega,
                               p_extended_cfg->hfi_pll_est_zeta,
                               p_instance_ctrl->signals.inner_control_period);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Sets pointers to angle and speed variables, and configures extra data structures for the BEMF observer with HFI.
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_hfi_example.c RM_MOTOR_SENSOR_BEMF_HFI_AngleSpeedInit
 *
 * This function initializes pointer outputs for speed and angle, sets up shared data pointers for communication
 * between control layers, and updates motor parameters from the inner loop input. It also triggers parameter
 * recalculation for the observer.
 *
 * @param[in]  p_ctrl                 Pointer to motor angle control structure.
 * @param[out] pp_speed               Pointer to output variable for speed pointer.
 * @param[out] pp_angle               Pointer to output variable for angle pointer.
 * @param[out] p_out_extra_data       Pointer to extra output data structure pointer.
 *
 * @retval FSP_SUCCESS                Successfully set pointers.
 * @retval FSP_ERR_ASSERTION          Null pointer.
 * @retval FSP_ERR_NOT_OPEN           Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_HFI_AngleSpeedInit (motor_sensor_ctrl_t * const          p_ctrl,
                                                   float                             ** pp_speed,
                                                   float                             ** pp_angle,
                                                   motor_sensor_data_exchange_t * const p_out_extra_data)
{
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_HFI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_out_extra_data != NULL);
    FSP_ASSERT(pp_speed != NULL);
    FSP_ASSERT(pp_angle != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_HFI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    const motor_shared_sensor_data_exchange_t * p_extra_data =
        (motor_shared_sensor_data_exchange_t *) p_out_extra_data;
    const motor_shared_inner_to_position_speed_t * p_from_inner =
        (const motor_shared_inner_to_position_speed_t *) p_extra_data->p_in_extra_data;

    /* Set the pointers */
    *pp_speed = &(p_instance_ctrl->signals.speed_el);
    *pp_angle = &(p_instance_ctrl->signals.angle_el);

    /* Set the pointers to the extra data to inner loop */
    *(p_extra_data->pp_out_extra_data) = &(p_instance_ctrl->signals.to_inner);

    /* Initial configuration from inner */
    p_instance_ctrl->p_from_inner                 = p_from_inner;
    p_instance_ctrl->signals.inner_control_period = p_from_inner->inner_control_period;
    p_instance_ctrl->signals.outer_control_period = p_from_inner->outer_control_period;

    /* Initialize hfi ctrl */
    rm_motor_hfi_init(&(p_instance_ctrl->signals.hfi_ctrl));

    /* Recalculate parameters */
    RM_MOTOR_SENSOR_BEMF_HFI_ParameterUpdate(p_ctrl, p_instance_ctrl->p_cfg);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates angle and speed using BEMF observer and HFI estimator.
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_hfi_example.c RM_MOTOR_SENSOR_BEMF_HFI_AngleSpeedCalc
 *
 * This function estimates the rotor angle and speed based on motor feedback and control mode.
 * It updates internal references and manages HFI, open-loop/PI and transitions.
 *
 * @param[in]  p_ctrl            Pointer to motor angle control structure.
 * @param[in]  p_input_inner     Pointer to inner loop input data.
 * @param[in]  p_input_outer     Pointer to outer loop input data.
 *
 * @retval FSP_SUCCESS         Calculation successful.
 * @retval FSP_ERR_ASSERTION   Null pointer or not open.
 * @retval FSP_ERR_NOT_OPEN    Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_HFI_AngleSpeedCalc (motor_sensor_ctrl_t * const        p_ctrl,
                                                   motor_sensor_input_inner_t * const p_input_inner,
                                                   motor_sensor_input_outer_t * const p_input_outer)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_hfi_instance_ctrl_t  * p_instance_ctrl   = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t      * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_input_inner;
    motor_shared_outer_to_position_speed_t * p_outer_data      =
        (motor_shared_outer_to_position_speed_t *) p_input_outer;

#if (RM_MOTOR_SENSOR_BEMF_HFI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_input_inner != NULL);
    FSP_ASSERT(p_input_outer != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_HFI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_sensor_bemf_hfi_process(p_instance_ctrl, p_from_inner_data, p_outer_data);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Retrieves the rotor position and speed in mechanical (rad) and (rad/s).
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_hfi_example.c RM_MOTOR_SENSOR_BEMF_HFI_PositionSpeedGet
 *
 * This function calculates the mechanical speed from the internal electrical speed state,
 * converting it using the motor's pole pair count. The position output is currently not implemented.
 *
 * @param[in]  p_ctrl   Pointer to the motor sensor control instance.
 * @param[out] p_pos    Pointer to store the calculated mechanical position (rad). (Currently not implemented.)
 * @param[out] p_speed  Pointer to store the calculated mechanical speed (rad/s).
 *
 * @retval FSP_SUCCESS         Calculation successful.
 * @retval FSP_ERR_ASSERTION   Null pointer or not open.
 * @retval FSP_ERR_NOT_OPEN    Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_HFI_PositionSpeedGet (motor_sensor_ctrl_t * const p_ctrl,
                                                     float * const               p_pos,
                                                     float * const               p_speed)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_HFI_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_pos != NULL);
    FSP_ASSERT(p_speed != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_HFI_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_parameter_ramp_t * p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

    *p_speed = p_instance_ctrl->signals.speed_el / p_motor_params->u2_mtr_pp; // (rad/s mech)

    *p_pos = 0.0F;

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSOR_BEMF_HFI)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Calculate angle and speed by using BEMF with HFI.
 *
 * This function manages HFI operation and BEMF.
 * It handles process of HFI and BEMF, and switch control mode between them.
 *
 * @param[in,out]  p_ctrl       Pointer to the motor sensor control instance.
 * @param[in]  p_input_inner    Pointer to the motor sensor input data structure from inner loop
 * @param[in]  p_input_outer    Pointer to the motor sensor input data structure from outer loop
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_bemf_hfi_process (motor_sensor_ctrl_t              * p_ctrl,
                                              motor_sensor_input_inner_t * const p_input_inner,
                                              motor_sensor_input_outer_t * const p_input_outer)
{
    float angle_el_temp;
    float sign_eq;

    motor_sensor_bemf_hfi_instance_ctrl_t  * p_instance_ctrl   = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t      * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_input_inner;
    motor_shared_outer_to_position_speed_t * p_outer_data      =
        (motor_shared_outer_to_position_speed_t *) p_input_outer;

    motor_parameter_ramp_t * p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

    p_instance_ctrl->signals.to_inner.i_d_ref_ow = 0.0F;

    /* Select control mode for outer loop */
    rm_motor_sensor_bemf_hfi_set_outer_mode(p_instance_ctrl);

    /* HFI process */
    if ((MOTOR_HFI_ESTMODE_POSEST == p_instance_ctrl->signals.state_estmode) ||
        (MOTOR_HFI_ESTMODE_DRIVE_SLOW == p_instance_ctrl->signals.state_estmode))
    {
        /* Save current */
        rm_motor_hfi_save_current(&(p_instance_ctrl->signals.hfi_ctrl), p_from_inner_data->i_d, p_from_inner_data->i_q);

        /* Pulse injection */
        rm_motor_hfi_vd_pulse_injection(&(p_instance_ctrl->signals.hfi_ctrl));

        /* Averaged current for removing ripple */
        p_from_inner_data->i_d = p_instance_ctrl->signals.hfi_ctrl.f4_id_ad_ave;
        p_from_inner_data->i_q = p_instance_ctrl->signals.hfi_ctrl.f4_iq_ad_ave;

        /* Calculated delta theta */
        rm_motor_hfi_calc_dtheta(&(p_instance_ctrl->signals.hfi_ctrl),
                                 p_motor_params->f4_mtr_ld,
                                 p_motor_params->f4_mtr_lq);

        /* Apply pll */
        p_instance_ctrl->signals.angle_err_el = p_instance_ctrl->signals.hfi_ctrl.f4_delta_ang;
        rm_motor_hfi_pll(&(p_instance_ctrl->signals.hfi_pll_est_ctrl), p_instance_ctrl->signals.angle_err_el,
                         &(p_instance_ctrl->signals.speed_el));

        /* 1/s */
        angle_el_temp  = p_instance_ctrl->signals.angle_el;
        angle_el_temp += (p_instance_ctrl->signals.speed_el * (p_instance_ctrl->signals.inner_control_period));

        if (angle_el_temp >= (MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF))
        {
            angle_el_temp = angle_el_temp - MOTOR_FUNDLIB_TWOPI;
        }
        else if (angle_el_temp < -(MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF))
        {
            angle_el_temp = angle_el_temp + MOTOR_FUNDLIB_TWOPI;
        }
        else
        {
            /* Do nothing */
        }

        p_instance_ctrl->signals.angle_el = angle_el_temp;

        p_instance_ctrl->signals.speed_el = p_instance_ctrl->signals.hfi_pll_est_ctrl.f4_i_est_speed;
    }
    else if ((MOTOR_HFI_ESTMODE_DRIVE_MID == p_instance_ctrl->signals.state_estmode) ||
             (MOTOR_HFI_ESTMODE_DRIVE_MID_M == p_instance_ctrl->signals.state_estmode))
    {
        /* Save current */
        rm_motor_hfi_save_current(&(p_instance_ctrl->signals.hfi_ctrl), p_from_inner_data->i_d, p_from_inner_data->i_q);

        /* Pulse injection */
        rm_motor_hfi_vd_pulse_injection(&(p_instance_ctrl->signals.hfi_ctrl));

        /* Averaged current for removing ripple */
        p_from_inner_data->i_d = p_instance_ctrl->signals.hfi_ctrl.f4_id_ad_ave;
        p_from_inner_data->i_q = p_instance_ctrl->signals.hfi_ctrl.f4_iq_ad_ave;

        /* State change counter */
        p_instance_ctrl->signals.hfi_ctrl.u1_cur_chg_cnt++;
    }
    else
    {
        /* Do nothing */
    }

    if ((MOTOR_HFI_ESTMODE_DRIVE_SLOW == p_instance_ctrl->signals.state_estmode) ||
        (MOTOR_HFI_ESTMODE_DRIVE_MID == p_instance_ctrl->signals.state_estmode) ||
        (MOTOR_HFI_ESTMODE_DRIVE_MID_M == p_instance_ctrl->signals.state_estmode) ||
        (MOTOR_HFI_ESTMODE_DRIVE_HIGH == p_instance_ctrl->signals.state_estmode))
    {
        /* Estimate angle and speed using BEMF observer */
        rm_motor_bemf_obs_observer(&(p_instance_ctrl->signals.bemf_obs_ctrl),
                                   p_motor_params,
                                   p_from_inner_data->v_d_ref,
                                   p_from_inner_data->v_q_ref,
                                   p_from_inner_data->i_d,
                                   p_from_inner_data->i_q);

        if (MOTOR_HFI_ESTMODE_DRIVE_SLOW != p_instance_ctrl->signals.state_estmode)
        {
            /* Calculate BEMF */
            p_instance_ctrl->signals.e_d = rm_motor_bemf_obs_calc_d(&(p_instance_ctrl->signals.bemf_obs_ctrl),
                                                                    p_motor_params,
                                                                    p_instance_ctrl->signals.speed_el,
                                                                    p_from_inner_data->i_q);
            p_instance_ctrl->signals.e_q = rm_motor_bemf_obs_calc_q(&(p_instance_ctrl->signals.bemf_obs_ctrl),
                                                                    p_motor_params,
                                                                    p_instance_ctrl->signals.speed_el,
                                                                    p_from_inner_data->i_d);

            /* Get the sign of e_q */
            sign_eq = (p_instance_ctrl->signals.e_q >= 0.0F) ? 1.0F : -1.0F;

            /* Calculate phase error Zero-division prevention */
            p_instance_ctrl->signals.angle_err_el =
                sign_eq * atan2f(p_instance_ctrl->signals.e_d, fabsf(p_instance_ctrl->signals.e_q));

            /* Prevent phase error becoming NAN when ed&eq  is 0 */
            if (isnan(p_instance_ctrl->signals.angle_err_el))
            {
                p_instance_ctrl->signals.angle_err_el = 0.0F;
            }

            /* Estimate angle and speed */
            rm_motor_bemf_obs_pll(&(p_instance_ctrl->signals.pll_est_ctrl), p_instance_ctrl->signals.angle_err_el,
                                  &(p_instance_ctrl->signals.speed_el));

            /* 1/s */
            angle_el_temp  = p_instance_ctrl->signals.angle_el;
            angle_el_temp += (p_instance_ctrl->signals.speed_el * (p_instance_ctrl->signals.inner_control_period));

            if (angle_el_temp >= (MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF))
            {
                angle_el_temp = angle_el_temp - MOTOR_FUNDLIB_TWOPI;
            }
            else if (angle_el_temp < -(MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF))
            {
                angle_el_temp = angle_el_temp + MOTOR_FUNDLIB_TWOPI;
            }
            else
            {
                /* Do nothing */
            }

            p_instance_ctrl->signals.angle_el = angle_el_temp;
        }
    }

    /* Speed command reference */
    (p_instance_ctrl)->signals.speed_ref_el_ctrl = p_outer_data->speed_mech_ref_ctrl * p_motor_params->u2_mtr_pp;

    /* LPF for speed */
    p_instance_ctrl->signals.speed_el_lpf = p_instance_ctrl->signals.speed_el;

    /* Id/Iq status select */
    rm_motor_sensor_bemf_hfi_est_status_select(p_instance_ctrl, p_from_inner_data);

    /* Setting voltage */
    rm_motor_sensor_bemf_hfi_vd_pulse_set(p_instance_ctrl);
}                                      /* End of function rm_motor_sensor_bemf_hfi_process */

/*******************************************************************************************************************//**
 * @brief Select estimation status used in BEMF with HFI.
 *
 * This function manages the state machine for HFI.
 * It handles estimation mode of HFI and select the magnitude and pulse freq of injected voltage
 * based on estimation mode.
 *
 * @param[in,out]  p_ctrl       Pointer to the motor sensor control instance.
 * @param[in]  p_input_inner    Pointer to the motor sensor input data structure from inner loop
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_bemf_hfi_est_status_select (motor_sensor_ctrl_t              * p_ctrl,
                                                        motor_sensor_input_inner_t * const p_input_inner)
{
    uint8_t i;
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl   = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t     * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_input_inner;
    motor_sensor_bemf_hfi_extended_cfg_t  * p_extended_cfg    =
        (motor_sensor_bemf_hfi_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    motor_parameter_ramp_t * p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

    switch (p_instance_ctrl->signals.state_estmode)
    {
        case MOTOR_HFI_ESTMODE_POWEROFF:
        {
            p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_INIT;

            break;
        }

        case MOTOR_HFI_ESTMODE_INIT:
        {
            p_instance_ctrl->signals.state_estmode                 = MOTOR_HFI_ESTMODE_POSEST;
            p_instance_ctrl->signals.hfi_ctrl.u2_ang_est_count     = 0;
            p_instance_ctrl->signals.hfi_ctrl.u1_div_ang_cnt       = 0;
            p_instance_ctrl->signals.hfi_ctrl.u1_pf_calculated     = MOTOR_FUNDLIB_FLAG_CLEAR;
            p_instance_ctrl->signals.hfi_ctrl.u1_posest_calculated = MOTOR_FUNDLIB_FLAG_CLEAR;
            p_instance_ctrl->signals.hfi_ctrl.f4_volt_pulse_inj    =
                p_instance_ctrl->signals.hfi_ctrl.f4_boot_pulse_vd_inj;
            p_instance_ctrl->signals.hfi_ctrl.u1_pulse_freq =
                p_instance_ctrl->signals.hfi_ctrl.u1_boot_pulse_freq;

            break;
        }

        case MOTOR_HFI_ESTMODE_POSEST:
        {
            p_instance_ctrl->signals.hfi_ctrl.f4_div_ang =
                (p_instance_ctrl->signals.angle_el - p_instance_ctrl->signals.hfi_ctrl.f4_last_ang);

            if (fabsf(p_instance_ctrl->signals.hfi_ctrl.f4_div_ang) >
                (MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF))
            {
                if (p_instance_ctrl->signals.hfi_ctrl.f4_div_ang > 0.0F)
                {
                    p_instance_ctrl->signals.hfi_ctrl.f4_div_ang -= MOTOR_FUNDLIB_TWOPI;
                }
                else
                {
                    p_instance_ctrl->signals.hfi_ctrl.f4_div_ang += MOTOR_FUNDLIB_TWOPI;
                }
            }

            p_instance_ctrl->signals.hfi_ctrl.f4_last_ang = p_instance_ctrl->signals.angle_el;

            p_instance_ctrl->signals.hfi_ctrl.u2_ang_est_count++;

            /* When the magnetic pole position estimation value converges within the desired time and */
            /* within the desired threshold range. */
            if (p_instance_ctrl->signals.hfi_ctrl.u2_ang_est_count >= p_extended_cfg->hfi_posest_time)
            {
                /* Polarity check */
                if ((p_extended_cfg->hfi_pf_threshold <= fabsf(p_instance_ctrl->signals.hfi_ctrl.f4_pf)) &&
                    (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.hfi_ctrl.u1_pf_calculated))
                {
                    rm_motor_sensor_bemf_hfi_update_polarity(p_instance_ctrl);
                    p_instance_ctrl->signals.hfi_ctrl.u1_pf_calculated = MOTOR_FUNDLIB_FLAG_SET;
                }
                else if ((p_instance_ctrl->signals.hfi_ctrl.u2_ang_est_count >= p_extended_cfg->u2_est_timeout_cnt) &&
                         (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.hfi_ctrl.u1_pf_calculated))
                {
                    p_instance_ctrl->signals.to_inner.sensor_error_flag |= MOTOR_SENSOR_ERROR_HFI_FAIL_POLES;
                }
                else
                {
                    /* Do nothing */
                }

                /* Angle estimation convergence check */
                if ((MOTOR_HFI_ANG_THRESHOLD >= fabsf(p_instance_ctrl->signals.hfi_ctrl.f4_div_ang)) &&
                    (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.hfi_ctrl.u1_posest_calculated))
                {
                    p_instance_ctrl->signals.hfi_ctrl.u1_div_ang_cnt++;
                    if (MOTOR_HFI_CONVERGENCE_COUNT <= p_instance_ctrl->signals.hfi_ctrl.u1_div_ang_cnt)
                    {
                        p_instance_ctrl->signals.hfi_ctrl.u1_posest_calculated = MOTOR_FUNDLIB_FLAG_SET;
                    }
                }
                else if ((p_instance_ctrl->signals.hfi_ctrl.u2_ang_est_count >= p_extended_cfg->u2_est_timeout_cnt) &&
                         (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.hfi_ctrl.u1_posest_calculated))
                {
                    /* Timeout for position estimation calculation, set error flag */
                    p_instance_ctrl->signals.to_inner.sensor_error_flag |= MOTOR_SENSOR_ERROR_HFI_FAIL_POSITION;
                }
                else
                {
                    p_instance_ctrl->signals.hfi_ctrl.u1_div_ang_cnt = 0;
                }

                if ((MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.hfi_ctrl.u1_pf_calculated) &&
                    (MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.hfi_ctrl.u1_posest_calculated))
                {
                    p_instance_ctrl->signals.hfi_ctrl.f4_volt_pulse_inj =
                        p_instance_ctrl->signals.hfi_ctrl.f4_drive_pulse_vd_inj;

                    if (p_instance_ctrl->signals.hfi_ctrl.u1_drive_pulse_freq <= MOTOR_HFI_TABLE_SIZE)
                    {
                        p_instance_ctrl->signals.hfi_ctrl.u1_pulse_freq =
                            p_instance_ctrl->signals.hfi_ctrl.u1_drive_pulse_freq;
                    }
                    else
                    {
                        p_instance_ctrl->signals.hfi_ctrl.u1_pulse_freq = 1;
                    }

                    p_instance_ctrl->signals.hfi_ctrl.u2_estmode_state_chg_cnt = 0;
                    p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_DRIVE_SLOW;
                }
            }

            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_SLOW:
        {
            p_instance_ctrl->signals.hfi_ctrl.u2_estmode_state_chg_cnt++;

            if ((fabsf(p_instance_ctrl->signals.speed_el) >
                 (p_extended_cfg->hfi_mech_speed_slow_to_high * (float) p_motor_params->u2_mtr_pp)) &&
                (p_instance_ctrl->signals.hfi_ctrl.u2_estmode_state_chg_cnt > MOTOR_HFI_SLOW_TO_HIGH_WAIT_TIME))
            {
                p_instance_ctrl->signals.pll_est_ctrl.f4_i_est_speed =
                    p_instance_ctrl->signals.hfi_pll_est_ctrl.f4_i_est_speed;
                p_instance_ctrl->signals.hfi_ctrl.u2_estmode_state_chg_cnt = 0;
                p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_DRIVE_MID;
            }

            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_MID:
        {
            if (MOTOR_HFI_CHARGECNT_TOHIGH <= p_instance_ctrl->signals.hfi_ctrl.u1_cur_chg_cnt)
            {
                p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_DRIVE_HIGH;
            }

            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_HIGH:
        {
            p_instance_ctrl->signals.hfi_ctrl.u2_estmode_state_chg_cnt++;

            if (((fabsf(p_instance_ctrl->signals.speed_el) <
                  (p_extended_cfg->hfi_mech_speed_high_to_slow * (float) p_motor_params->u2_mtr_pp)) &&
                 (p_instance_ctrl->signals.hfi_ctrl.u2_estmode_state_chg_cnt > MOTOR_HFI_HIGH_TO_SLOW_WAIT_TIME)))
            {
                p_instance_ctrl->signals.hfi_ctrl.u1_cur_chg_cnt = 0;

                for (i = 0; i < MOTOR_HFI_TABLE_SIZE; i++)
                {
                    p_instance_ctrl->signals.hfi_ctrl.f4_array_iq_p[i] = p_from_inner_data->i_q;
                    p_instance_ctrl->signals.hfi_ctrl.f4_array_iq_n[i] = p_from_inner_data->i_q;

                    p_instance_ctrl->signals.hfi_ctrl.f4_array_id_p[i] = p_from_inner_data->i_d;
                    p_instance_ctrl->signals.hfi_ctrl.f4_array_id_n[i] = p_from_inner_data->i_d;
                }

                p_instance_ctrl->signals.hfi_ctrl.f4_delta_id              = 0.0F;
                p_instance_ctrl->signals.hfi_ctrl.f4_delta_iq              = 0.0F;
                p_instance_ctrl->signals.state_estmode                     = MOTOR_HFI_ESTMODE_DRIVE_MID_M;
                p_instance_ctrl->signals.hfi_ctrl.u2_estmode_state_chg_cnt = 0;

                p_instance_ctrl->signals.hfi_pll_est_ctrl.f4_i_est_speed = p_instance_ctrl->signals.speed_el;
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_MID_M:
        {
            if (MOTOR_HFI_CHARGECNT_TOSLOW <= p_instance_ctrl->signals.hfi_ctrl.u1_cur_chg_cnt)
            {
                p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_DRIVE_SLOW;
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_sensor_bemf_hfi_est_status_select */

/*******************************************************************************************************************//**
 * @brief Calculate the polarity of detected initial position
 *
 * This function calculate the polarity from PF value, and modify initial position.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_bemf_hfi_update_polarity (motor_sensor_ctrl_t * p_ctrl)
{
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

    float f4_angle_rad = p_instance_ctrl->signals.angle_el;
    float f4_pf        = p_instance_ctrl->signals.hfi_ctrl.f4_pf;

    if (f4_pf > 0.0F)
    {
        f4_angle_rad = f4_angle_rad + (MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF);
    }
    else
    {
        /* Do nothing */
    }

    if (f4_angle_rad > MOTOR_FUNDLIB_TWOPI)
    {
        f4_angle_rad = f4_angle_rad - MOTOR_FUNDLIB_TWOPI;
    }
    else if (f4_angle_rad < 0.0F)
    {
        f4_angle_rad = f4_angle_rad + MOTOR_FUNDLIB_TWOPI;
    }
    else
    {
        /* Do nothing */
    }

    p_instance_ctrl->signals.angle_el = f4_angle_rad;
}                                      /* End of function rm_motor_sensor_bemf_hfi_update_polarity */

/*******************************************************************************************************************//**
 * @brief Updates the control status of outer mode used in BEMF with HFI.
 *
 * This function manages the state machine for the outer mode in HFI mode.
 * It handles PI control or HFI control for outer module.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_bemf_hfi_set_outer_mode (motor_sensor_ctrl_t * p_ctrl)
{
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

    switch (p_instance_ctrl->signals.state_estmode)
    {
        case MOTOR_HFI_ESTMODE_POWEROFF:
        case MOTOR_HFI_ESTMODE_INIT:
        {
            p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_ID_UP_REF;
            break;
        }

        case MOTOR_HFI_ESTMODE_POSEST:
        {
            p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_VDVQ_REF;
            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_SLOW:
        case MOTOR_HFI_ESTMODE_DRIVE_MID:
        case MOTOR_HFI_ESTMODE_DRIVE_MID_M:
        case MOTOR_HFI_ESTMODE_DRIVE_HIGH:
        {
            p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_DEFAULT;
            break;
        }

        default:
        {
            break;
        }
    }
}                                      /* End of function rm_motor_sensor_bemf_hfi_set_outer_mode */

/*******************************************************************************************************************//**
 * @brief set injected voltage for additional reference dq-axis voltage.
 *
 * This function manages the additional reference voltage in dq-axis depending on estimation mode of HFI.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_bemf_hfi_vd_pulse_set (motor_sensor_ctrl_t * p_ctrl)
{
    motor_sensor_bemf_hfi_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_hfi_instance_ctrl_t *) p_ctrl;

    switch (p_instance_ctrl->signals.state_estmode)
    {
        case MOTOR_HFI_ESTMODE_POWEROFF:
        case MOTOR_HFI_ESTMODE_INIT:
        case MOTOR_HFI_ESTMODE_DRIVE_HIGH:
        {
            p_instance_ctrl->signals.to_inner.v_d_ref_inj = 0.0F;
            p_instance_ctrl->signals.to_inner.v_q_ref_inj = 0.0F;

            break;
        }

        case MOTOR_HFI_ESTMODE_POSEST:
        case MOTOR_HFI_ESTMODE_DRIVE_SLOW:
        {
            p_instance_ctrl->signals.to_inner.v_d_ref_inj = p_instance_ctrl->signals.hfi_ctrl.f4_ref_pulse_inj;
            p_instance_ctrl->signals.to_inner.v_q_ref_inj = 0.0F;
            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_MID:
        {
            if (p_instance_ctrl->signals.hfi_ctrl.u1_cur_chg_cnt <= 1)
            {
                p_instance_ctrl->signals.to_inner.v_d_ref_inj = p_instance_ctrl->signals.hfi_ctrl.f4_ref_pulse_inj *
                                                                MOTOR_FUNDLIB_MULTIPLE_HALF;
                p_instance_ctrl->signals.to_inner.v_q_ref_inj = 0.0F;
            }
            else
            {
                p_instance_ctrl->signals.to_inner.v_d_ref_inj = 0.0F;
                p_instance_ctrl->signals.to_inner.v_q_ref_inj = 0.0F;
            }

            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_MID_M:
        {
            p_instance_ctrl->signals.to_inner.v_d_ref_inj = p_instance_ctrl->signals.hfi_ctrl.f4_volt_pulse_inj *
                                                            MOTOR_FUNDLIB_MULTIPLE_HALF;
            p_instance_ctrl->signals.to_inner.v_q_ref_inj = 0.0F;

            break;
        }

        default:
        {
            break;
        }
    }
}                                      /* End of function rm_motor_sensor_bemf_hfi_vd_pulse_set */
