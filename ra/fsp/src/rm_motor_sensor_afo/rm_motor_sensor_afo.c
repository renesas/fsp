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
#include <bsp_api.h>
#include "rm_motor_sensor_afo_cfg.h"
#include "rm_motor_sensor_afo.h"
#include "rm_motor_mc_lib.h"
#include "rm_motor_sensor_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_SENSOR_AFO_OPEN    (0X4D534146ULL) /* "MSAF" */

#ifndef MOTOR_SENSOR_AFO_ERROR_RETURN

 #define MOTOR_SENSOR_AFO_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

#define     MOTOR_SENSOR_AFO_MIN_SPEED_REF       (0.001F)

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
#define     MOTOR_OPENLOOP_IQ_CONST              (4)

/* ESTMODE status using HFI */
#define     MOTOR_HFI_ESTMODE_POWEROFF           (0)
#define     MOTOR_HFI_ESTMODE_INIT               (1)
#define     MOTOR_HFI_ESTMODE_POSEST             (2)
#define     MOTOR_HFI_ESTMODE_DRIVE_SLOW         (3)
#define     MOTOR_HFI_ESTMODE_DRIVE_MID          (4)
#define     MOTOR_HFI_ESTMODE_DRIVE_HIGH         (5)
#define     MOTOR_HFI_ESTMODE_DRIVE_MID_M        (6)
#define     MOTOR_HFI_ESTMODE_IPD                (7)
#define     MOTOR_HFI_ESTMODE_IQ_CONST           (8)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static float rm_motor_sensor_afo_ol_set_id_ref(motor_sensor_ctrl_t * p_ctrl);
static float rm_motor_sensor_afo_ol_set_iq_ref(motor_sensor_ctrl_t * p_ctrl);
static void  rm_motor_sensor_afo_ol_set_outer_mode(motor_sensor_ctrl_t * p_ctrl);
static void  rm_motor_sensor_afo_with_openloop(motor_sensor_ctrl_t              * p_ctrl,
                                               motor_sensor_input_inner_t * const p_input_inner,
                                               motor_sensor_input_outer_t * const p_input_outer);
static float rm_motor_sensor_afo_hfi_set_id_ref(motor_sensor_ctrl_t * p_ctrl);
static float rm_motor_sensor_afo_hfi_set_iq_ref(motor_sensor_ctrl_t * p_ctrl);
static void  rm_motor_sensor_afo_hfi_est_status_select(motor_sensor_ctrl_t              * p_ctrl,
                                                       motor_sensor_input_inner_t * const p_input_inner);
static void rm_motor_sensor_afo_hfi_set_outer_mode(motor_sensor_ctrl_t * p_ctrl);
static void rm_motor_sensor_afo_hfi_update_polarity(motor_sensor_ctrl_t * p_ctrl);
static void rm_motor_sensor_afo_hfi_vd_pulse_set(motor_sensor_ctrl_t * p_ctrl);
static void rm_motor_sensor_afo_with_hfi(motor_sensor_ctrl_t              * p_ctrl,
                                         motor_sensor_input_inner_t * const p_input_inner,
                                         motor_sensor_input_outer_t * const p_input_outer);
static float rm_motor_sensor_afo_ol_damp_ctrl(motor_sensor_ctrl_t * p_ctrl);

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_sensor_api_t g_motor_sensor_on_motor_sensor_afo =
{
    .open             = RM_MOTOR_SENSOR_AFO_Open,
    .close            = RM_MOTOR_SENSOR_AFO_Close,
    .reset            = RM_MOTOR_SENSOR_AFO_Reset,
    .parameterUpdate  = RM_MOTOR_SENSOR_AFO_ParameterUpdate,
    .angleSpeedInit   = RM_MOTOR_SENSOR_AFO_AngleSpeedInit,
    .angleSpeedCalc   = RM_MOTOR_SENSOR_AFO_AngleSpeedCalc,
    .positionSpeedGet = RM_MOTOR_SENSOR_AFO_PositionSpeedGet,
};

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSOR_AFO
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Angle Estimation module. Implements @ref motor_sensor_api_t::open.
 *
 * Example:
 * @snippet rm_motor_sensor_afo_example.c RM_MOTOR_SENSOR_AFO_Open
 *
 * @retval FSP_SUCCESS              RM_MOTOR_SENSOR_AFO successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_AFO_Open (motor_sensor_ctrl_t * const p_ctrl, motor_sensor_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_AFO_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ASSERT(p_cfg != NULL);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(MOTOR_SENSOR_AFO_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif
    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->signals.state_id_ref         = MOTOR_OPENLOOP_ID_UP;
    p_instance_ctrl->signals.state_iq_ref         = MOTOR_OPENLOOP_IQ_ZERO_CONST;
    p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_ID_UP_REF;
    p_instance_ctrl->signals.state_estmode        = MOTOR_HFI_ESTMODE_INIT;

    p_instance_ctrl->signals.speed_el_lpf         = 0.0F;
    p_instance_ctrl->signals.flag_down_to_ol      = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.inner_control_period = 0.0F;
    p_instance_ctrl->signals.outer_control_period = 0.0F;

    p_instance_ctrl->signals.angle_el             = 0.0F;
    p_instance_ctrl->signals.speed_pi_status_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.flag_id_up_executed  = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_instance_ctrl->signals.to_inner.sensor_error_flag = MOTOR_SENSOR_ERROR_NONE;

    rm_motor_ipd_init(&(p_instance_ctrl->signals.ipd_ctrl));

    p_instance_ctrl->open = MOTOR_SENSOR_AFO_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Angle Estimation module. Implements @ref motor_sensor_api_t::close.
 *
 * Example:
 * @snippet rm_motor_sensor_afo_example.c RM_MOTOR_SENSOR_AFO_Close
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_AFO_Close (motor_sensor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_AFO_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_AFO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_af_obs_reset(&(p_instance_ctrl->signals.af_obs_ctrl));
    rm_motor_hfi_reset(&(p_instance_ctrl->signals.hfi_ctrl));
    rm_motor_hfi_pll_reset(&(p_instance_ctrl->signals.hfi_pll_est_ctrl));
    rm_motor_ipd_reset(&(p_instance_ctrl->signals.ipd_ctrl));

    p_instance_ctrl->signals.to_inner.sensor_error_flag = MOTOR_SENSOR_ERROR_NONE;

    p_instance_ctrl->signals.speed_pi_status_flag = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of Angle Estimation module. Implements @ref motor_sensor_api_t::reset
 *
 * Example:
 * @snippet rm_motor_sensor_afo_example.c RM_MOTOR_SENSOR_AFO_Reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_AFO_Reset (motor_sensor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_AFO_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_AFO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    rm_motor_af_obs_reset(&(p_instance_ctrl->signals.af_obs_ctrl));
    rm_motor_hfi_reset(&(p_instance_ctrl->signals.hfi_ctrl));
    rm_motor_hfi_pll_reset(&(p_instance_ctrl->signals.hfi_pll_est_ctrl));
    rm_motor_ipd_reset(&(p_instance_ctrl->signals.ipd_ctrl));

    p_instance_ctrl->signals.speed_el                   = 0.0F;
    p_instance_ctrl->signals.angle_el                   = 0.0F;
    p_instance_ctrl->signals.angle_err_el               = 0.0F;
    p_instance_ctrl->signals.speed_pi_status_flag       = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.flag_id_up_executed        = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.flag_down_to_ol            = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.ol_iq_down_step            = 0.0F;
    p_instance_ctrl->signals.speed_el_damp_comp         = 0.0F;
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

    rm_motor_opl_damp_reset(&(p_instance_ctrl->signals.openloop_ctrl));

    return err;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Angle&Speed Estimation. Implements @ref motor_sensor_api_t::parameterUpdate
 *
 * Example:
 * @snippet rm_motor_sensor_afo_example.c RM_MOTOR_SENSOR_AFO_ParameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data is update.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_AFO_ParameterUpdate (motor_sensor_ctrl_t * const      p_ctrl,
                                               motor_sensor_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    uint8_t u1_fc_div_fs;

#if (RM_MOTOR_SENSOR_AFO_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_cfg != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_AFO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ASSERT(NULL != p_cfg->p_extend);
#endif
    motor_sensor_afo_extended_cfg_t * p_extended_cfg = (motor_sensor_afo_extended_cfg_t *) p_cfg->p_extend;
    p_instance_ctrl->p_cfg = p_cfg;

    u1_fc_div_fs =
        (uint8_t) (p_instance_ctrl->p_from_inner->outer_control_period /
                   p_instance_ctrl->p_from_inner->inner_control_period);
    rm_motor_af_obs_gain_parameter_update(p_instance_ctrl->p_from_inner->p_motor_params,
                                          &(p_instance_ctrl->signals.af_obs_ctrl),
                                          p_extended_cfg->afo_res_coeff,
                                          p_extended_cfg->afo_speed_coeff,
                                          p_extended_cfg->afo_mech_speed_limit_for_gain,
                                          p_extended_cfg->afo_mech_speed_limit_for_model,
                                          p_extended_cfg->afo_adaptive_omega,
                                          p_extended_cfg->afo_speed_coeff_lpf_omega,
                                          u1_fc_div_fs,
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

    rm_motor_opl_damp_init(&(p_instance_ctrl->signals.openloop_ctrl),
                           p_extended_cfg->ol_sub_param.f_fb_speed_limit_rate);
    rm_motor_opl_damp_r_set_gain(&(p_instance_ctrl->signals.openloop_ctrl),
                                 p_instance_ctrl->p_from_inner->p_motor_params->u2_mtr_pp,
                                 p_instance_ctrl->p_from_inner->p_motor_params->f4_mtr_m,
                                 p_instance_ctrl->p_from_inner->p_motor_params->f4_mtr_j,
                                 p_extended_cfg->d_param.ol_damping_zeta,
                                 p_extended_cfg->d_param.ed_hpf_omega,
                                 p_extended_cfg->ol_param.f4_ol_id_ref,
                                 p_extended_cfg->ol_param.f4_id_down_speed_mech_rad * p_instance_ctrl->p_from_inner->p_motor_params->u2_mtr_pp,
                                 p_instance_ctrl->signals.outer_control_period);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Sets pointers to angle and speed variables, and configures extra data structures for the AFO observer.
 *
 * Example:
 * @snippet rm_motor_sensor_afo_example.c RM_MOTOR_SENSOR_AFO_AngleSpeedInit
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
fsp_err_t RM_MOTOR_SENSOR_AFO_AngleSpeedInit (motor_sensor_ctrl_t * const          p_ctrl,
                                              float                             ** pp_speed,
                                              float                             ** pp_angle,
                                              motor_sensor_data_exchange_t * const p_out_extra_data)
{
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_AFO_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_out_extra_data != NULL);
    FSP_ASSERT(pp_speed != NULL);
    FSP_ASSERT(pp_angle != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_AFO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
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

    /* Initialize af observer */
    rm_motor_af_obs_init(&(p_instance_ctrl->signals.af_obs_ctrl));

    /* Initialize hfi ctrl */
    rm_motor_hfi_init(&(p_instance_ctrl->signals.hfi_ctrl));

    /* Recalculate parameters */
    RM_MOTOR_SENSOR_AFO_ParameterUpdate(p_ctrl, p_instance_ctrl->p_cfg);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates angle and speed using AFO observer and open-loop estimator.
 *
 * Example:
 * @snippet rm_motor_sensor_afo_example.c RM_MOTOR_SENSOR_AFO_AngleSpeedCalc
 *
 * This function estimates the rotor angle and speed based on motor feedback and control mode.
 * It updates internal references and manages HFI, open-loop/PI and transitions.
 *
 * @param[in]  p_ctrl      Pointer to motor angle control structure.
 * @param[in]  p_input_inner     Pointer to inner loop input data.
 * @param[in]  p_input_outer     Pointer to outer loop input data.
 *
 * @retval FSP_SUCCESS         Calculation successful.
 * @retval FSP_ERR_ASSERTION   Null pointer.
 * @retval FSP_ERR_NOT_OPEN    Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_AFO_AngleSpeedCalc (motor_sensor_ctrl_t * const        p_ctrl,
                                              motor_sensor_input_inner_t * const p_input_inner,
                                              motor_sensor_input_outer_t * const p_input_outer)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_afo_instance_ctrl_t       * p_instance_ctrl   = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t      * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_input_inner;
    motor_shared_outer_to_position_speed_t * p_outer_data      =
        (motor_shared_outer_to_position_speed_t *) p_input_outer;

#if (RM_MOTOR_SENSOR_AFO_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_input_inner != NULL);
    FSP_ASSERT(p_input_outer != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_AFO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_sensor_afo_extended_cfg_t * p_extended_cfg =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    switch (p_extended_cfg->afo_slow_mode)
    {
        case MOTOR_MCSENSOR_AFO_WITH_HFI:
        {
            rm_motor_sensor_afo_with_hfi(p_instance_ctrl, p_from_inner_data, p_outer_data);
            break;
        }

        case MOTOR_MCSENSOR_AFO_WITH_OPENLOOP:
        default:
        {
            rm_motor_sensor_afo_with_openloop(p_instance_ctrl, p_from_inner_data, p_outer_data);
            break;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Retrieves the rotor position and speed in mechanical [rad] and [rad/s].
 *
 * Example:
 * @snippet rm_motor_sensor_afo_example.c RM_MOTOR_SENSOR_AFO_PositionSpeedGet
 *
 * This function calculates the mechanical speed from the internal electrical speed state,
 * converting it using the motor's pole pair count. The position output is currently not implemented.
 *
 * @param[in]  p_ctrl   Pointer to the motor sensor control instance.
 * @param[out] p_pos    Pointer to store the calculated mechanical position [rad]. (Currently not implemented.)
 * @param[out] p_speed  Pointer to store the calculated mechanical speed [rad/s].
 *
 * @retval FSP_SUCCESS         Calculation successful.
 * @retval FSP_ERR_ASSERTION   Null pointer.
 * @retval FSP_ERR_NOT_OPEN    Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_AFO_PositionSpeedGet (motor_sensor_ctrl_t * const p_ctrl,
                                                float * const               p_pos,
                                                float * const               p_speed)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_parameter_ramp_t           * p_motor_params;

#if (RM_MOTOR_SENSOR_AFO_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_pos != NULL);
    FSP_ASSERT(p_speed != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_AFO_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

    *p_speed = p_instance_ctrl->signals.speed_el / p_motor_params->u2_mtr_pp; // [rad/s mech]

    *p_pos = 0.0F;

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSOR_AFO)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Updates the q-axis current reference depending on the open-loop/PI state used in AFO.
 *
 * This function calculates and updates the Iq reference value based on the current state machine
 * for open-loop and PI mode transitions. It applies limits and handles state transitions.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor angle control structure.
 * @return     Iq reference value.
 **********************************************************************************************************************/
static float rm_motor_sensor_afo_ol_set_iq_ref (motor_sensor_ctrl_t * p_ctrl)
{
    float i_q_ref_buf = 0.0F;
    float temp_value  = 0.0F;

    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_sensor_afo_extended_cfg_t  * p_extended_cfg  =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.flag_down_to_ol)
    {
        p_instance_ctrl->signals.state_iq_ref    = MOTOR_OPENLOOP_IQ_DOWN;
        p_instance_ctrl->signals.ol_iq_down_step = (p_extended_cfg->ol_param.f4_ol_iq_down_step_ratio) *
                                                   MOTOR_FUNDLIB_DIV_8BIT *
                                                   p_instance_ctrl->signals.to_inner.i_q_ref_ow;
    }

    switch (p_instance_ctrl->signals.state_iq_ref)
    {
        case MOTOR_OPENLOOP_IQ_ZERO_CONST:
        {
            /* Iq command will always be zero in this state */
            i_q_ref_buf = 0.0F;

            temp_value = fabsf(p_instance_ctrl->signals.speed_ref_el_ctrl);

            if (temp_value >=
                (p_extended_cfg->ol_param.f4_id_down_speed_mech_rad *
                 p_instance_ctrl->p_from_inner->p_motor_params->u2_mtr_pp))
            {
                p_instance_ctrl->signals.state_iq_ref = MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT;

                if (MOTOR_FUNDLIB_FLAG_SET == p_extended_cfg->openloop_damping)
                {
                    rm_motor_opl_damp_reset(&(p_instance_ctrl->signals.openloop_ctrl));
                    p_instance_ctrl->signals.speed_el_damp_comp = 0.0F;
                }
            }

            break;
        }

        case MOTOR_OPENLOOP_IQ_DOWN:
        {
            i_q_ref_buf = p_instance_ctrl->signals.to_inner.i_q_ref_ow - p_instance_ctrl->signals.ol_iq_down_step;
            temp_value  = p_instance_ctrl->signals.ol_iq_down_step * i_q_ref_buf;
            if (temp_value <= 0.0F)
            {
                i_q_ref_buf = 0.0F;
                p_instance_ctrl->signals.state_iq_ref = MOTOR_OPENLOOP_IQ_ZERO_CONST;
            }

            break;
        }

        case MOTOR_OPENLOOP_IQ_CONST:
        {
            i_q_ref_buf = p_extended_cfg->ipd_cfg.f4_iq_ref_const;

            temp_value = fabsf(p_instance_ctrl->signals.speed_ref_el_ctrl);

            if (temp_value >=
                (p_extended_cfg->ol_param.f4_id_down_speed_mech_rad *
                 p_instance_ctrl->p_from_inner->p_motor_params->u2_mtr_pp))
            {
                p_instance_ctrl->signals.state_iq_ref = MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT;

                if (MOTOR_FUNDLIB_FLAG_SET == p_extended_cfg->openloop_damping)
                {
                    rm_motor_opl_damp_reset(&(p_instance_ctrl->signals.openloop_ctrl));
                    p_instance_ctrl->signals.speed_el_damp_comp = 0.0F;
                }
            }

            break;
        }

        case MOTOR_OPENLOOP_IQ_AUTO_ADJ:
        case MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT:
        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Return iq reference */
    return i_q_ref_buf;
}                                      /* End of function rm_motor_sensor_afo_ol_set_iq_ref */

/*******************************************************************************************************************//**
 * @brief Updates the d-axis current reference during open-loop operation used in AFO.
 *
 * This function manages the state machine for the d-axis current reference (Id) in open-loop mode.
 * It handles ramp-up, constant, ramp-down, and zero/flux-weakening states, adjusting the Id reference
 * value according to the cmurrent state, step sizes, and thresholds configured in the extended parameters.
 * State transitions occur based on speed and Id reference limits.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return     Id reference value.
 **********************************************************************************************************************/
static float rm_motor_sensor_afo_ol_set_id_ref (motor_sensor_ctrl_t * p_ctrl)
{
    float i_d_ref_buf = 0.0F;
    float temp_value  = 0.0F;

    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_sensor_afo_extended_cfg_t  * p_extended_cfg  =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.flag_down_to_ol)
    {
        p_instance_ctrl->signals.state_id_ref = MOTOR_OPENLOOP_ID_UP;
    }

    switch (p_instance_ctrl->signals.state_id_ref)
    {
        case MOTOR_OPENLOOP_ID_UP:
        {
            i_d_ref_buf = p_instance_ctrl->signals.to_inner.i_d_ref_ow + p_extended_cfg->ol_param.f4_ol_id_up_step;
            if (i_d_ref_buf >= p_extended_cfg->ol_param.f4_ol_id_ref)
            {
                i_d_ref_buf = p_extended_cfg->ol_param.f4_ol_id_ref;
                p_instance_ctrl->signals.state_id_ref = MOTOR_OPENLOOP_ID_CONST;
            }

            break;
        }

        case MOTOR_OPENLOOP_ID_CONST:
        {
            i_d_ref_buf = p_instance_ctrl->signals.to_inner.i_d_ref_ow;

            temp_value = fabsf(p_instance_ctrl->signals.speed_ref_el_ctrl);

            if (temp_value >=
                p_extended_cfg->ol_param.f4_id_down_speed_mech_rad *
                p_instance_ctrl->p_from_inner->p_motor_params->u2_mtr_pp)
            {
                p_instance_ctrl->signals.state_id_ref = MOTOR_OPENLOOP_ID_DOWN;
            }

            break;
        }

        case MOTOR_OPENLOOP_ID_DOWN:
        {
            i_d_ref_buf = p_instance_ctrl->signals.to_inner.i_d_ref_ow - p_extended_cfg->ol_param.f4_ol_id_down_step;
            if (0.0F >= i_d_ref_buf)
            {
                i_d_ref_buf = 0.0F;
                p_instance_ctrl->signals.state_id_ref = MOTOR_OPENLOOP_ID_ZERO_CONST;
            }

            break;
        }

        case MOTOR_OPENLOOP_ID_ZERO_CONST:
        case MOTOR_OPENLOOP_ID_FLUXWKN:
        {
            i_d_ref_buf = 0.0F;

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    return i_d_ref_buf;
}                                      /* End of function rm_motor_sensor_afo_ol_set_id_ref */

/*******************************************************************************************************************//**
 * @brief Updates the control status of outer mode used in AFO with open-loop.
 *
 * This function manages the state machine for the outer mode in open-loop mode.
 * It handles PI control or open-loop control for outer module.
 *
 * @param[in]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_afo_ol_set_outer_mode (motor_sensor_ctrl_t * p_ctrl)
{
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_parameter_ramp_t           * p_motor_params  = p_instance_ctrl->p_from_inner->p_motor_params;
    motor_sensor_afo_extended_cfg_t  * p_extended_cfg  =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if ((MOTOR_MCSENSOR_AFO_FROM_IPD == p_extended_cfg->afo_standstill_mode) &&
        (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.ipd_ctrl.u1_flag_ipd_end))
    {
        p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_VUVW_REF;
    }
    else if ((MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.ipd_ctrl.u1_flag_ipd_end) &&
             (MOTOR_CTRLMODE_VUVW_REF == p_instance_ctrl->signals.to_inner.mode_sensor))
    {
        p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_IDIQ_REF;
        p_instance_ctrl->signals.state_id_ref         = MOTOR_OPENLOOP_ID_ZERO_CONST;
        p_instance_ctrl->signals.state_iq_ref         = MOTOR_OPENLOOP_IQ_CONST;
        p_instance_ctrl->signals.flag_id_up_executed  = MOTOR_FUNDLIB_FLAG_SET;
        rm_motor_af_obs_flux_set(&(p_instance_ctrl->signals.af_obs_ctrl),
                                 p_motor_params,
                                 p_instance_ctrl->signals.angle_el);
    }
    else if (p_instance_ctrl->signals.state_id_ref == MOTOR_OPENLOOP_ID_UP)
    {
        if (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.flag_id_up_executed)
        {
            p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_ID_UP_REF;
            p_instance_ctrl->signals.flag_id_up_executed  = MOTOR_FUNDLIB_FLAG_SET;
            rm_motor_af_obs_flux_set(&(p_instance_ctrl->signals.af_obs_ctrl), p_motor_params, 0.0F);
        }
    }
    else
    {
        switch (p_instance_ctrl->signals.state_iq_ref)
        {
            case MOTOR_OPENLOOP_IQ_ZERO_CONST:
            case MOTOR_OPENLOOP_IQ_AUTO_ADJ:
            case MOTOR_OPENLOOP_IQ_DOWN:
            case MOTOR_OPENLOOP_IQ_CONST:
            {
                p_instance_ctrl->signals.to_inner.mode_sensor   = MOTOR_CTRLMODE_IDIQ_REF;
                p_instance_ctrl->signals.af_obs_ctrl.u1_ctrl_on = MOTOR_FUNDLIB_FLAG_CLEAR;
                break;
            }

            case MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT:
            {
                p_instance_ctrl->signals.to_inner.mode_sensor   = MOTOR_CTRLMODE_DEFAULT;
                p_instance_ctrl->signals.af_obs_ctrl.u1_ctrl_on = MOTOR_FUNDLIB_FLAG_SET;
                break;
            }

            default:
            {
                break;
            }
        }
    }
}                                      /* End of function rm_motor_sensor_afo_ol_set_outer_mode */

/*******************************************************************************************************************//**
 * @brief Calculate angle and speed by using AFO with open-loop.
 *
 * This function manages open-loop operation and AFO.
 * It handles process of open-loop and AFO, and switch control mode between them.
 *
 * @param[in,out]  p_ctrl           Pointer to the motor sensor control instance.
 * @param[in]  p_input_inner    Pointer to the motor sensor input data structure from inner loop
 * @param[in]  p_input_outer    Pointer to the motor sensor input data structure from outer loop
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_afo_with_openloop (motor_sensor_ctrl_t              * p_ctrl,
                                               motor_sensor_input_inner_t * const p_input_inner,
                                               motor_sensor_input_outer_t * const p_input_outer)
{
    float angle_el_temp = 0.0F;
    float f4_id0_ref    = 0.0F;
    float f4_iq0_ref    = 0.0F;
    float f4_temp0;
    float f4_i_ab[2];
    float f4_v_ab[2];
    float f4_sin_el;
    float f4_cos_el;

    motor_sensor_afo_instance_ctrl_t       * p_instance_ctrl   = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t      * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_input_inner;
    motor_shared_outer_to_position_speed_t * p_outer_data      =
        (motor_shared_outer_to_position_speed_t *) p_input_outer;

    motor_parameter_ramp_t * p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

    motor_sensor_afo_extended_cfg_t * p_extended_cfg =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT == p_instance_ctrl->signals.state_iq_ref)
    {
        f4_temp0 = fabsf(p_instance_ctrl->signals.speed_ref_el_ctrl);

        if (f4_temp0 < (p_extended_cfg->ol_param.f4_id_up_speed_mech_rad * p_motor_params->u2_mtr_pp))
        {
            p_instance_ctrl->signals.flag_down_to_ol   = MOTOR_FUNDLIB_FLAG_SET;
            p_instance_ctrl->signals.speed_ref_el_ctrl = p_instance_ctrl->signals.speed_el_lpf;
        }
    }

    /* Set Id/Iq reference */
    f4_id0_ref = rm_motor_sensor_afo_ol_set_id_ref(p_instance_ctrl);
    f4_iq0_ref = rm_motor_sensor_afo_ol_set_iq_ref(p_instance_ctrl);
    if (MOTOR_OPENLOOP_IQ_CONST == p_instance_ctrl->signals.state_iq_ref)
    {
        f4_iq0_ref = copysignf(f4_iq0_ref, p_outer_data->speed_mech_ref_ctrl);
    }

    /* Apply to internal id/iq ref buffer */
    p_instance_ctrl->signals.to_inner.i_d_ref_ow = f4_id0_ref;
    p_instance_ctrl->signals.to_inner.i_q_ref_ow = f4_iq0_ref;

    /* Select control mode for outer loop */
    rm_motor_sensor_afo_ol_set_outer_mode(p_instance_ctrl);

    rm_motor_transform_sincos(p_instance_ctrl->signals.angle_el, &f4_sin_el, &f4_cos_el);

    /* Calculate current and voltage for AB - axis */
    rm_motor_transform_dq_ab(f4_sin_el, f4_cos_el, &p_from_inner_data->i_d, f4_i_ab);
    rm_motor_transform_dq_ab(f4_sin_el, f4_cos_el, &p_from_inner_data->v_d_ref, f4_v_ab);

    /* Set reference speed for af obs */
    p_instance_ctrl->signals.af_obs_ctrl.f4_ref_speed_rad = p_instance_ctrl->signals.speed_ref_el_ctrl;

    /* Estimate angle and speed using adaptive flux observer */
    rm_motor_af_obs_observer(&(p_instance_ctrl->signals.af_obs_ctrl),
                             p_motor_params,
                             f4_v_ab[0],
                             f4_v_ab[1],
                             f4_i_ab[0],
                             f4_i_ab[1]);

    /* Select speed */
    if (MOTOR_FUNDLIB_FLAG_SET == p_outer_data->speed_pi_status_flag)
    {
        /* Use the speed from adaptive flux observer */
        p_instance_ctrl->signals.speed_el = p_instance_ctrl->signals.af_obs_ctrl.f4_est_speed;
        angle_el_temp = p_instance_ctrl->signals.af_obs_ctrl.f4_angle_est;
    }
    else if (MOTOR_CTRLMODE_VUVW_REF == p_instance_ctrl->signals.to_inner.mode_sensor)
    {
        /* Set voltage reference and detect maximum current */
        rm_motor_ipd_run(&(p_instance_ctrl->signals.ipd_ctrl),
                         &(p_extended_cfg->ipd_cfg),
                         p_instance_ctrl->p_from_inner->i_u,
                         p_instance_ctrl->p_from_inner->i_v,
                         p_instance_ctrl->p_from_inner->i_w);
        p_instance_ctrl->signals.to_inner.v_u_ref_ow = p_instance_ctrl->signals.ipd_ctrl.f4_vu_ref;
        p_instance_ctrl->signals.to_inner.v_v_ref_ow = p_instance_ctrl->signals.ipd_ctrl.f4_vv_ref;
        p_instance_ctrl->signals.to_inner.v_w_ref_ow = p_instance_ctrl->signals.ipd_ctrl.f4_vw_ref;

        if (MOTOR_IPD_STATE_END == p_instance_ctrl->signals.ipd_ctrl.u1_ipd_inj_status)
        {
            /* Estimate angle by IPD */
            rm_motor_ipd_est_angle(&(p_instance_ctrl->signals.ipd_ctrl));
            angle_el_temp = p_instance_ctrl->signals.ipd_ctrl.f4_ipd_angle_rad;
        }
        else
        {
            /*Do Nothing*/
        }
    }
    else
    {
        /* Use the speed from open Loop control */
        if (MOTOR_MCSENSOR_OPENLOOP_DAMPING_ENABLE == p_extended_cfg->openloop_damping)
        {
            /* Damping control */
            p_instance_ctrl->signals.speed_el_damp_comp = rm_motor_sensor_afo_ol_damp_ctrl(p_instance_ctrl);

            p_instance_ctrl->signals.speed_el =
                (p_outer_data->speed_mech_ref_ctrl * p_motor_params->u2_mtr_pp) -
                p_instance_ctrl->signals.speed_el_damp_comp;
        }
        else
        {
            p_instance_ctrl->signals.speed_el = p_outer_data->speed_mech_ref_ctrl * p_motor_params->u2_mtr_pp;
        }

        angle_el_temp = p_instance_ctrl->signals.angle_el;
    }

    /* 1/s */
    angle_el_temp += (p_instance_ctrl->signals.speed_el * (p_instance_ctrl->signals.inner_control_period));

    if (angle_el_temp >= (MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF))
    {
        angle_el_temp = angle_el_temp - MOTOR_FUNDLIB_TWOPI;
    }
    else if (angle_el_temp < (-MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF))
    {
        angle_el_temp = angle_el_temp + MOTOR_FUNDLIB_TWOPI;
    }
    else
    {
        /* Do nothing */
    }

    p_instance_ctrl->signals.angle_el = angle_el_temp;

    /* Speed command reference */
    p_instance_ctrl->signals.speed_ref_el_ctrl = p_outer_data->speed_mech_ref_ctrl * p_motor_params->u2_mtr_pp;

    /* LPF for speed */
    p_instance_ctrl->signals.speed_el_lpf = p_instance_ctrl->signals.speed_el;

    if (MOTOR_SENSOR_AFO_MIN_SPEED_REF > fabsf(p_instance_ctrl->signals.speed_ref_el_ctrl))
    {
        rm_motor_af_obs_flux_set(&(p_instance_ctrl->signals.af_obs_ctrl),
                                 p_motor_params,
                                 p_instance_ctrl->signals.angle_el);
    }

    p_instance_ctrl->signals.flag_down_to_ol = MOTOR_FUNDLIB_FLAG_CLEAR;
}                                      /* End of function rm_motor_sensor_afo_with_openloop */

/*******************************************************************************************************************//**
 * @brief Calculate angle and speed by using AFO with HFI.
 *
 * This function manages HFI operation and AFO.
 * It handles process of HFI and AFO, and switch control mode between them.
 *
 * @param[in,out]  p_ctrl           Pointer to the motor sensor control instance.
 * @param[in]  p_input_inner    Pointer to the motor sensor input data structure from inner loop
 * @param[in]  p_input_outer    Pointer to the motor sensor input data structure from outer loop
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_afo_with_hfi (motor_sensor_ctrl_t              * p_ctrl,
                                          motor_sensor_input_inner_t * const p_input_inner,
                                          motor_sensor_input_outer_t * const p_input_outer)
{
    float angle_el_temp = 0.0F;
    float f4_id0_ref    = 0.0F;
    float f4_iq0_ref    = 0.0F;
    float f4_i_ab[2];
    float f4_v_ab[2];
    float f4_sin_el;
    float f4_cos_el;
    motor_sensor_afo_instance_ctrl_t       * p_instance_ctrl   = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t      * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_input_inner;
    motor_shared_outer_to_position_speed_t * p_outer_data      =
        (motor_shared_outer_to_position_speed_t *) p_input_outer;

    motor_parameter_ramp_t * p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

    motor_sensor_afo_extended_cfg_t * p_extended_cfg =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    /* Set Id/Iq reference */
    f4_id0_ref = rm_motor_sensor_afo_hfi_set_id_ref(p_instance_ctrl);
    f4_iq0_ref = rm_motor_sensor_afo_hfi_set_iq_ref(p_instance_ctrl);

    if (MOTOR_HFI_ESTMODE_IQ_CONST == p_instance_ctrl->signals.state_estmode)
    {
        f4_iq0_ref = copysignf(f4_iq0_ref, p_outer_data->speed_mech_ref_ctrl);
    }

    /* Apply to internal id/iq ref buffer */
    p_instance_ctrl->signals.to_inner.i_d_ref_ow = f4_id0_ref;
    p_instance_ctrl->signals.to_inner.i_q_ref_ow = f4_iq0_ref;

    /* Select control mode for outer loop */
    rm_motor_sensor_afo_hfi_set_outer_mode(p_instance_ctrl);

    switch (p_instance_ctrl->signals.state_estmode)
    {
        case MOTOR_HFI_ESTMODE_IPD:
        {
            /* Set voltage reference for IPD */
            rm_motor_ipd_run(&(p_instance_ctrl->signals.ipd_ctrl),
                             &(p_extended_cfg->ipd_cfg),
                             p_instance_ctrl->p_from_inner->i_u,
                             p_instance_ctrl->p_from_inner->i_v,
                             p_instance_ctrl->p_from_inner->i_w);
            p_instance_ctrl->signals.to_inner.v_u_ref_ow = p_instance_ctrl->signals.ipd_ctrl.f4_vu_ref;
            p_instance_ctrl->signals.to_inner.v_v_ref_ow = p_instance_ctrl->signals.ipd_ctrl.f4_vv_ref;
            p_instance_ctrl->signals.to_inner.v_w_ref_ow = p_instance_ctrl->signals.ipd_ctrl.f4_vw_ref;

            if (MOTOR_IPD_STATE_END == p_instance_ctrl->signals.ipd_ctrl.u1_ipd_inj_status)
            {
                /* Estimate angle by IPD */
                rm_motor_ipd_est_angle(&(p_instance_ctrl->signals.ipd_ctrl));
                p_instance_ctrl->signals.angle_el = p_instance_ctrl->signals.ipd_ctrl.f4_ipd_angle_rad;
            }
            else
            {
                /*Do Nothing*/
            }

            /* Set speed to zero for IPD mode */
            p_instance_ctrl->signals.speed_el = 0.0F;
            break;
        }

        case MOTOR_HFI_ESTMODE_IQ_CONST:
        {
            /* Set speed from open loop control */
            p_instance_ctrl->signals.speed_el = p_instance_ctrl->signals.speed_ref_el_ctrl;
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
            break;
        }

        /* HFI process */
        case MOTOR_HFI_ESTMODE_POSEST:
        case MOTOR_HFI_ESTMODE_DRIVE_SLOW:
        {
            /* save current */
            rm_motor_hfi_save_current(&(p_instance_ctrl->signals.hfi_ctrl),
                                      p_from_inner_data->i_d,
                                      p_from_inner_data->i_q);

            /* pulse injection */
            rm_motor_hfi_vd_pulse_injection(&(p_instance_ctrl->signals.hfi_ctrl));

            /* averaged current for removing ripple */
            p_from_inner_data->i_d = p_instance_ctrl->signals.hfi_ctrl.f4_id_ad_ave;
            p_from_inner_data->i_q = p_instance_ctrl->signals.hfi_ctrl.f4_iq_ad_ave;

            /* calculated delta theta */
            rm_motor_hfi_calc_dtheta(&(p_instance_ctrl->signals.hfi_ctrl),
                                     p_motor_params->f4_mtr_ld,
                                     p_motor_params->f4_mtr_lq);

            /* apply pll */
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
            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_MID:
        case MOTOR_HFI_ESTMODE_DRIVE_MID_M:
        {
            /* save current */
            rm_motor_hfi_save_current(&(p_instance_ctrl->signals.hfi_ctrl),
                                      p_from_inner_data->i_d,
                                      p_from_inner_data->i_q);

            /* pulse injection */
            rm_motor_hfi_vd_pulse_injection(&(p_instance_ctrl->signals.hfi_ctrl));

            /* averaged current for removing ripple */
            p_from_inner_data->i_d = p_instance_ctrl->signals.hfi_ctrl.f4_id_ad_ave;
            p_from_inner_data->i_q = p_instance_ctrl->signals.hfi_ctrl.f4_iq_ad_ave;

            /* state change counter */
            p_instance_ctrl->signals.hfi_ctrl.u1_cur_chg_cnt++;
            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    if ((MOTOR_HFI_ESTMODE_IQ_CONST == p_instance_ctrl->signals.state_estmode) ||
        (MOTOR_HFI_ESTMODE_DRIVE_SLOW == p_instance_ctrl->signals.state_estmode) ||
        (MOTOR_HFI_ESTMODE_DRIVE_MID == p_instance_ctrl->signals.state_estmode) ||
        (MOTOR_HFI_ESTMODE_DRIVE_MID_M == p_instance_ctrl->signals.state_estmode) ||
        (MOTOR_HFI_ESTMODE_DRIVE_HIGH == p_instance_ctrl->signals.state_estmode))
    {
        rm_motor_transform_sincos(p_instance_ctrl->signals.angle_el, &f4_sin_el, &f4_cos_el);

        /* Calculate current and voltage for AB - axis */
        rm_motor_transform_dq_ab(f4_sin_el, f4_cos_el, &p_from_inner_data->i_d, f4_i_ab);
        rm_motor_transform_dq_ab(f4_sin_el, f4_cos_el, &p_from_inner_data->v_d_ref, f4_v_ab);

        /* Set reference speed for af obs */
        p_instance_ctrl->signals.af_obs_ctrl.f4_ref_speed_rad = p_instance_ctrl->signals.speed_ref_el_ctrl;

        /* Estimate angle and speed using adaptive flux observer */
        rm_motor_af_obs_observer(&(p_instance_ctrl->signals.af_obs_ctrl),
                                 p_motor_params,
                                 f4_v_ab[0],
                                 f4_v_ab[1],
                                 f4_i_ab[0],
                                 f4_i_ab[1]);

        if ((MOTOR_HFI_ESTMODE_IQ_CONST != p_instance_ctrl->signals.state_estmode) &&
            (MOTOR_HFI_ESTMODE_DRIVE_SLOW != p_instance_ctrl->signals.state_estmode))
        {
            p_instance_ctrl->signals.speed_el = p_instance_ctrl->signals.af_obs_ctrl.f4_est_speed;

            /* 1/s */
            angle_el_temp  = p_instance_ctrl->signals.af_obs_ctrl.f4_angle_est;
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
    p_instance_ctrl->signals.speed_ref_el_ctrl = p_outer_data->speed_mech_ref_ctrl * p_motor_params->u2_mtr_pp;

    /* LPF for speed */
    p_instance_ctrl->signals.speed_el_lpf = p_instance_ctrl->signals.speed_el;

    if (MOTOR_SENSOR_AFO_MIN_SPEED_REF > fabsf(p_instance_ctrl->signals.speed_ref_el_ctrl))
    {
        rm_motor_af_obs_flux_set(&(p_instance_ctrl->signals.af_obs_ctrl),
                                 p_motor_params,
                                 p_instance_ctrl->signals.angle_el);
    }

    /* Id/Iq status select */
    rm_motor_sensor_afo_hfi_est_status_select(p_instance_ctrl, p_from_inner_data);

    /* setting voltage */
    rm_motor_sensor_afo_hfi_vd_pulse_set(p_instance_ctrl);
}                                      /* End of function rm_motor_sensor_afo_with_hfi */

/*******************************************************************************************************************//**
 * @brief Select estimation status used in AFO with HFI.
 *
 * This function manages the state machine for HFI.
 * It handles estimation mode of HFI and select the magnitude and pulse freq of injected voltage
 * based on estimation mode.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 * @param[in]  p_input_inner    Pointer to the motor sensor input data structure from inner loop
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_afo_hfi_est_status_select (motor_sensor_ctrl_t              * p_ctrl,
                                                       motor_sensor_input_inner_t * const p_input_inner)
{
    uint8_t i;
    motor_sensor_afo_instance_ctrl_t  * p_instance_ctrl   = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_input_inner;
    motor_sensor_afo_extended_cfg_t   * p_extended_cfg    =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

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
            if (MOTOR_MCSENSOR_AFO_FROM_IPD == p_extended_cfg->afo_standstill_mode)
            {
                p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_IPD;
            }
            else
            {
                p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_POSEST;
            }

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

        case MOTOR_HFI_ESTMODE_IPD:
        {
            if (MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.ipd_ctrl.u1_flag_ipd_end)
            {
                p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_IQ_CONST;
                rm_motor_af_obs_flux_set(&(p_instance_ctrl->signals.af_obs_ctrl),
                                         p_motor_params,
                                         p_instance_ctrl->signals.angle_el);
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        case MOTOR_HFI_ESTMODE_IQ_CONST:
        {
            if (fabsf(p_instance_ctrl->signals.speed_el) >
                (p_extended_cfg->hfi_mech_speed_slow_to_high * (float) p_motor_params->u2_mtr_pp))
            {
                p_instance_ctrl->signals.state_estmode          = MOTOR_HFI_ESTMODE_DRIVE_HIGH;
                p_instance_ctrl->signals.af_obs_ctrl.u1_ctrl_on = MOTOR_FUNDLIB_FLAG_SET;
            }
            else
            {
                /* Do nothing */
            }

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
                    rm_motor_sensor_afo_hfi_update_polarity(p_instance_ctrl);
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
                    rm_motor_af_obs_flux_set(&(p_instance_ctrl->signals.af_obs_ctrl),
                                             p_motor_params,
                                             p_instance_ctrl->signals.angle_el);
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
                /* remove pll reset */
                p_instance_ctrl->signals.hfi_ctrl.u2_estmode_state_chg_cnt = 0;
                p_instance_ctrl->signals.state_estmode = MOTOR_HFI_ESTMODE_DRIVE_MID;
            }

            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_MID:
        {
            if (MOTOR_HFI_CHARGECNT_TOHIGH <= p_instance_ctrl->signals.hfi_ctrl.u1_cur_chg_cnt)
            {
                p_instance_ctrl->signals.state_estmode          = MOTOR_HFI_ESTMODE_DRIVE_HIGH;
                p_instance_ctrl->signals.af_obs_ctrl.u1_ctrl_on = MOTOR_FUNDLIB_FLAG_SET;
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
                p_instance_ctrl->signals.state_estmode          = MOTOR_HFI_ESTMODE_DRIVE_SLOW;
                p_instance_ctrl->signals.af_obs_ctrl.u1_ctrl_on = MOTOR_FUNDLIB_FLAG_CLEAR;
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}                                      /* End of function rm_motor_sensor_afo_hfi_est_status_select */

/*******************************************************************************************************************//**
 * @brief Calculate the polarity of detected initial position
 *
 * This function calculate the polarity from PF value, and modify initial position.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_afo_hfi_update_polarity (motor_sensor_ctrl_t * p_ctrl)
{
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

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
}                                      /* End of function rm_motor_sensor_afo_hfi_update_polarity */

/*******************************************************************************************************************//**
 * @brief Updates the d-axis current reference by using the AFO with HFI.
 *
 * This function manages the state machine for the d-axis current reference (Id) in HFI and AFO mode.
 *
 * @param[in]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return     Id reference value.
 **********************************************************************************************************************/
static float rm_motor_sensor_afo_hfi_set_id_ref (motor_sensor_ctrl_t * p_ctrl)
{
    float i_d_ref_buf = 0.0F;

    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

    switch (p_instance_ctrl->signals.state_estmode)
    {
        case MOTOR_HFI_ESTMODE_DRIVE_SLOW:
        case MOTOR_HFI_ESTMODE_DRIVE_MID:
        case MOTOR_HFI_ESTMODE_DRIVE_MID_M:
        case MOTOR_HFI_ESTMODE_DRIVE_HIGH:
        case MOTOR_HFI_ESTMODE_POWEROFF:
        case MOTOR_HFI_ESTMODE_INIT:
        case MOTOR_HFI_ESTMODE_POSEST:
        case MOTOR_HFI_ESTMODE_IPD:
        case MOTOR_HFI_ESTMODE_IQ_CONST:
        default:
        {
            i_d_ref_buf = 0.0F;
            break;
        }
    }

    return i_d_ref_buf;
}                                      /* End of function rm_motor_sensor_afo_hfi_set_id_ref */

/*******************************************************************************************************************//**
 * @brief Updates the q-axis current reference by using the AFO with HFI.
 *
 * This function manages the state machine for the q-axis current reference (Iq) in HFI and AFO mode.
 *
 * @param[in]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return     Iq reference value.
 **********************************************************************************************************************/
static float rm_motor_sensor_afo_hfi_set_iq_ref (motor_sensor_ctrl_t * p_ctrl)
{
    float i_q_ref_buf = 0.0F;

    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

    motor_sensor_afo_extended_cfg_t * p_extended_cfg =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    switch (p_instance_ctrl->signals.state_estmode)
    {
        case MOTOR_HFI_ESTMODE_IQ_CONST:
        {
            i_q_ref_buf = p_extended_cfg->ipd_cfg.f4_iq_ref_const;
            break;
        }

        case MOTOR_HFI_ESTMODE_DRIVE_SLOW:
        case MOTOR_HFI_ESTMODE_DRIVE_MID:
        case MOTOR_HFI_ESTMODE_DRIVE_MID_M:
        case MOTOR_HFI_ESTMODE_DRIVE_HIGH:
        case MOTOR_HFI_ESTMODE_POWEROFF:
        case MOTOR_HFI_ESTMODE_INIT:
        case MOTOR_HFI_ESTMODE_POSEST:
        case MOTOR_HFI_ESTMODE_IPD:
        default:
        {
            i_q_ref_buf = 0.0F;
            break;
        }
    }

    return i_q_ref_buf;
}                                      /* End of function rm_motor_sensor_afo_hfi_set_iq_ref */

/*******************************************************************************************************************//**
 * @brief Updates the control status of outer mode used in AFO with HFI.
 *
 * This function manages the state machine for the outer mode in HFI mode.
 * It handles PI control or HFI control for outer module.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_afo_hfi_set_outer_mode (motor_sensor_ctrl_t * p_ctrl)
{
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

    switch (p_instance_ctrl->signals.state_estmode)
    {
        case MOTOR_HFI_ESTMODE_POWEROFF:
        case MOTOR_HFI_ESTMODE_INIT:
        {
            p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_ID_UP_REF;
            break;
        }

        case MOTOR_HFI_ESTMODE_IPD:
        {
            p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_VUVW_REF;
            break;
        }

        case MOTOR_HFI_ESTMODE_IQ_CONST:
        {
            p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_IDIQ_REF;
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
}                                      /* End of function rm_motor_sensor_afo_hfi_set_outer_mode */

/*******************************************************************************************************************//**
 * @brief set injected voltage for additional reference dq-axis voltage.
 *
 * This function manages the additional reference voltage in dq-axis depending on estimation mode of HFI.
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return None
 **********************************************************************************************************************/
static void rm_motor_sensor_afo_hfi_vd_pulse_set (motor_sensor_ctrl_t * p_ctrl)
{
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;

    switch (p_instance_ctrl->signals.state_estmode)
    {
        case MOTOR_HFI_ESTMODE_POWEROFF:
        case MOTOR_HFI_ESTMODE_INIT:
        case MOTOR_HFI_ESTMODE_IPD:
        case MOTOR_HFI_ESTMODE_IQ_CONST:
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
}                                      /* End of function rm_motor_sensor_afo_hfi_vd_pulse_set */

/*******************************************************************************************************************//**
 * @brief Calculates compensation speed for damping in open-loop using AFO
 *
 * This function computes compensation speed for damping vibration occurred in open-loop mode.
 * The compensation speed is calculated from the angle which is provided by AFO
 *
 * @param[in,out]  p_ctrl   Pointer to the motor sensor control instance.
 *
 * @return     Compensation speed.
 **********************************************************************************************************************/
static float rm_motor_sensor_afo_ol_damp_ctrl (motor_sensor_ctrl_t * p_ctrl)
{
    motor_sensor_afo_instance_ctrl_t * p_instance_ctrl = (motor_sensor_afo_instance_ctrl_t *) p_ctrl;
    motor_sensor_afo_extended_cfg_t  * p_extended_cfg  =
        (motor_sensor_afo_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    motor_parameter_ramp_t * p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

    float f4_angle_diff = p_instance_ctrl->signals.angle_el -
                          p_instance_ctrl->signals.af_obs_ctrl.f4_angle_est;
    float f4_temp_damp_comp_gain = 0.0F;
    float f4_speed_ref           = p_instance_ctrl->signals.speed_ref_el_ctrl;
    float f4_zeta                = p_extended_cfg->d_param.ol_damping_zeta;
    float f4_i_ol                = p_extended_cfg->ol_param.f4_ol_id_ref;
    float f4_temp_g              = MOTOR_FUNDLIB_MULTIPLE_2 * (p_motor_params->u2_mtr_pp * f4_zeta);
    float f4_temp_damp_comp_speed;
    float f4_temp1;

    if (f4_angle_diff < -MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF)
    {
        f4_angle_diff = f4_angle_diff + MOTOR_FUNDLIB_TWOPI;
    }
    else if (f4_angle_diff > MOTOR_FUNDLIB_TWOPI * MOTOR_FUNDLIB_MULTIPLE_HALF)
    {
        f4_angle_diff = f4_angle_diff - MOTOR_FUNDLIB_TWOPI;
    }
    else
    {
        /* Do nothing */
    }

    f4_temp_g *= sqrtf(p_motor_params->f4_mtr_m * f4_i_ol / p_motor_params->f4_mtr_j);
    p_instance_ctrl->signals.openloop_ctrl.f_damp_comp_gain = f4_temp_g;

    if (fabsf(f4_speed_ref) > 0.0F)
    {
        f4_temp_damp_comp_gain = p_instance_ctrl->signals.openloop_ctrl.f_damp_comp_gain;
    }
    else
    {
        f4_temp_damp_comp_gain = 0.0F;
    }

    f4_temp_damp_comp_speed = f4_angle_diff * f4_temp_damp_comp_gain;

    f4_temp1 = f4_speed_ref * p_instance_ctrl->signals.openloop_ctrl.f_fb_speed_limit_rate;
    f4_temp1 = fabsf(f4_temp1);

    f4_temp1 = rm_motor_fundlib_limitfabs(f4_temp_damp_comp_speed, f4_temp1);

    return f4_temp1;
}                                      /* End of function rm_motor_sensor_afo_ol_damp_ctrl */
