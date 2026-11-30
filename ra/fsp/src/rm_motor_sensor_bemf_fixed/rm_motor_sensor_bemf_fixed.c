/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <bsp_api.h>
#include "rm_motor_sensor_bemf_fixed_cfg.h"
#include "rm_motor_sensor_bemf_fixed.h"
#include "rm_motor_sensor_bemf_pu_bind.h"
#include "rm_motor_mc_lib.h"
#include "rm_motor_sensor_api.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_pu_scale.h"
#include "rm_motor_fundlib.h"
#include "RM_DSP_RA2_GCC_32BIT_func.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define MOTOR_SENSOR_BEMF_FIXED_OPEN    (0X424D4658UL) /* "BMFX" */

#ifndef MOTOR_SENSOR_BEMF_ERROR_RETURN

 #define MOTOR_SENSOR_BEMF_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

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

#if MOTOR_SENSOR_BEMF_FIXED_SENSOR_OL_DBG_MODE_ENABLE
 #if defined(__GNUC__)
  #define MOTOR_SENSOR_BEMF_NOINLINE             __attribute__((noinline))
 #else
  #define MOTOR_SENSOR_BEMF_NOINLINE
 #endif
#endif

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static ccal_num_t rm_motor_sensor_bemf_set_id_ref(motor_sensor_ctrl_t * p_ctrl);
static ccal_num_t rm_motor_sensor_bemf_set_iq_ref(motor_sensor_ctrl_t * p_ctrl);

#if MOTOR_SENSOR_BEMF_FIXED_SENSOR_OL_DBG_MODE_ENABLE
static MOTOR_SENSOR_BEMF_NOINLINE void rm_motor_sensor_ol_dbg_mode(motor_sensor_ctrl_t        * p_ctrl,
                                                                   motor_sensor_input_inner_t * p_inner);

#endif

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
static const ccal_num_t g_bemf_min_e_floor      = MTR_BEMF_MIN_E_FLOOR;
static const ccal_num_t g_bemf_linear_limit     = MTR_BEMF_LINEAR_LIMIT;
static const ccal_num_t g_angle_cubic_one_third = MTR_ANGLE_CUBIC_ONE_THIRD;
static const ccal_num_t g_angle_twopi_limit     = MOTOR_FUNDLIB_TWOPI_LIM;

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_sensor_api_t g_motor_sensor_on_motor_sensor_bemf_fixed =
{
    .open             = RM_MOTOR_SENSOR_BEMF_FIXED_Open,
    .close            = RM_MOTOR_SENSOR_BEMF_FIXED_Close,
    .reset            = RM_MOTOR_SENSOR_BEMF_FIXED_Reset,
    .parameterUpdate  = RM_MOTOR_SENSOR_BEMF_FIXED_ParameterUpdate,
    .angleSpeedInit   = RM_MOTOR_SENSOR_BEMF_FIXED_AngleSpeedInit,
    .angleSpeedCalc   = RM_MOTOR_SENSOR_BEMF_FIXED_AngleSpeedCalc,
    .positionSpeedGet = RM_MOTOR_SENSOR_BEMF_FIXED_PositionSpeedGet,
};

/*******************************************************************************************************************//**
 * @addtogroup RM_MOTOR_SENSOR_BEMF_FIXED
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Angle Estimation module. Implements @ref motor_sensor_api_t::open.
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_fixed_example.c RM_MOTOR_SENSOR_BEMF_FIXED_Open
 *
 * @retval FSP_SUCCESS              MTR_ANGL_EST successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 * @retval FSP_ERR_INVALID_ARGUMENT Configuration parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_FIXED_Open (motor_sensor_ctrl_t * const p_ctrl, motor_sensor_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ASSERT(p_cfg != NULL);
    motor_sensor_bemf_fixed_extended_cfg_t * p_extended_cfg =
        (motor_sensor_bemf_fixed_extended_cfg_t *) p_cfg->p_extend;
    FSP_ASSERT(p_extended_cfg != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_FIXED_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->signals.state_id_ref         = MOTOR_OPENLOOP_ID_UP;
    p_instance_ctrl->signals.state_iq_ref         = MOTOR_OPENLOOP_IQ_ZERO_CONST;
    p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_ID_UP_REF;

    p_instance_ctrl->signals.flag_down_to_ol = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_instance_ctrl->signals.angle_el             = CCAL_ZERO;
    p_instance_ctrl->signals.speed_pi_status_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.pll_status_flag      = MOTOR_FUNDLIB_FLAG_SET;
    p_instance_ctrl->signals.flag_id_up_executed  = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_instance_ctrl->signals.ol_adjust_ctrl.pll_engage_status = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->open = MOTOR_SENSOR_BEMF_FIXED_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Angle Estimation module. Implements @ref motor_sensor_api_t::close.
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_fixed_example.c RM_MOTOR_SENSOR_BEMF_FIXED_Close
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_FIXED_Close (motor_sensor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
#endif

    rm_motor_bemf_obs_reset(&(p_instance_ctrl->signals.bemf_obs_ctrl));
    rm_motor_bemf_obs_pll_reset(&(p_instance_ctrl->signals.pll_est_ctrl));
    rm_motor_bemf_obs_reset(&(p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl));
    rm_motor_bemf_obs_pll_reset(&(p_instance_ctrl->signals.ol_adjust_ctrl.pll_est_ctrl));
    p_instance_ctrl->signals.ol_adjust_ctrl.pll_engage_status = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_instance_ctrl->signals.speed_pi_status_flag = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of Angle Estimation module. Implements @ref motor_sensor_api_t::reset
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_fixed_example.c RM_MOTOR_SENSOR_BEMF_FIXED_Reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_FIXED_Reset (motor_sensor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
#endif

    rm_motor_bemf_obs_reset(&(p_instance_ctrl->signals.bemf_obs_ctrl));
    rm_motor_bemf_obs_pll_reset(&(p_instance_ctrl->signals.pll_est_ctrl));
    rm_motor_bemf_obs_reset(&(p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl));
    rm_motor_bemf_obs_pll_reset(&(p_instance_ctrl->signals.ol_adjust_ctrl.pll_est_ctrl));
    p_instance_ctrl->signals.ol_adjust_ctrl.pll_engage_status = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_instance_ctrl->signals.speed_el           = CCAL_ZERO;
    p_instance_ctrl->signals.angle_el           = CCAL_ZERO;
    p_instance_ctrl->signals.e_d                = CCAL_ZERO;
    p_instance_ctrl->signals.speed_el_damp_comp = CCAL_ZERO;

    p_instance_ctrl->signals.angle_err_el         = CCAL_ZERO;
    p_instance_ctrl->signals.speed_pi_status_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_instance_ctrl->signals.pll_status_flag      = MOTOR_FUNDLIB_FLAG_SET;
    p_instance_ctrl->signals.state_id_ref         = MOTOR_OPENLOOP_ID_UP;
    p_instance_ctrl->signals.state_iq_ref         = MOTOR_OPENLOOP_IQ_ZERO_CONST;
    p_instance_ctrl->signals.to_inner.i_d_ref_ow  = CCAL_ZERO;
    p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_ID_UP_REF;

    rm_motor_opl_damp_reset(&(p_instance_ctrl->signals.openloop_ctrl));

    return err;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of Angle&Speed Estimation. Implements @ref motor_sensor_api_t::parameterUpdate
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_fixed_example.c RM_MOTOR_SENSOR_BEMF_FIXED_ParameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data is update.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_FIXED_ParameterUpdate (motor_sensor_ctrl_t * const      p_ctrl,
                                                      motor_sensor_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_cfg != NULL);
#endif
    motor_sensor_bemf_fixed_extended_cfg_t * p_extended_cfg =
        (motor_sensor_bemf_fixed_extended_cfg_t *) p_cfg->p_extend;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_extended_cfg != NULL);
#endif

    if (FSP_SUCCESS == err)
    {
        p_instance_ctrl->p_cfg = p_cfg;

        p_instance_ctrl->signals.pll_est_ctrl.q_pll_kp   = p_extended_cfg->fixed_cfg.u1_q_pll_kp;
        p_instance_ctrl->signals.pll_est_ctrl.q_pll_kidt = p_extended_cfg->fixed_cfg.u1_q_pll_kidt;

        p_instance_ctrl->signals.ol_adjust_ctrl.pll_est_ctrl.q_pll_kp   = p_extended_cfg->fixed_cfg.u1_q_pll_kp;
        p_instance_ctrl->signals.ol_adjust_ctrl.pll_est_ctrl.q_pll_kidt = p_extended_cfg->fixed_cfg.u1_q_pll_kidt;

        p_instance_ctrl->signals.e_mag_floor =
            CCAL_MUL(p_instance_ctrl->p_from_inner->p_motor_params->mtr_m,
                     p_extended_cfg->ol_param.id_up_speed_el,
                     MTR_Q_BEMF_CONST + MTR_Q_AFREQ_ELEC - MTR_Q_VOLTAGE);
        p_instance_ctrl->signals.e_mag_floor = CCAL_ABS(p_instance_ctrl->signals.e_mag_floor);
        if (p_instance_ctrl->signals.e_mag_floor < g_bemf_min_e_floor)
        {
            p_instance_ctrl->signals.e_mag_floor = g_bemf_min_e_floor;
        }

        p_instance_ctrl->signals.inv_e_mag =
            CCAL_DIV(CCAL_1(MTR_Q_BEMF_INV), p_instance_ctrl->signals.e_mag_floor, MTR_Q_VOLTAGE);

        rm_motor_bemf_obs_gain_calc(p_instance_ctrl->p_from_inner->p_motor_params_si,
                                    &(p_instance_ctrl->signals.bemf_obs_ctrl),
                                    p_extended_cfg->e_obs_omega,
                                    p_extended_cfg->e_obs_zeta,
                                    motor_scale_ctrl_time_to_si(&p_instance_ctrl->signals.pu,
                                                                p_instance_ctrl->signals.inner_control_period));

        rm_motor_bemf_obs_pll_gain_calc(&(p_instance_ctrl->signals.pll_est_ctrl),
                                        p_extended_cfg->pll_est_omega,
                                        p_extended_cfg->pll_est_zeta,
                                        motor_scale_ctrl_time_to_si(&p_instance_ctrl->signals.pu,
                                                                    p_instance_ctrl->signals.inner_control_period));

        rm_motor_opl_damp_init(&(p_instance_ctrl->signals.openloop_ctrl),
                               p_extended_cfg->ol_sub_param.fb_speed_limit_rate);
        rm_motor_opl_damp_r_set_gain(&(p_instance_ctrl->signals.openloop_ctrl),
                                     p_instance_ctrl->p_from_inner->p_motor_params_si->u2_mtr_pp,
                                     p_instance_ctrl->p_from_inner->p_motor_params_si->f4_mtr_m,
                                     p_instance_ctrl->p_from_inner->p_motor_params_si->f4_mtr_j,
                                     p_extended_cfg->d_param.ol_damping_zeta,
                                     p_extended_cfg->d_param.ed_hpf_omega,
                                     motor_scale_curr_to_si(&p_instance_ctrl->signals.pu,
                                                            p_extended_cfg->ol_param.ol_id_ref),
                                     motor_scale_speed_mech_to_si(&p_instance_ctrl->signals.pu,
                                                                  p_extended_cfg->ol_param.id_down_speed_mech_rad) *
                                     p_instance_ctrl->p_from_inner->p_motor_params_si->u2_mtr_pp,
                                     motor_scale_raw_time_to_si(p_instance_ctrl->signals.outer_control_period));

        rm_motor_bemf_obs_gain_calc(p_instance_ctrl->p_from_inner->p_motor_params_si,
                                    &(p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl),
                                    p_extended_cfg->e_obs_omega,
                                    p_extended_cfg->e_obs_zeta,
                                    motor_scale_ctrl_time_to_si(&p_instance_ctrl->signals.pu,
                                                                p_instance_ctrl->signals.inner_control_period));

        rm_motor_bemf_obs_pll_gain_calc(&(p_instance_ctrl->signals.ol_adjust_ctrl.pll_est_ctrl),
                                        p_extended_cfg->pll_est_omega,
                                        p_extended_cfg->pll_est_zeta,
                                        motor_scale_ctrl_time_to_si(&p_instance_ctrl->signals.pu,
                                                                    p_instance_ctrl->signals.inner_control_period));
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Sets pointers to angle and speed variables, and configures extra data structures for the BEMF observer.
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_fixed_example.c RM_MOTOR_SENSOR_BEMF_FIXED_AngleSpeedInit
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
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_FIXED_AngleSpeedInit (motor_sensor_ctrl_t * const          p_ctrl,
                                                     float                             ** pp_speed,
                                                     float                             ** pp_angle,
                                                     motor_sensor_data_exchange_t * const p_out_extra_data)
{
    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_out_extra_data != NULL);
    FSP_ASSERT(pp_speed != NULL);
    FSP_ASSERT(pp_angle != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_FIXED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    const motor_shared_sensor_data_exchange_t * p_extra_data =
        (motor_shared_sensor_data_exchange_t *) p_out_extra_data;
    const motor_shared_inner_to_position_speed_t * p_from_inner =
        (const motor_shared_inner_to_position_speed_t *) p_extra_data->p_in_extra_data;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_from_inner != NULL);
#endif

    /* Set float pointers (FSP API contract: float** unchanged  Efsp fields are placeholders only) */
    *pp_speed = &(p_instance_ctrl->speed_el_fsp);
    *pp_angle = &(p_instance_ctrl->angle_el_fsp);

    /* Set the pointers to the extra data to inner loop */
    *(p_extra_data->pp_out_extra_data) = &(p_instance_ctrl->signals.to_inner);

    /* Pass QINT pointers back via the exchange struct (avoids FLOAT boundary in motor_inner_angle_cyclic) */
    if (p_extra_data->pp_speed_el_out != NULL)
    {
        *(p_extra_data->pp_speed_el_out) = &(p_instance_ctrl->signals.speed_el);
        *(p_extra_data->pp_angle_el_out) = &(p_instance_ctrl->signals.angle_el);
    }

    /* Initial configuration from inner */
    p_instance_ctrl->p_from_inner = p_from_inner;

    rm_motor_sensor_bemf_pu_bind(&p_instance_ctrl->signals, &p_from_inner->pu_param, p_from_inner->p_motor_params);

    p_instance_ctrl->signals.outer_control_period = p_from_inner->outer_control_period;
    p_instance_ctrl->signals.inner_control_period = p_from_inner->inner_control_period;

    /* Recalculate parameters */
    RM_MOTOR_SENSOR_BEMF_FIXED_ParameterUpdate(p_ctrl, p_instance_ctrl->p_cfg);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates angle and speed using BEMF observer and open-loop estimator.
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_fixed_example.c RM_MOTOR_SENSOR_BEMF_FIXED_AngleSpeedCalc
 *
 * This function estimates the rotor angle and speed based on motor feedback and control mode.
 * It updates internal references and manages open-loop/PI transitions.
 *
 * @param[in]  p_ctrl      Pointer to motor angle control structure.
 * @param[in]  p_input_inner     Pointer to inner loop input data.
 * @param[in]  p_input_outer     Pointer to outer loop input data.
 *
 * @retval FSP_SUCCESS         Calculation successful.
 * @retval FSP_ERR_ASSERTION   Null pointer or not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_FIXED_AngleSpeedCalc (motor_sensor_ctrl_t * const        p_ctrl,
                                                     motor_sensor_input_inner_t * const p_input_inner,
                                                     motor_sensor_input_outer_t * const p_input_outer)
{
    ccal_num_t e_d;
    ccal_num_t e_q;
    ccal_num_t speed_ref_el;
    fsp_err_t  err = FSP_SUCCESS;
    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl   = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t       * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_input_inner;
    motor_shared_outer_to_position_speed_t  * p_outer_data      =
        (motor_shared_outer_to_position_speed_t *) p_input_outer;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ASSERT(p_input_inner != NULL);
    FSP_ASSERT(p_input_outer != NULL);
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_BEMF_FIXED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_parameter_pu_t * p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl->p_cfg != NULL);
    FSP_ASSERT(p_instance_ctrl->p_cfg->p_extend != NULL);
#endif

    if (FSP_SUCCESS == err)
    {
#if MOTOR_SENSOR_BEMF_FIXED_SENSOR_OL_DBG_MODE_ENABLE
        if (p_instance_ctrl->signals.ol_adjust_ctrl.activate_ol_adjust_mode == MOTOR_FUNDLIB_FLAG_SET)
        {
            rm_motor_sensor_ol_dbg_mode(p_instance_ctrl, p_from_inner_data);
        }
#endif
        motor_sensor_bemf_fixed_extended_cfg_t * p_extended_cfg =
            (motor_sensor_bemf_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

        /* Estimate voltage disturbance */
        rm_motor_bemf_obs_observer(&(p_instance_ctrl->signals.bemf_obs_ctrl),
                                   p_motor_params,
                                   p_from_inner_data->v_d_ref,
                                   p_from_inner_data->v_q_ref,
                                   p_from_inner_data->i_d,
                                   p_from_inner_data->i_q);

        /* Calculate BEMF */
        e_d = rm_motor_bemf_obs_calc_d(&(p_instance_ctrl->signals.bemf_obs_ctrl),
                                       p_motor_params,
                                       p_instance_ctrl->signals.speed_el,
                                       p_from_inner_data->i_q);
        e_q = rm_motor_bemf_obs_calc_q(&(p_instance_ctrl->signals.bemf_obs_ctrl),
                                       p_motor_params,
                                       p_instance_ctrl->signals.speed_el,
                                       p_from_inner_data->i_d);

        p_instance_ctrl->signals.e_d = e_d;
        p_instance_ctrl->signals.e_q = e_q;

        /* Cache mech->elec speed conversion once for this cycle. */
        speed_ref_el = p_outer_data->speed_mech_ref_ctrl;
        p_instance_ctrl->signals.speed_ref_el_ctrl = speed_ref_el;

        ccal_num_t e_q_abs      = CCAL_ABS(e_q);
        ccal_num_t linear_limit = CCAL_MUL(e_q_abs, g_bemf_linear_limit, MTR_Q_VOLTAGE + MTR_Q_ANGLE - MTR_Q_VOLTAGE);

        if ((CCAL_ZERO == p_instance_ctrl->signals.inv_e_mag) || (CCAL_ABS(e_d) > linear_limit))
        {
            p_instance_ctrl->signals.angle_err_el = R_motor_atan2_FIX28(e_q_abs, e_d);
        }
        else
        {
            /* P2': atan(x) ~= x - x^3/3 (x = e_d * inv_e_mag), instead of atan(x) ~= x.
             * Adds 3 muls / 1 sub versus the plain linear term, but stays far cheaper
             * than R_motor_atan2_FIX28 (sdiv x2). See MTR_BEMF_LINEAR_LIMIT comment. */
            ccal_num_t x_lin = CCAL_MUL(e_d,
                                        p_instance_ctrl->signals.inv_e_mag,
                                        MTR_Q_VOLTAGE + MTR_Q_BEMF_INV - MTR_Q_ANGLE);
            ccal_num_t x_sq          = CCAL_MUL(x_lin, x_lin, MTR_Q_ANGLE);
            ccal_num_t x_cube_over_3 =
                CCAL_MUL(CCAL_MUL(x_sq, x_lin, MTR_Q_ANGLE), g_angle_cubic_one_third, MTR_Q_ANGLE);
            p_instance_ctrl->signals.angle_err_el = x_lin - x_cube_over_3;
        }

        if (e_q < CCAL_ZERO)
        {
            p_instance_ctrl->signals.angle_err_el = -p_instance_ctrl->signals.angle_err_el;
        }

        if (MOTOR_FUNDLIB_FLAG_SET == p_outer_data->speed_pi_status_flag)
        {
            /* Angle calculated by BEMF observer */
            if (MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.pll_status_flag)
            {
                p_instance_ctrl->signals.pll_est_ctrl.i_est_speed =
                    speed_ref_el;
                p_instance_ctrl->signals.pll_status_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
            }

            /* Estimate angle and speed */
            rm_motor_bemf_obs_pll(&(p_instance_ctrl->signals.pll_est_ctrl),
                                  p_instance_ctrl->signals.angle_err_el,
                                  &p_instance_ctrl->signals.speed_el);
        }
        else
        {
            /* Angle calculated by Openloop */
            p_instance_ctrl->signals.pll_status_flag = MOTOR_FUNDLIB_FLAG_SET;

            if (MOTOR_MCSENSOR_OPENLOOP_DAMPING_ENABLE == p_extended_cfg->openloop_damping)
            {
                p_instance_ctrl->signals.speed_el = speed_ref_el - p_instance_ctrl->signals.speed_el_damp_comp;
            }
            else
            {
                p_instance_ctrl->signals.speed_el = speed_ref_el;
            }
        }

        /* 1/s  EQINT angle integrator: speed(Q28_PU) ÁEdt(Q31_PU) >> 31 ↁEangle(Q28) */
        {
            ccal_num_t angle_temp = p_instance_ctrl->signals.angle_el;
            angle_temp += CCAL_MUL(p_instance_ctrl->signals.speed_el,
                                   p_instance_ctrl->signals.inner_control_period,
                                   MTR_Q_AFREQ_ELEC + MTR_Q_CTRL_TIME - MTR_Q_ANGLE);

            if (angle_temp >= g_angle_twopi_limit)
            {
                angle_temp -= g_angle_twopi_limit;
            }
            else if (angle_temp < CCAL_ZERO)
            {
                angle_temp += g_angle_twopi_limit;
            }
            else
            {
                /* Do nothing */
            }

            p_instance_ctrl->signals.angle_el = angle_temp;
        }

        /* LPF for phase error */
        p_instance_ctrl->signals.phase_err_rad_lpf = p_instance_ctrl->signals.angle_err_el;

        if (MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT == p_instance_ctrl->signals.state_iq_ref)
        {
            /* Changing to Openloop */
            if (CCAL_ABS(p_instance_ctrl->signals.speed_el) < p_extended_cfg->ol_param.id_up_speed_el)
            {
                p_instance_ctrl->signals.flag_down_to_ol   = MOTOR_FUNDLIB_FLAG_SET;
                p_instance_ctrl->signals.speed_ref_el_ctrl = p_instance_ctrl->signals.speed_el;
            }
        }

        if ((MOTOR_OPENLOOP_ID_ZERO_CONST == p_instance_ctrl->signals.state_id_ref) &&
            (MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT == p_instance_ctrl->signals.state_iq_ref) &&
            (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.flag_down_to_ol))
        {
            p_instance_ctrl->signals.to_inner.i_d_ref_ow  = CCAL_ZERO;
            p_instance_ctrl->signals.to_inner.i_q_ref_ow  = CCAL_ZERO;
            p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_DEFAULT;
        }
        else
        {
            ccal_num_t id0_ref = rm_motor_sensor_bemf_set_id_ref(p_ctrl);
            ccal_num_t iq0_ref = rm_motor_sensor_bemf_set_iq_ref(p_ctrl);

            p_instance_ctrl->signals.to_inner.i_d_ref_ow = id0_ref;
            p_instance_ctrl->signals.to_inner.i_q_ref_ow = iq0_ref;

            if (p_instance_ctrl->signals.state_id_ref == MOTOR_OPENLOOP_ID_UP)
            {
                if (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.flag_id_up_executed)
                {
                    p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_ID_UP_REF;
                    p_instance_ctrl->signals.flag_id_up_executed  = MOTOR_FUNDLIB_FLAG_SET;
                }
            }
            else
            {
                switch (p_instance_ctrl->signals.state_iq_ref)
                {
                    case MOTOR_OPENLOOP_IQ_ZERO_CONST:
                    case MOTOR_OPENLOOP_IQ_AUTO_ADJ:
                    case MOTOR_OPENLOOP_IQ_DOWN:
                    {
                        p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_IDIQ_REF;
                        break;
                    }

                    case MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT:
                    {
                        p_instance_ctrl->signals.to_inner.mode_sensor = MOTOR_CTRLMODE_DEFAULT;
                        break;
                    }
                }
            }
        }

        p_instance_ctrl->signals.flag_down_to_ol = MOTOR_FUNDLIB_FLAG_CLEAR;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Retrieves the rotor position and speed in mechanical [rad] and [rad/s].
 *
 * Example:
 * @snippet rm_motor_sensor_bemf_fixed_example.c RM_MOTOR_SENSOR_BEMF_FIXED_PositionSpeedGet
 *
 * This function calculates the mechanical speed from the internal electrical speed state,
 * converting it using the motor's pole pair count. The position output is currently not implemented.
 *
 * @param[in]  p_ctrl   Pointer to the motor sensor control instance.
 * @param[out] p_pos    Pointer to store the calculated mechanical position [rad]. (Currently not implemented.)
 * @param[out] p_speed  Pointer to store the calculated mechanical speed [rad/s].
 *
 * @retval FSP_SUCCESS         Calculation successful.
 * @retval FSP_ERR_ASSERTION   Null pointer or not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_BEMF_FIXED_PositionSpeedGet (motor_sensor_ctrl_t * const p_ctrl,
                                                       float * const               p_pos,
                                                       float * const               p_speed)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_BEMF_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_pos != NULL);
    FSP_ASSERT(p_speed != NULL);
#endif

    /* This outer-loop API is the 1 ms cadence for refreshing the inner-loop BEMF reciprocal cache. */
    ccal_num_t e_magnitude = CCAL_ABS(p_instance_ctrl->signals.e_q);
    if (e_magnitude < p_instance_ctrl->signals.e_mag_floor)
    {
        e_magnitude = p_instance_ctrl->signals.e_mag_floor;
    }

    p_instance_ctrl->signals.inv_e_mag =
        CCAL_DIV(CCAL_1(MTR_Q_BEMF_INV), e_magnitude, MTR_Q_VOLTAGE);

    /* speed_el is electrical PU; the mechanical PU anchor differs by the pole pair count, so the
     * raw value is shared and only the SI restore differs. */
    *p_speed = motor_scale_speed_mech_to_si(&p_instance_ctrl->signals.pu, p_instance_ctrl->signals.speed_el);

    *p_pos = 0.0F;

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_MOTOR_SENSOR_BEMF_FIXED)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Updates the q-axis current reference depending on the open-loop/PI state.
 *
 * This function calculates and updates the Iq reference value based on the current state machine
 * for open-loop and PI mode transitions. It applies limits and handles state transitions.
 *
 * @param[in]  p_ctrl   Pointer to the motor angle control structure.
 * @return     Iq reference value.
 **********************************************************************************************************************/
static ccal_num_t rm_motor_sensor_bemf_set_iq_ref (motor_sensor_ctrl_t * p_ctrl)
{
    ccal_num_t iq_ref_buf = CCAL_ZERO;
    uint8_t    temp_flag  = MOTOR_FUNDLIB_FLAG_CLEAR;

    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;
    motor_sensor_bemf_fixed_extended_cfg_t  * p_extended_cfg  =
        (motor_sensor_bemf_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.flag_down_to_ol)
    {
        p_instance_ctrl->signals.state_iq_ref = MOTOR_OPENLOOP_IQ_DOWN;

        /* +8 folds MOTOR_FUNDLIB_DIV_8BIT (1/256) into the multiply's right-shift */
        p_instance_ctrl->signals.ol_iq_down_step =
            CCAL_MUL(p_extended_cfg->ol_param.ol_iq_down_step_ratio,
                     p_instance_ctrl->signals.to_inner.i_q_ref_ow,
                     MTR_Q_CURRENT + MTR_Q_CURRENT - MTR_Q_CURRENT + 8);
    }

    switch (p_instance_ctrl->signals.state_iq_ref)
    {
        case MOTOR_OPENLOOP_IQ_ZERO_CONST:
        {
            /* Iq command will always be zero in this state */
            iq_ref_buf = CCAL_ZERO;

            if (MOTOR_MCSENSOR_OPENLOOP_DAMPING_ENABLE == p_extended_cfg->openloop_damping)
            {
                /* Open loop damping control*/
                p_instance_ctrl->signals.speed_el_damp_comp =
                    rm_motor_opl_damp_ctrl(&(p_instance_ctrl->signals.openloop_ctrl),
                                           p_instance_ctrl->signals.e_d,
                                           p_instance_ctrl->signals.speed_ref_el_ctrl);
            }

            if (CCAL_ABS(p_instance_ctrl->signals.speed_ref_el_ctrl) >= p_extended_cfg->ol_param.id_down_speed_el)
            {
                /* State transient to next state */
                if (MOTOR_MCSENSOR_LESS_SWITCH_ENABLE == p_extended_cfg->less_switch)
                {
                    p_instance_ctrl->signals.state_iq_ref       = MOTOR_OPENLOOP_IQ_AUTO_ADJ;
                    p_instance_ctrl->signals.opl_torque_current =
                        rm_motor_opl2less_torque_current_calc(p_instance_ctrl->p_from_inner->p_motor_params,
                                                              p_extended_cfg->ol_param.opl2less_sw_time,
                                                              p_extended_cfg->ol_param.ol_id_ref,
                                                              p_instance_ctrl->signals.phase_err_rad_lpf);
                }
                else
                {
                    p_instance_ctrl->signals.state_iq_ref = MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT;
                }

                /* Openloop Damping is active */
                if (MOTOR_FUNDLIB_FLAG_SET == p_extended_cfg->openloop_damping)
                {
                    /* Open-loop damping control reset */
                    rm_motor_opl_damp_reset(&(p_instance_ctrl->signals.openloop_ctrl));
                    p_instance_ctrl->signals.speed_el_damp_comp = CCAL_ZERO;
                }
            }

            break;
        }

        case MOTOR_OPENLOOP_IQ_AUTO_ADJ:
        {
            /* Iq auto adjustment (id_ref_ow consumed natively, no float round-trip) */
            iq_ref_buf = rm_motor_opl2less_iq_calc(p_instance_ctrl->signals.e_d,
                                                   p_instance_ctrl->signals.e_q,
                                                   p_instance_ctrl->signals.to_inner.i_d_ref_ow,
                                                   p_instance_ctrl->signals.opl_torque_current,
                                                   p_instance_ctrl->signals.angle_err_el);

            /* Limit Iq reference */
            iq_ref_buf = rm_motor_fundlib_limitfabs(iq_ref_buf,
                                                    p_instance_ctrl->p_from_inner->p_motor_params->mtr_nominal_current);

            if (CCAL_ZERO <= p_instance_ctrl->signals.speed_el)
            {
                temp_flag =
                    (p_instance_ctrl->signals.angle_err_el <=
                     p_extended_cfg->ol_param.switch_phase_err_rad);
            }
            else if (CCAL_ZERO > p_instance_ctrl->signals.speed_el)
            {
                temp_flag =
                    (p_instance_ctrl->signals.angle_err_el >=
                     -p_extended_cfg->ol_param.switch_phase_err_rad);
            }
            else
            {
                /* Do nothing */
            }

            if (MOTOR_FUNDLIB_FLAG_SET == temp_flag)
            {
                p_instance_ctrl->signals.state_iq_ref = MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT;

                /* Preset for suppress speed hunting */
                p_instance_ctrl->signals.speed_ref_el_ctrl = p_instance_ctrl->signals.speed_el;
            }

            break;
        }

        case MOTOR_OPENLOOP_IQ_SPEED_PI_OUTPUT:
        {
            /* Nothing to do */
            break;
        }

        case MOTOR_OPENLOOP_IQ_DOWN:
        {
            ccal_num_t check_sign;

            iq_ref_buf = p_instance_ctrl->signals.to_inner.i_q_ref_ow - p_instance_ctrl->signals.ol_iq_down_step;
            check_sign = CCAL_MUL(p_instance_ctrl->signals.ol_iq_down_step,
                                  iq_ref_buf,
                                  MTR_Q_CURRENT + MTR_Q_CURRENT - MTR_Q_CURRENT); /* Check sign */
            if (check_sign <= CCAL_ZERO)
            {
                iq_ref_buf = CCAL_ZERO;
                p_instance_ctrl->signals.state_iq_ref = MOTOR_OPENLOOP_IQ_ZERO_CONST;
            }

            break;
        }

        default:
        {
            /* Do noting */
            break;
        }
    }

    /* Return iq reference */
    return iq_ref_buf;
}                                      /* End of function rm_motor_speed_set_iq_ref */

/*******************************************************************************************************************//**
 * @brief Updates the d-axis current reference during open-loop operation.
 *
 * This function manages the state machine for the d-axis current reference (Id) in open-loop mode.
 * It handles ramp-up, constant, ramp-down, and zero/flux-weakening states, adjusting the Id reference
 * value according to the cmurrent state, step sizes, and thresholds configured in the extended parameters.
 * State transitions occur based on speed and Id reference limits.
 *
 * @param[in]  p_ctrl   Pointer to the motor sensor control instance.
 * @return     ccal_num_t    Updated Id reference value in QINT PU.
 **********************************************************************************************************************/
static ccal_num_t rm_motor_sensor_bemf_set_id_ref (motor_sensor_ctrl_t * p_ctrl)
{
    ccal_num_t id_ref_buf = CCAL_ZERO;

    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;
    motor_sensor_bemf_fixed_extended_cfg_t  * p_extended_cfg  =
        (motor_sensor_bemf_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if (MOTOR_FUNDLIB_FLAG_SET == p_instance_ctrl->signals.flag_down_to_ol)
    {
        p_instance_ctrl->signals.state_id_ref = MOTOR_OPENLOOP_ID_UP;
    }

    switch (p_instance_ctrl->signals.state_id_ref)
    {
        case MOTOR_OPENLOOP_ID_UP:
        {
            id_ref_buf = p_instance_ctrl->signals.to_inner.i_d_ref_ow + p_extended_cfg->ol_param.ol_id_up_step;
            if (id_ref_buf >= p_extended_cfg->ol_param.ol_id_ref)
            {
                id_ref_buf = p_extended_cfg->ol_param.ol_id_ref;
                p_instance_ctrl->signals.state_id_ref = MOTOR_OPENLOOP_ID_CONST;
            }

            break;
        }

        case MOTOR_OPENLOOP_ID_CONST:
        {
            id_ref_buf = p_instance_ctrl->signals.to_inner.i_d_ref_ow;

            if (CCAL_ABS(p_instance_ctrl->signals.speed_ref_el_ctrl) >= p_extended_cfg->ol_param.id_down_speed_el)
            {
                p_instance_ctrl->signals.state_id_ref = MOTOR_OPENLOOP_ID_DOWN;
            }

            break;
        }

        case MOTOR_OPENLOOP_ID_DOWN:
        {
            id_ref_buf = p_instance_ctrl->signals.to_inner.i_d_ref_ow - p_extended_cfg->ol_param.ol_id_down_step;
            if (CCAL_ZERO >= id_ref_buf)
            {
                id_ref_buf = CCAL_ZERO;
                p_instance_ctrl->signals.state_id_ref = MOTOR_OPENLOOP_ID_ZERO_CONST;
            }

            break;
        }

        case MOTOR_OPENLOOP_ID_ZERO_CONST:
        case MOTOR_OPENLOOP_ID_FLUXWKN:
        {
            id_ref_buf = CCAL_ZERO;

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    /* Return id reference */
    return id_ref_buf;
}                                      /* End of function rm_motor_mcsensor_set_id_ref */

#if MOTOR_SENSOR_BEMF_FIXED_SENSOR_OL_DBG_MODE_ENABLE

/*******************************************************************************************************************//**
 * @brief Executes the Back-EMF Observer and PLL in open loop mode for tuning and debug purposes.
 *
 * This function is intended for use during the tuning and debugging of open loop motor control. It transforms
 * measured currents and voltages from the dq-frame to the abc-frame using the forced angle, then back to the dq-frame
 * using the PLL-estimated angle. It then runs the back-EMF observer and PLL estimators using these transformed variables.
 * The PLL engages when the absolute electrical speed reaches ol_param.id_up_speed_el and remains engaged until reset.
 * Speed comparisons, phase error calculation, and angle integration use fixed-point values without SI conversion.
 * Before engagement, the PLL and observer state variables track the forced-angle control state.
 *
 * @param[in]  p_ctrl   Pointer to the instance control structure.
 * @param[in]  p_inner  Pointer to the structure holding inner control loop data.
 *
 * @retval     None
 **********************************************************************************************************************/
static MOTOR_SENSOR_BEMF_NOINLINE void rm_motor_sensor_ol_dbg_mode (motor_sensor_ctrl_t        * p_ctrl,
                                                                    motor_sensor_input_inner_t * p_inner)
{
    motor_sensor_bemf_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_sensor_bemf_fixed_instance_ctrl_t *) p_ctrl;
    motor_shared_inner_to_outer_foc_t            * p_from_inner_data = (motor_shared_inner_to_outer_foc_t *) p_inner;
    motor_sensor_bemf_fixed_extended_cfg_t const * p_extended_cfg    =
        (motor_sensor_bemf_fixed_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend;
    motor_parameter_pu_t * p_motor_params = p_instance_ctrl->p_from_inner->p_motor_params;

    ccal_num_t uvw[3];
    ccal_num_t idq_force[2];
    ccal_num_t idq_pll[2];
    ccal_num_t vdq_force[2];
    ccal_num_t vdq_pll[2];
    ccal_num_t speed_el_pll;
    ccal_num_t angle_err_el;
    ccal_num_t angle_el_pll;
    ccal_num_t e_d;
    ccal_num_t e_q;
    ccal_num_t sin_force = CCAL_ZERO;
    ccal_num_t cos_force = CCAL_ZERO;
    ccal_num_t sin_pll   = CCAL_ZERO;
    ccal_num_t cos_pll   = CCAL_ZERO;

    /* Go back to abc and recalculate the dq with the PLL angle (only if speed is higher than the PLL start threshold) */

    if ((CCAL_ABS(p_instance_ctrl->signals.speed_el) >= p_extended_cfg->ol_param.id_up_speed_el) ||
        (p_instance_ctrl->signals.ol_adjust_ctrl.pll_engage_status == MOTOR_FUNDLIB_FLAG_SET))
    {
        if (p_instance_ctrl->signals.ol_adjust_ctrl.pll_engage_status == MOTOR_FUNDLIB_FLAG_CLEAR)
        {
            p_instance_ctrl->signals.ol_adjust_ctrl.pll_engage_status = MOTOR_FUNDLIB_FLAG_SET;
        }

        /* Pre-compute sin/cos for force angle (used twice for dq->uvw) */
        rm_motor_transform_sincos(p_instance_ctrl->signals.angle_el, &sin_force, &cos_force);

        /* Pre-compute sin/cos for PLL angle (used twice for uvw->dq) */
        angle_el_pll = p_instance_ctrl->signals.ol_adjust_ctrl.angle_el_pll;
        rm_motor_transform_sincos(angle_el_pll, &sin_pll, &cos_pll);

        idq_force[0] = p_from_inner_data->i_d;
        idq_force[1] = p_from_inner_data->i_q;
        vdq_force[0] = p_from_inner_data->v_d_ref;
        vdq_force[1] = p_from_inner_data->v_q_ref;
        speed_el_pll = p_instance_ctrl->signals.ol_adjust_ctrl.speed_el_pll;

        /* Apply inverse Park Clarke with the force angle - currents */
        rm_motor_transform_dq_uvw_abs_trigo(sin_force, cos_force, idq_force, uvw);

        /* Apply Clarke Park with the PLL angle */
        rm_motor_transform_uvw_dq_abs_trigo(sin_pll, cos_pll, uvw, idq_pll);

        /* Apply inverse Park Clarke with the force angle - voltages */
        rm_motor_transform_dq_uvw_abs_trigo(sin_force, cos_force, vdq_force, uvw);

        /* Apply Clarke Park with the PLL angle */
        rm_motor_transform_uvw_dq_abs_trigo(sin_pll, cos_pll, uvw, vdq_pll);

        /* Execute Observer and PLL */

        /* Estimate voltage disturbance */
        rm_motor_bemf_obs_observer(&(p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl),
                                   p_motor_params,
                                   vdq_pll[0],
                                   vdq_pll[1],
                                   idq_pll[0],
                                   idq_pll[1]);

        /* Calculate BEMF */
        e_d = rm_motor_bemf_obs_calc_d(&(p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl),
                                       p_motor_params,
                                       speed_el_pll,
                                       idq_pll[1]);
        e_q = rm_motor_bemf_obs_calc_q(&(p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl),
                                       p_motor_params,
                                       speed_el_pll,
                                       idq_pll[0]);

        /* Calculate phase error in QINT for the debug PLL. */
        angle_err_el = R_motor_atan2_FIX28(CCAL_ABS(e_q), e_d);
        if (e_q < CCAL_ZERO)
        {
            angle_err_el = -angle_err_el;
        }

        rm_motor_bemf_obs_pll(&(p_instance_ctrl->signals.ol_adjust_ctrl.pll_est_ctrl), angle_err_el, &speed_el_pll);
        p_instance_ctrl->signals.ol_adjust_ctrl.speed_el_pll = speed_el_pll;

        angle_el_pll += CCAL_MUL(speed_el_pll,
                                 p_instance_ctrl->signals.inner_control_period,
                                 MTR_Q_AFREQ_ELEC + MTR_Q_CTRL_TIME - MTR_Q_ANGLE);

        if (angle_el_pll >= g_angle_twopi_limit)
        {
            angle_el_pll -= g_angle_twopi_limit;
        }
        else if (angle_el_pll < CCAL_ZERO)
        {
            angle_el_pll += g_angle_twopi_limit;
        }
        else
        {
            /* Do nothing */
        }

        p_instance_ctrl->signals.ol_adjust_ctrl.angle_el_pll = angle_el_pll;
    }
    else
    {
        /* Keep resetting PLL quantities and BEMF observer */
        p_instance_ctrl->signals.ol_adjust_ctrl.pll_est_ctrl.i_est_speed =
            p_instance_ctrl->signals.speed_el;
        p_instance_ctrl->signals.ol_adjust_ctrl.speed_el_pll = p_instance_ctrl->signals.speed_el;
        p_instance_ctrl->signals.ol_adjust_ctrl.angle_el_pll = p_instance_ctrl->signals.angle_el;

        p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl.st_d_axis.d_est_pre =
            p_instance_ctrl->signals.bemf_obs_ctrl.st_d_axis.d_est_pre;
        p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl.st_d_axis.i_est_pre =
            p_instance_ctrl->signals.bemf_obs_ctrl.st_d_axis.i_est_pre;
        p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl.st_d_axis.i_pre =
            p_instance_ctrl->signals.bemf_obs_ctrl.st_d_axis.i_pre;

        p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl.st_q_axis.d_est_pre =
            p_instance_ctrl->signals.bemf_obs_ctrl.st_q_axis.d_est_pre;
        p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl.st_q_axis.i_est_pre =
            p_instance_ctrl->signals.bemf_obs_ctrl.st_q_axis.i_est_pre;
        p_instance_ctrl->signals.ol_adjust_ctrl.bemf_obs_ctrl.st_q_axis.i_pre =
            p_instance_ctrl->signals.bemf_obs_ctrl.st_q_axis.i_pre;
    }
}

#endif
