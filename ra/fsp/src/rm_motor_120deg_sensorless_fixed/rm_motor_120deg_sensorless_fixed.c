/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include "rm_motor_mc_lib.h"
#include "rm_motor_120deg_sensorless_fixed.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_120DEG_SENSORLESS_OPEN                   (('1' << 24U) | ('2' << 16U) | ('S' << 8U) | ('L' << 0U))

#define     MOTOR_120DEG_SENSORLESS_HZ_TRANS               (1000U) /* x1000 */

/* value of hall signal (CW) */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CW_V_U         (5)     /* V phase to U phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_U         (4)     /* W phase to U phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_V         (6)     /* W phase to V phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CW_U_V         (2)     /* U phase to V phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CW_U_W         (3)     /* U phase to W phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CW_V_W         (1)     /* V phase to W phase */
/* value of hall signal (CCW) */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CCW_V_U        (2)     /* V phase to U phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CCW_V_W        (6)     /* V phase to W phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_W        (4)     /* U phase to W phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_V        (5)     /* U phase to V phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_V        (1)     /* W phase to V phase */
#define     MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_U        (3)     /* W phase to U phase */

#define     MOTOR_120DEG_SENSORLESS_PATTERN_ERROR          (0)
#define     MOTOR_120DEG_SENSORLESS_PATTERN_FIRST          (1)
#define     MOTOR_120DEG_SENSORLESS_PATTERN_MAX            (7)

#define     MOTOR_120DEG_SENSORLESS_VOLTAGE_AVERAGE        (3)
#define     MOTOR_120DEG_SENSORLESS_TIMES                  (6U)
#define     MOTOR_120DEG_SENSORLESS_SEC_PER_MIN            (60U)
#define     MOTOR_120DEG_SENSORLESS_OPENED_HAL_DRIVER      (1U << 0U)
#define     MOTOR_120DEG_SENSORLESS_OPENED_TIMER_CYCLIC    (1U << 1U)
#define     MOTOR_120DEG_SENSORLESS_OPENED_TIMER_SPEED     (1U << 2U)

#define     MOTOR_120DEG_SENSORLESS_0                      (0)
#define     MOTOR_120DEG_SENSORLESS_Q13                    ((int32_t) (1U << 13))
#define     MOTOR_120DEG_SENSORLESS_Q15                    ((int32_t) (1U << 15))

#ifndef MOTOR_120DEG_SENSORLESS_ERROR_RETURN

 #define    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

void rm_motor_120deg_sensorless_speed_cyclic(timer_callback_args_t * p_args);
void rm_motor_120deg_sensorless_driver_callback(motor_hal_driver_callback_args_t * p_args);

static void rm_motor_120deg_sensorless_reset(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_restart_openloop(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_speed_calc(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_wait_motorstop(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_pattern_set(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                   uint32_t                                        u4_signal);
static void rm_motor_120deg_sensorless_pattern_first60(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                       uint8_t                                         u1_signal);
static void rm_motor_120deg_sensorless_pattern_first60_comp(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                            uint8_t                                         u1_signal);
static void rm_motor_120deg_sensorless_speed_ref_set(motor_120deg_sensorless_fixed_instance_ctrl_t * const p_ctrl);
static void rm_motor_120deg_sensorless_voltage_ref_set(
    motor_120deg_sensorless_fixed_instance_ctrl_t * const p_ctrl);
static int32_t rm_motor_120deg_sensorless_pi_ctrl_q28(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void    rm_motor_120deg_sensorless_check_timeout_error(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                              uint32_t                                        u4_timeout_limit);
static uint16_t rm_motor_120deg_sensorless_error_check(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                       int32_t                                         i_u,
                                                       int32_t                                         i_v,
                                                       int32_t                                         i_w,
                                                       int32_t                                         v_dc,
                                                       int32_t                                         speed_mech);
static uint8_t rm_motor_120deg_sensorless_generate_pattern(int32_t v_u_ad,
                                                           int32_t v_v_ad,
                                                           int32_t v_w_ad,
                                                           int32_t v_n_ad);
static uint8_t rm_motor_120deg_sensorless_detect_floating(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                          int32_t                                         v_u_ad,
                                                          int32_t                                         v_v_ad,
                                                          int32_t                                         v_w_ad,
                                                          int32_t                                         v_n_ad);
static void rm_motor_120deg_sensorless_set_angle_shift(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_check_pattern(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_trajectory_call(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_ol_signal_set(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_shift_angle(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_start_openloop(motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_sensorless_open_rollback(motor_algorithm_cfg_t const * p_cfg,
                                                     motor_120deg_sensorless_fixed_extended_cfg_t const *
                                                     p_extended_cfg,
                                                     uint32_t opened_mask);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
static const uint8_t u1_v_pattern_ol[MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_MAX][
    MOTOR_120DEG_SENSORLESS_PATTERN_MAX
]
    =
    {
/* CW */
    {
        MOTOR_120DEG_SENSORLESS_PATTERN_ERROR,
        MOTOR_120DEG_SENSORLESS_PATTERN_CW_U_W,
        MOTOR_120DEG_SENSORLESS_PATTERN_CW_V_W,
        MOTOR_120DEG_SENSORLESS_PATTERN_CW_V_U,
        MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_U,
        MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_V,
        MOTOR_120DEG_SENSORLESS_PATTERN_CW_U_V,
    },

/* CCW */
    {
        MOTOR_120DEG_SENSORLESS_PATTERN_ERROR,
        MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_V,
        MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_U,
        MOTOR_120DEG_SENSORLESS_PATTERN_CCW_V_U,
        MOTOR_120DEG_SENSORLESS_PATTERN_CCW_V_W,
        MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_W,
        MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_V
    }
    };

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_algorithm_api_t g_motor_algorithm_on_motor_120deg_sensorless =
{
    .open            = RM_MOTOR_120DEG_SENSORLESS_FIXED_Open,
    .close           = RM_MOTOR_120DEG_SENSORLESS_FIXED_Close,
    .reset           = RM_MOTOR_120DEG_SENSORLESS_FIXED_Reset,
    .run             = RM_MOTOR_120DEG_SENSORLESS_FIXED_Run,
    .stop            = RM_MOTOR_120DEG_SENSORLESS_FIXED_Stop,
    .controlModeGet  = RM_MOTOR_120DEG_SENSORLESS_FIXED_ControlModeGet,
    .controlModeSet  = RM_MOTOR_120DEG_SENSORLESS_FIXED_ControlModeSet,
    .statusGet       = RM_MOTOR_120DEG_SENSORLESS_FIXED_StatusGet,
    .parameterUpdate = RM_MOTOR_120DEG_SENSORLESS_FIXED_ParameterUpdate,
    .errorGet        = RM_MOTOR_120DEG_SENSORLESS_FIXED_ErrorGet,
};

/*******************************************************************************************************************//**
 * @addtogroup RM_MOTOR_120DEG_SENSORLESS_FIXED
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the 120-degree sensorless motor module. Implements @ref motor_algorithm_api_t::open.
 *
 * Example:
 * @snippet rm_motor_120deg_sensorless_fixed_example.c RM_MOTOR_120DEG_SENSORLESS_FIXED_Open
 *
 * @param[in]  p_ctrl Pointer to the control block.
 * @param[in]  p_cfg  Pointer to the configuration.
 *
 * @retval FSP_SUCCESS              Motor 120 driver successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_Open (motor_algorithm_ctrl_t * const      p_ctrl,
                                                 motor_algorithm_cfg_t const * const p_cfg)
{
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(MOTOR_120DEG_SENSORLESS_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_cfg->p_extend;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(p_extended_cfg->data.motor_pole_pairs != 0, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(p_extended_cfg->data.free_run_timer_freq != 0U, FSP_ERR_INVALID_ARGUMENT);
#endif

    fsp_err_t                err                         = FSP_SUCCESS;
    uint32_t                 opened_mask                 = 0U;
    timer_instance_t const * p_timer_instance_speed_calc = p_extended_cfg->p_timer_instance_speed_calc;

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->signals.speed_mech_ref = MOTOR_120DEG_SENSORLESS_0;
    p_instance_ctrl->signals.speed_mech     = MOTOR_120DEG_SENSORLESS_0;
    p_instance_ctrl->signals.ref_speed_ctrl = MOTOR_120DEG_SENSORLESS_0;

    p_instance_ctrl->signals.active = MOTOR_120DEG_SENSORLESS_FIXED_STATUS_INACTIVE;

    p_instance_ctrl->signals.ol_pattern_set_calc =
        (int32_t) (MOTOR_120DEG_SENSORLESS_HZ_TRANS * 10U * MOTOR_120DEG_SENSORLESS_HZ_TRANS /
                   p_extended_cfg->data.inner_control_period);

    p_instance_ctrl->speed_calc_base_hz = (int32_t) (p_extended_cfg->data.free_run_timer_freq *
                                                     MOTOR_120DEG_SENSORLESS_HZ_TRANS *
                                                     MOTOR_120DEG_SENSORLESS_HZ_TRANS);

    /* Open motor hal_driver access module */
    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        err = p_cfg->p_motor_hal_driver_instance->p_api->open(p_cfg->p_motor_hal_driver_instance->p_ctrl,
                                                              p_cfg->p_motor_hal_driver_instance->p_cfg);
        if (FSP_SUCCESS == err)
        {
            opened_mask |= MOTOR_120DEG_SENSORLESS_OPENED_HAL_DRIVER;
        }
    }

    /* Open speed cyclic timer module */
    if ((FSP_SUCCESS == err) && (p_cfg->p_timer_instance != NULL))
    {
        err = p_cfg->p_timer_instance->p_api->open(p_cfg->p_timer_instance->p_ctrl, p_cfg->p_timer_instance->p_cfg);
        if (FSP_SUCCESS == err)
        {
            opened_mask |= MOTOR_120DEG_SENSORLESS_OPENED_TIMER_CYCLIC;
            err          = p_cfg->p_timer_instance->p_api->start(p_cfg->p_timer_instance->p_ctrl);
        }
    }

    /* Open speed calculation timer module */
    if ((FSP_SUCCESS == err) && (p_timer_instance_speed_calc != NULL))
    {
        err = p_timer_instance_speed_calc->p_api->open(p_timer_instance_speed_calc->p_ctrl,
                                                       p_timer_instance_speed_calc->p_cfg);
        if (FSP_SUCCESS == err)
        {
            opened_mask |= MOTOR_120DEG_SENSORLESS_OPENED_TIMER_SPEED;
            err          = p_timer_instance_speed_calc->p_api->start(p_timer_instance_speed_calc->p_ctrl);
        }

        if (FSP_SUCCESS == err)
        {
            timer_info_t timer_info;
            err = p_timer_instance_speed_calc->p_api->infoGet(p_timer_instance_speed_calc->p_ctrl, &timer_info);
            if (FSP_SUCCESS == err)
            {
                p_instance_ctrl->timer_direction = timer_info.count_direction;
            }
        }
    }

    if (FSP_SUCCESS != err)
    {
        rm_motor_120deg_sensorless_open_rollback(p_cfg, p_extended_cfg, opened_mask);

        return err;
    }

    /* Mark driver as open */
    p_instance_ctrl->open = MOTOR_120DEG_SENSORLESS_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Closes the 120-degree sensorless motor module. Implements @ref motor_algorithm_api_t::close.
 *
 * Example:
 * @snippet rm_motor_120deg_sensorless_fixed_example.c RM_MOTOR_120DEG_SENSORLESS_FIXED_Close
 *
 * @param[in] p_ctrl Pointer to the control block.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_Close (motor_algorithm_ctrl_t * const p_ctrl)
{
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(MOTOR_120DEG_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_algorithm_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    rm_motor_120deg_sensorless_reset(p_instance_ctrl);

    /* close motor driver access */
    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        p_cfg->p_motor_hal_driver_instance->p_api->close(p_cfg->p_motor_hal_driver_instance->p_ctrl);
    }

    /* close speed cyclic timer module */
    if (p_cfg->p_timer_instance != NULL)
    {
        p_cfg->p_timer_instance->p_api->close(p_cfg->p_timer_instance->p_ctrl);
    }

    /* close speed calculation timer module */
    if (p_extended_cfg->p_timer_instance_speed_calc != NULL)
    {
        p_extended_cfg->p_timer_instance_speed_calc->p_api->close(p_extended_cfg->p_timer_instance_speed_calc->p_ctrl);
    }

    p_instance_ctrl->open = 0U;

    /* Motor Status initialized */
    p_instance_ctrl->motor_status = 0L;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Run motor (Start motor rotation). Implements @ref motor_algorithm_api_t::run.
 *
 * Example:
 * @snippet rm_motor_120deg_sensorless_fixed_example.c RM_MOTOR_120DEG_SENSORLESS_FIXED_Run
 *
 * @param[in] p_ctrl Pointer to the control block.
 *
 * @retval FSP_SUCCESS              Motor rotation started successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_Run (motor_algorithm_ctrl_t * const p_ctrl)
{
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(MOTOR_120DEG_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_algorithm_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;
    fsp_err_t err = FSP_SUCCESS;

    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        err = p_cfg->p_motor_hal_driver_instance->p_api->activate(p_cfg->p_motor_hal_driver_instance->p_ctrl);
        MOTOR_120DEG_SENSORLESS_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    p_instance_ctrl->signals.active = MOTOR_120DEG_SENSORLESS_FIXED_STATUS_ACTIVE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Stop motor (Stop motor rotation). Implements @ref motor_algorithm_api_t::stop.
 *
 * Example:
 * @snippet rm_motor_120deg_sensorless_fixed_example.c RM_MOTOR_120DEG_SENSORLESS_FIXED_Stop
 *
 * @param[in] p_ctrl Pointer to the control block.
 *
 * @retval FSP_SUCCESS              Motor rotation stopped successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_Stop (motor_algorithm_ctrl_t * const p_ctrl)
{
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(MOTOR_120DEG_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_algorithm_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;
    fsp_err_t err = FSP_SUCCESS;

    rm_motor_120deg_sensorless_reset(p_instance_ctrl);

    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        err = p_cfg->p_motor_hal_driver_instance->p_api->deactivate(p_cfg->p_motor_hal_driver_instance->p_ctrl);
        MOTOR_120DEG_SENSORLESS_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    /* Set the flag to wait complete stop */
    p_instance_ctrl->signals.flag_wait_stop = MOTOR_FUNDLIB_FLAG_SET;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of motor sensorless 120 detection module. Implements @ref motor_algorithm_api_t::reset.
 *
 * Example:
 * @snippet rm_motor_120deg_sensorless_fixed_example.c RM_MOTOR_120DEG_SENSORLESS_FIXED_Reset
 *
 * @param[in] p_ctrl Pointer to the control block.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_Reset (motor_algorithm_ctrl_t * const p_ctrl)
{
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(MOTOR_120DEG_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_algorithm_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;
    fsp_err_t err = FSP_SUCCESS;

    rm_motor_120deg_sensorless_reset(p_instance_ctrl);

    /* reset motor driver access */
    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        err = p_cfg->p_motor_hal_driver_instance->p_api->reset(p_cfg->p_motor_hal_driver_instance->p_ctrl);
        MOTOR_120DEG_SENSORLESS_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. This API is specific to this module and is not part of @ref motor_algorithm_api_t.
 *
 * Example:
 * @snippet rm_motor_120deg_sensorless_fixed_example.c RM_MOTOR_120DEG_SENSORLESS_FIXED_WaitStopFlagGet
 *
 * @param[in]  p_ctrl Pointer to the control block.
 * @param[out] p_flag Pointer to the wait-stop flag.
 *
 * @retval FSP_SUCCESS              Wait-stop flag retrieved successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_WaitStopFlagGet (motor_algorithm_ctrl_t * const p_ctrl,
                                                            uint8_t * const                p_flag)
{
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(MOTOR_120DEG_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(p_flag != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_flag = p_instance_ctrl->signals.flag_wait_stop;

    return FSP_SUCCESS;
}

/********************************************************************************************************************//**
 * @brief Gets the motor control mode.
 *
 * @param[in]  p_ctrl         Pointer to the control block.
 * @param[out] p_control_mode Pointer to receive the control mode.
 *
 * @retval FSP_SUCCESS              Successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 ***********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_ControlModeGet (motor_algorithm_ctrl_t * const   p_ctrl,
                                                           motor_algorithm_control_mode_t * p_control_mode)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_control_mode);
    FSP_ERROR_RETURN(p_instance_ctrl->open == MOTOR_120DEG_SENSORLESS_OPEN, FSP_ERR_NOT_OPEN);
#endif

    /* Get control mode from inner instance */
    *p_control_mode = p_instance_ctrl->signals.control_mode;

    return err;
}

/********************************************************************************************************************//**
 * @brief Sets the motor control mode.
 *
 * @param[in] p_ctrl         Pointer to the control block.
 * @param[in] control_mode   Motor control mode to set.
 *
 * @retval FSP_SUCCESS              Successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 ***********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_ControlModeSet (motor_algorithm_ctrl_t * const p_ctrl,
                                                           motor_algorithm_control_mode_t control_mode)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(p_instance_ctrl->open == MOTOR_120DEG_SENSORLESS_OPEN, FSP_ERR_NOT_OPEN);
#endif

    /* Set control mode to inner instance */
    p_instance_ctrl->signals.control_mode = control_mode;

    return err;
}

/********************************************************************************************************************//**
 * @brief Gets the motor status.
 *
 * @param[in]  p_ctrl   Pointer to the control block.
 * @param[out] p_status Pointer to receive the motor status.
 *
 * @retval FSP_SUCCESS              Successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 ***********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_StatusGet (motor_algorithm_ctrl_t * const p_ctrl, uint8_t * const p_status)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ERROR_RETURN(p_instance_ctrl->open == MOTOR_120DEG_SENSORLESS_OPEN, FSP_ERR_NOT_OPEN);
#endif

    *p_status = p_instance_ctrl->motor_status;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of sensorless 120 detection module. Implements @ref motor_algorithm_api_t::parameterUpdate
 *
 * Example:
 * @snippet rm_motor_120deg_sensorless_fixed_example.c RM_MOTOR_120DEG_SENSORLESS_FIXED_ParameterUpdate
 *
 * @param[in] p_ctrl Pointer to the control block.
 * @param[in] p_cfg  Pointer to the updated configuration.
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_ParameterUpdate (motor_algorithm_ctrl_t * const      p_ctrl,
                                                            motor_algorithm_cfg_t const * const p_cfg)
{
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(MOTOR_120DEG_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_cfg->p_extend;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(p_extended_cfg->data.motor_pole_pairs != 0, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(p_extended_cfg->data.free_run_timer_freq != 0U, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->signals.ol_pattern_set_calc =
        (int32_t) (MOTOR_120DEG_SENSORLESS_HZ_TRANS * 10U * MOTOR_120DEG_SENSORLESS_HZ_TRANS /
                   p_extended_cfg->data.inner_control_period);

    p_instance_ctrl->speed_calc_base_hz = (int32_t) (p_extended_cfg->data.free_run_timer_freq *
                                                     MOTOR_120DEG_SENSORLESS_HZ_TRANS *
                                                     MOTOR_120DEG_SENSORLESS_HZ_TRANS);

    return FSP_SUCCESS;
}

/********************************************************************************************************************//**
 * @brief Gets the motor error flags.
 *
 * @param[in]     p_ctrl        Pointer to the control block.
 * @param[in,out] p_error_flags Pointer to the error flags to update.
 *
 * @retval FSP_SUCCESS              Successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_POINTER  Null error flag pointer.
 ***********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_SENSORLESS_FIXED_ErrorGet (motor_algorithm_ctrl_t * const p_ctrl, uint32_t * p_error_flags)
{
    fsp_err_t err            = FSP_SUCCESS;
    uint32_t  u4_error_flags = MOTOR_120DEG_SENSORLESS_FIXED_ERROR_NONE;

    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_SENSORLESS_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(MOTOR_120DEG_SENSORLESS_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_120DEG_SENSORLESS_ERROR_RETURN(p_error_flags != NULL, FSP_ERR_INVALID_POINTER);
#endif

    /* Check errors */
    u4_error_flags  = p_instance_ctrl->signals.error_info;
    *p_error_flags |= u4_error_flags;

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_MOTOR_120DEG_SENSORLESS_FIXED)
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Processes the speed-control state machine on each timer callback.
 *
 * @param[in] p_args Pointer to the timer callback arguments.
 **********************************************************************************************************************/
void rm_motor_120deg_sensorless_speed_cyclic (timer_callback_args_t * p_args)
{
    motor_algorithm_instance_t * p_instance = (motor_algorithm_instance_t *) p_args->p_context;
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_instance->p_ctrl;
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    motor_120deg_sensorless_fixed_interface_cfg_t * p_outer_cfg =
        (motor_120deg_sensorless_fixed_interface_cfg_t *) p_extended_cfg->p_motor_interface_cfg;
    motor_algorithm_cfg_t const       * p_cfg             = p_instance->p_cfg;
    motor_hal_driver_instance_t const * p_driver_instance = p_cfg->p_motor_hal_driver_instance;
    uint8_t   u1_temp_flag_offset = 0;
    fsp_err_t driver_err          = FSP_SUCCESS;

    motor_algorithm_callback_args_t temp_args_t;

    if (MOTOR_120DEG_SENSORLESS_FIXED_STATUS_ACTIVE == p_instance_ctrl->signals.active)
    {
        /* Speed Control / Position Control main process */
        rm_motor_120deg_sensorless_trajectory_call(p_instance_ctrl);

        if (p_instance_ctrl->signals.speed_mech_ref > 0)
        {
            p_instance_ctrl->signals.direction = MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CW;
        }
        else if (p_instance_ctrl->signals.speed_mech_ref < 0)
        {
            p_instance_ctrl->signals.direction = MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CCW;
        }
        else
        {
            /* keep current direction */
        }

        if ((p_instance_ctrl->signals.direction != p_instance_ctrl->signals.direction_prev) &&
            (MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_DRIVE == p_instance_ctrl->signals.run_mode))
        {
            rm_motor_120deg_sensorless_restart_openloop(p_instance_ctrl);
        }

        p_instance_ctrl->signals.direction_prev = p_instance_ctrl->signals.direction;

        /* RUN mode state management */
        switch (p_instance_ctrl->signals.run_mode)
        {
            /* Init state */
            case MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_INIT:
            {
                if (NULL != p_driver_instance)
                {
                    driver_err = p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl,
                                                                                &u1_temp_flag_offset);

                    if (FSP_SUCCESS != driver_err)
                    {
                        p_instance_ctrl->signals.error_info = MOTOR_120DEG_SENSORLESS_FIXED_ERROR_UNKNOWN;
                        break;
                    }

                    /* When offset calibration finished & motor stopped, motor control starts. */
                    if (u1_temp_flag_offset)
                    {
                        p_instance_ctrl->signals.run_mode     = MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_BOOT;
                        p_instance_ctrl->signals.flag_draw_in = MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_1ST_TIME;
                    }
                }

                break;
            }

            /* Boot state */
            case MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_BOOT:
            {
                rm_motor_120deg_sensorless_speed_ref_set(p_instance_ctrl);   /* set speed reference */
                rm_motor_120deg_sensorless_voltage_ref_set(p_instance_ctrl); /* set voltage reference */

                if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_OPENLOOP == p_instance_ctrl->signals.flag_voltage_ref)
                {
                    p_instance_ctrl->signals.pwm_duty = 0;
                    p_instance_ctrl->signals.run_mode = MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_DRIVE;
                }

                p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl,
                                                          p_instance_ctrl->signals.v_ref,
                                                          p_instance_ctrl->signals.v_ref,
                                                          p_instance_ctrl->signals.v_ref);

                /* rotor phase draw-in */
                if (MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CW == p_instance_ctrl->signals.direction)
                {
                    if (MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_1ST_TIME ==
                        p_instance_ctrl->signals.flag_draw_in)
                    {
                        /* Set voltage pattern */
                        rm_motor_120deg_sensorless_pattern_set(p_instance_ctrl, MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_U);
                    }
                    else if (MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_2ND_TIME ==
                             p_instance_ctrl->signals.flag_draw_in)
                    {
                        /* Set voltage pattern */
                        rm_motor_120deg_sensorless_pattern_set(p_instance_ctrl, MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_V);
                    }
                    else
                    {
                        /* Do nothing */
                    }
                }
                else if (MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CCW == p_instance_ctrl->signals.direction)
                {
                    if (MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_1ST_TIME ==
                        p_instance_ctrl->signals.flag_draw_in)
                    {
                        /* Set voltage pattern */
                        rm_motor_120deg_sensorless_pattern_set(p_instance_ctrl,
                                                               MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_V);
                    }
                    else if (MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_2ND_TIME ==
                             p_instance_ctrl->signals.flag_draw_in)
                    {
                        /* Set voltage pattern */
                        rm_motor_120deg_sensorless_pattern_set(p_instance_ctrl,
                                                               MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_V);
                    }
                    else
                    {
                        /* Do nothing */
                    }
                }
                else
                {
                    /* Do nothing */
                }

                break;
            }

            /* Normal drive (PI control) state */
            case MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_DRIVE:
            {
                /* set speed reference */
                rm_motor_120deg_sensorless_speed_ref_set(p_instance_ctrl);

                /* set voltage reference */
                rm_motor_120deg_sensorless_voltage_ref_set(p_instance_ctrl);

                if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT == p_instance_ctrl->signals.flag_voltage_ref)
                {
                    /* duty calculate */
                    p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl,
                                                              p_instance_ctrl->signals.v_ref,
                                                              p_instance_ctrl->signals.v_ref,
                                                              p_instance_ctrl->signals.v_ref);
                }

                break;
            }

            default:
            {
                /* Do nothing */
                break;
            }
        }
    }

    if (NULL != p_extended_cfg->p_callback)
    {
        temp_args_t.event     = MOTOR_ALGORITHM_EVENT_OUTER;
        temp_args_t.p_context = p_outer_cfg->p_context;
        (p_extended_cfg->p_callback)(&temp_args_t);
    }
}

/*******************************************************************************************************************//**
 * @brief Processes motor control data after A/D conversion completes.
 *
 * @param[in] p_args Pointer to the motor HAL driver callback arguments.
 **********************************************************************************************************************/
void rm_motor_120deg_sensorless_driver_callback (motor_hal_driver_callback_args_t * p_args)
{
    motor_algorithm_instance_t * p_instance = (motor_algorithm_instance_t *) p_args->p_context;
    motor_120deg_sensorless_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_sensorless_fixed_instance_ctrl_t *) p_instance->p_ctrl;
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    motor_120deg_sensorless_fixed_interface_cfg_t * p_outer_cfg =
        (motor_120deg_sensorless_fixed_interface_cfg_t *) p_extended_cfg->p_motor_interface_cfg;
    motor_algorithm_callback_args_t temp_args_t;
    motor_algorithm_cfg_t const   * p_cfg = p_instance->p_cfg;

    switch (p_args->event)
    {
        case MOTOR_HAL_DRIVER_EVENT_CURRENT:
        {
            int32_t temp_speed = 0;
            motor_hal_driver_current_dataset_t current_dataset;
            motor_hal_driver_voltage_dataset_t voltage_dataset;

            current_dataset.i_u  = 0U;
            current_dataset.i_v  = 0U;
            current_dataset.i_w  = 0U;
            current_dataset.v_dc = 0U;
            voltage_dataset.v_u  = 0U;
            voltage_dataset.v_v  = 0U;
            voltage_dataset.v_w  = 0U;

            if (p_instance != NULL)
            {
                if (p_instance_ctrl->signals.direction == MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CW)
                {
                    temp_speed = p_instance_ctrl->signals.speed_mech;
                }
                else
                {
                    temp_speed = -p_instance_ctrl->signals.speed_mech;
                }

                if (p_cfg->p_motor_hal_driver_instance != NULL)
                {
                    p_cfg->p_motor_hal_driver_instance->p_api->currentGet(p_cfg->p_motor_hal_driver_instance->p_ctrl,
                                                                          &current_dataset);
                    p_cfg->p_motor_hal_driver_instance->p_api->outputVoltageGet(
                        p_cfg->p_motor_hal_driver_instance->p_ctrl,
                        &voltage_dataset);
                }
            }

            /* calculate neutral voltage */
            p_instance_ctrl->signals.v_n_ad = (voltage_dataset.v_u + voltage_dataset.v_v + voltage_dataset.v_w) /
                                              MOTOR_120DEG_SENSORLESS_VOLTAGE_AVERAGE;

            /* control motor */
            if (MOTOR_120DEG_SENSORLESS_FIXED_STATUS_ACTIVE == p_instance_ctrl->signals.active)
            {
                /* starting by openloop */
                if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_OPENLOOP == p_instance_ctrl->signals.flag_voltage_ref)
                {
                    rm_motor_120deg_sensorless_start_openloop(p_instance_ctrl);
                }

                /* detect zerocross */
                if ((MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_OPENLOOP == p_instance_ctrl->signals.flag_voltage_ref) ||
                    (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT == p_instance_ctrl->signals.flag_voltage_ref))
                {
                    p_instance_ctrl->signals.cnt_carrier++;

                    if (p_instance_ctrl->signals.bemf_blank_cnt > 0U)
                    {
                        p_instance_ctrl->signals.bemf_blank_cnt--;
                    }
                    else
                    {
                        p_instance_ctrl->signals.pre_bemf_signal = p_instance_ctrl->signals.bemf_signal; /* keep previous pattern */

                        if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT ==
                            p_instance_ctrl->signals.flag_voltage_ref)
                        {
                            p_instance_ctrl->signals.bemf_signal =
                                rm_motor_120deg_sensorless_detect_floating(p_instance_ctrl,
                                                                           voltage_dataset.v_u,
                                                                           voltage_dataset.v_v,
                                                                           voltage_dataset.v_w,
                                                                           p_instance_ctrl->signals.v_n_ad);
                            if (p_instance_ctrl->signals.bemf_signal != p_instance_ctrl->signals.cur_pattern_code)
                            {
                                uint32_t u4_min = (p_instance_ctrl->signals.pre_cnt_carrier * 3U) >> 2U;
                                if (u4_min < p_extended_cfg->data.min_commutation_cnt)
                                {
                                    u4_min = p_extended_cfg->data.min_commutation_cnt;
                                }

                                if (p_instance_ctrl->signals.cnt_carrier > u4_min)
                                {
                                    p_instance_ctrl->signals.flag_pattern_change =
                                        MOTOR_120DEG_SENSORLESS_FIXED_PATTERN_CHANGE_FLAG_SET;
                                }
                            }
                        }
                        else
                        {
                            p_instance_ctrl->signals.bemf_signal =
                                rm_motor_120deg_sensorless_generate_pattern(voltage_dataset.v_u,
                                                                            voltage_dataset.v_v,
                                                                            voltage_dataset.v_w,
                                                                            p_instance_ctrl->signals.v_n_ad);
                            rm_motor_120deg_sensorless_check_pattern(p_instance_ctrl);
                        }

                        /* change_pattern */
                        if (MOTOR_120DEG_SENSORLESS_FIXED_PATTERN_CHANGE_FLAG_SET ==
                            p_instance_ctrl->signals.flag_pattern_change)
                        {
                            rm_motor_120deg_sensorless_speed_calc(p_instance_ctrl);      /* speed calculation */
                            rm_motor_120deg_sensorless_set_angle_shift(p_instance_ctrl); /* set shift value */
                            p_instance_ctrl->signals.flag_pattern_change =
                                MOTOR_120DEG_SENSORLESS_FIXED_PATTERN_CHANGE_FLAG_CLEAR;

                            uint32_t u4_meas = p_instance_ctrl->signals.pre_cnt_carrier;
                            if (u4_meas < p_extended_cfg->data.min_commutation_cnt)
                            {
                                u4_meas = p_extended_cfg->data.min_commutation_cnt;
                            }

                            p_instance_ctrl->signals.bemf_blank_ref = u4_meas;
                        }
                    }
                }

                if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT == p_instance_ctrl->signals.flag_voltage_ref)
                {
                    rm_motor_120deg_sensorless_shift_angle(p_instance_ctrl);
                }
            }

            p_instance_ctrl->signals.error_info = (uint32_t) rm_motor_120deg_sensorless_error_check(p_instance_ctrl,
                                                                                                    current_dataset.i_u,
                                                                                                    current_dataset.i_v,
                                                                                                    current_dataset.i_w,
                                                                                                    current_dataset.v_dc,
                                                                                                    temp_speed);

            if (p_instance_ctrl->signals.error_info != MOTOR_120DEG_SENSORLESS_FIXED_ERROR_NONE)
            {
                /* Notify error to upper layer */
                if (NULL != p_extended_cfg->p_callback)
                {
                    temp_args_t.event      = MOTOR_ALGORITHM_EVENT_ERROR;
                    temp_args_t.error_info = p_instance_ctrl->signals.error_info;
                    temp_args_t.p_context  = p_outer_cfg->p_context;
                    (p_extended_cfg->p_callback)(&temp_args_t);
                }

                break;                 /* Exit early on error */
            }

            if (p_instance_ctrl->signals.adc_interrupt_cnt != 0)
            {
                p_instance_ctrl->signals.adc_interrupt_cnt--;
            }

            if (NULL != p_extended_cfg->p_callback)
            {
                temp_args_t.event     = MOTOR_ALGORITHM_EVENT_INNER;
                temp_args_t.p_context = p_outer_cfg->p_context;
                (p_extended_cfg->p_callback)(&temp_args_t);
            }

            /* wait motor stop */
            rm_motor_120deg_sensorless_wait_motorstop(p_instance_ctrl);

            rm_motor_120deg_sensorless_check_timeout_error(p_instance_ctrl, p_extended_cfg->data.timeout_cnt);

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_reset
 * Description   : Resets driver variables
 * Arguments     : p_ctrl - The pointer to the motor 120 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_reset (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    uint8_t u8_loop_cnt;

    p_ctrl->signals.speed_mech_ref = 0;
    p_ctrl->signals.speed_mech     = 0;

    p_ctrl->signals.error_info         = MOTOR_120DEG_SENSORLESS_FIXED_ERROR_NONE;
    p_ctrl->signals.active             = MOTOR_120DEG_SENSORLESS_FIXED_STATUS_INACTIVE;
    p_ctrl->signals.run_mode           = MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_INIT;
    p_ctrl->signals.timeout_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_ctrl->signals.pattern_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_ctrl->signals.direction           = MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CW;
    p_ctrl->signals.direction_prev      = MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CW;
    p_ctrl->signals.reverse_brake_extra = 0U;
    p_ctrl->signals.v_ref               = 0;
    p_ctrl->signals.speed_mech_ref      = 0;
    p_ctrl->signals.ref_speed_ctrl      = 0;
    p_ctrl->signals.cnt_speed_pi        = 0U;
    p_ctrl->signals.flag_wait_stop      = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_ctrl->signals.speed_mech          = 0;
    p_ctrl->signals.v_pattern           = MOTOR_HAL_DRIVER_PHASE_PATTERN_ERROR;
    p_ctrl->signals.flag_speed_ref      = MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_ZERO_CONST;
    p_ctrl->signals.flag_voltage_ref    = MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_ZERO_CONST;
    p_ctrl->signals.cnt_timeout         = 0U;
    p_ctrl->signals.timer_cnt_ave       = 0U;
    for (u8_loop_cnt = 0; u8_loop_cnt < MOTOR_120DEG_SENSORLESS_TIMES; u8_loop_cnt++)
    {
        p_ctrl->signals.timer_cnt_buf[u8_loop_cnt] = 0U;
    }

    p_ctrl->signals.timer_cnt_num       = 0U;
    p_ctrl->signals.speed_calc_mask_num = 0U;

    p_ctrl->signals.adc_interrupt_cnt = 0U;

    p_ctrl->signals.pwm_duty            = 0U;
    p_ctrl->signals.v_n_ad              = 0U;
    p_ctrl->signals.cnt_adj_v           = 0U;
    p_ctrl->signals.flag_draw_in        = MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_INIT;
    p_ctrl->signals.v_pattern_num       = 0U;
    p_ctrl->signals.bemf_signal         = 0U;
    p_ctrl->signals.pre_bemf_signal     = 0U;
    p_ctrl->signals.flag_pattern_change = MOTOR_120DEG_SENSORLESS_FIXED_PATTERN_CHANGE_FLAG_CLEAR;

    p_ctrl->signals.ol_signal          = 0U;
    p_ctrl->signals.ol_pattern_set     = 0U;
    p_ctrl->signals.cnt_ol_pattern_set = 0U;
    p_ctrl->signals.bemf_timer_cnt     = 0U;
    p_ctrl->signals.pre_bemf_timer_cnt = 0U;

    p_ctrl->signals.cnt_carrier      = 0U;
    p_ctrl->signals.pre_cnt_carrier  = 0U;
    p_ctrl->signals.angle_shift_cnt  = 0U;
    p_ctrl->signals.bemf_blank_cnt   = 0U;
    p_ctrl->signals.bemf_blank_ref   = 0U;
    p_ctrl->signals.cur_pattern_code = 0U;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_restart_openloop
 * Description   : Re-arm the open-loop boot/start sequence in place (used on a direction reversal
 *                 while the motor is running). Resets the run-mode state machine, the voltage/speed
 *                 ramps, the commutation/BEMF detection state and the speed-measurement buffers so
 *                 the controller re-aligns and ramps up cleanly in the (already-updated) direction.
 *                 Deliberately preserves open/active/direction/p_cfg and the outer signals.
 * Arguments     : p_ctrl - The pointer to the motor 120 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_restart_openloop (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    uint8_t u8_loop_cnt;
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    /* Clear mode and flags */
    p_ctrl->signals.run_mode            = MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_BOOT;
    p_ctrl->signals.reverse_brake_extra = p_extended_cfg->data.reverse_brake_cnt;
    p_ctrl->signals.flag_draw_in        = MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_1ST_TIME;
    p_ctrl->signals.flag_speed_ref      = MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_ZERO_CONST;
    p_ctrl->signals.flag_voltage_ref    = MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_ZERO_CONST;

    /* voltage / speed reference ramps */
    p_ctrl->signals.v_ref          = 0;
    p_ctrl->signals.speed_mech_ref = 0;
    p_ctrl->signals.ref_speed_ctrl = 0;
    p_ctrl->signals.pi_i_term      = 0;
    p_ctrl->signals.pi_speed_err   = 0;
    p_ctrl->signals.cnt_adj_v      = 0U;
    p_ctrl->signals.cnt_speed_pi   = 0U;

    /* open-loop forced-commutation state */
    p_ctrl->signals.v_pattern_num      = 0U;
    p_ctrl->signals.ol_signal          = 0U;
    p_ctrl->signals.ol_pattern_set     = 0U;
    p_ctrl->signals.cnt_ol_pattern_set = 0U;

    /* BEMF detection / commutation state */
    p_ctrl->signals.bemf_signal         = 0U;
    p_ctrl->signals.pre_bemf_signal     = 0U;
    p_ctrl->signals.flag_pattern_change = MOTOR_120DEG_SENSORLESS_FIXED_PATTERN_CHANGE_FLAG_CLEAR;
    p_ctrl->signals.cnt_carrier         = 0U;
    p_ctrl->signals.pre_cnt_carrier     = 0U;
    p_ctrl->signals.angle_shift_cnt     = 0U;
    p_ctrl->signals.bemf_blank_cnt      = 0U;
    p_ctrl->signals.bemf_blank_ref      = 0U;
    p_ctrl->signals.cur_pattern_code    = 0U;

    /* speed-measurement (timer) buffers */
    p_ctrl->signals.speed_mech          = 0;
    p_ctrl->signals.speed_calc_mask_num = 0U;
    p_ctrl->signals.timer_cnt_ave       = 0;
    p_ctrl->signals.timer_cnt_num       = 0U;
    p_ctrl->signals.bemf_timer_cnt      = 0U;
    p_ctrl->signals.pre_bemf_timer_cnt  = 0U;

    for (u8_loop_cnt = 0; u8_loop_cnt < MOTOR_120DEG_SENSORLESS_TIMES; u8_loop_cnt++)
    {
        p_ctrl->signals.timer_cnt_buf[u8_loop_cnt] = 0U;
    }

    /* clear timeout/pattern error bookkeeping so the restart is not immediately faulted */
    p_ctrl->signals.cnt_timeout        = 0U;
    p_ctrl->signals.timeout_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_ctrl->signals.pattern_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_speed_calc
 * Description   : Calculate motor speed
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_speed_calc (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;
    timer_instance_t const * p_timer_instance_speed_calc = p_extended_cfg->p_timer_instance_speed_calc;

    uint32_t       u4_temp           = 0U;
    int32_t        s4_temp_speed_q15 = 0;
    timer_status_t gpt_timer_status;

    if (NULL != p_timer_instance_speed_calc)
    {
        /* get value of timer counter */
        p_timer_instance_speed_calc->p_api->statusGet(p_timer_instance_speed_calc->p_ctrl, &gpt_timer_status);
        p_ctrl->signals.bemf_timer_cnt = gpt_timer_status.counter;

        if (TIMER_DIRECTION_UP == p_ctrl->timer_direction)
        {
            if (p_ctrl->signals.pre_bemf_timer_cnt != 0)
            {
                if (p_ctrl->signals.bemf_timer_cnt >= p_ctrl->signals.pre_bemf_timer_cnt)
                {
                    u4_temp = (p_ctrl->signals.bemf_timer_cnt - p_ctrl->signals.pre_bemf_timer_cnt);

                    /* calculate timer count in 60 degrees */
                }
                else
                {
                    u4_temp = ((p_timer_instance_speed_calc->p_cfg->period_counts - 1) -
                               p_ctrl->signals.pre_bemf_timer_cnt) + p_ctrl->signals.bemf_timer_cnt;
                }
            }
            else
            {
                u4_temp = p_ctrl->signals.bemf_timer_cnt;
            }
        }
        else
        {
            if (p_ctrl->signals.pre_bemf_timer_cnt != 0)
            {
                if (p_ctrl->signals.bemf_timer_cnt <= p_ctrl->signals.pre_bemf_timer_cnt)
                {
                    u4_temp = (p_ctrl->signals.pre_bemf_timer_cnt - p_ctrl->signals.bemf_timer_cnt);

                    /* calculate timer count in 60 degrees */
                }
                else
                {
                    u4_temp = ((p_timer_instance_speed_calc->p_cfg->period_counts - 1) -
                               p_ctrl->signals.bemf_timer_cnt) + p_ctrl->signals.pre_bemf_timer_cnt;
                }
            }
            else
            {
                u4_temp = p_ctrl->signals.bemf_timer_cnt;
            }
        }
    }

    /* average 6 times of motor speed timer */
    p_ctrl->signals.timer_cnt_ave -= (int32_t) p_ctrl->signals.timer_cnt_buf[p_ctrl->signals.timer_cnt_num];
    p_ctrl->signals.timer_cnt_buf[p_ctrl->signals.timer_cnt_num] = u4_temp;
    p_ctrl->signals.timer_cnt_ave += (int32_t) u4_temp;

    p_ctrl->signals.timer_cnt_num++;
    if (p_ctrl->signals.timer_cnt_num >= MOTOR_120DEG_SENSORLESS_TIMES)
    {
        p_ctrl->signals.timer_cnt_num = 0;
    }

    /* calculate motor speed (mechanical) and normalize by max_speed_rpm into Q15 */
    if ((p_ctrl->signals.timer_cnt_ave != 0) &&
        (p_extended_cfg->data.motor_pole_pairs != 0U) &&
        (p_extended_cfg->data.max_speed > 0))
    {
        uint32_t u4_electrical_hz = (uint32_t) p_ctrl->speed_calc_base_hz /
                                    (uint32_t) p_ctrl->signals.timer_cnt_ave;
        uint32_t u4_mech_rpm = u4_electrical_hz * MOTOR_120DEG_SENSORLESS_SEC_PER_MIN /
                               (uint32_t) p_extended_cfg->data.motor_pole_pairs;

        s4_temp_speed_q15 =
            (int32_t) ((u4_mech_rpm * (uint32_t) (1U << 15)) / (uint32_t) p_extended_cfg->data.max_speed);
    }
    else
    {
        s4_temp_speed_q15 = 0;
    }

    p_ctrl->signals.speed_mech         = s4_temp_speed_q15;
    p_ctrl->signals.pre_bemf_timer_cnt = p_ctrl->signals.bemf_timer_cnt; /* keep timer counter value */
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_pattern_set
 * Description   : Set voltage pattern
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 *               : u1_signal - voltage pattern
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_pattern_set (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                    uint32_t                                        u4_signal)
{
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;
    motor_hal_driver_instance_t const * p_driver_instance = p_ctrl->p_cfg->p_motor_hal_driver_instance;

    p_ctrl->signals.cnt_timeout = 0;   /* clear counter for timeout error */

    /* Set pattern code */
    if ((u4_signal >= MOTOR_120DEG_SENSORLESS_PATTERN_FIRST) && (u4_signal <= MOTOR_120DEG_SENSORLESS_TIMES))
    {
        p_ctrl->signals.cur_pattern_code = u4_signal;
    }

    /* set voltage pattern */
    if (MOTOR_120DEG_SENSORLESS_FIXED_CONDUCTION_TYPE_FIRST60 == p_extended_cfg->data.conduction_type)
    {
        /* First 60 degree PWM */
        rm_motor_120deg_sensorless_pattern_first60(p_ctrl, (uint8_t) u4_signal);
    }
    else
    {
        /* Complementary first 60 degree PWM */
        rm_motor_120deg_sensorless_pattern_first60_comp(p_ctrl, (uint8_t) u4_signal);
    }

    if (MOTOR_HAL_DRIVER_PHASE_PATTERN_ERROR == p_ctrl->signals.v_pattern)
    {
        p_ctrl->signals.pattern_error_flag = MOTOR_FUNDLIB_FLAG_SET;
    }
    else
    {
        p_ctrl->signals.pattern_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    }

    if (MOTOR_120DEG_SENSORLESS_FIXED_STATUS_ACTIVE == p_ctrl->signals.active) /* check system mode */
    {
        if (NULL != p_driver_instance)
        {
            p_driver_instance->p_api->phasePatternSet(p_driver_instance->p_ctrl, p_ctrl->signals.v_pattern);
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_pattern_first60
 * Description   : Set voltage pattern first 60 degree PWM
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 *               : u1_signal - voltage pattern
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_pattern_first60 (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                        uint8_t                                         u1_signal)
{
    /* set voltage pattern */
    if (MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CW == p_ctrl->signals.direction) /* check rotational direction */
    {
        switch (u1_signal)
        {
            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_V:                                  /* from W phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_ON_VN_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_U_V: /* from U phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_PWM_VN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_U_W: /* from U phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_ON_WN_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_V_W: /* from V phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_PWM_WN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_V_U: /* from V phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_ON_UN_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_U: /* from W phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_PWM_UN_ON;
                break;
            }

            default:                   /* hall signal pattern error */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_ERROR;
                break;
            }
        }
    }
    else if (MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CCW == p_ctrl->signals.direction) /* check rotational direction */
    {
        switch (u1_signal)
        {
            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_V:                                       /* from W phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_PWM_VN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_U: /* from W phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_ON_UN_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_V_U: /* from V phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_PWM_UN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_V_W: /* from V phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_ON_WN_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_W: /* from U phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_PWM_WN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_V: /* from U phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_ON_VN_PWM;
                break;
            }

            default:                   /* hall signal pattern error */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_ERROR;
                break;
            }
        }
    }
    else
    {
        /* Do nothing */
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_pattern_first60_comp
 * Description   : Set voltage pattern first 60 degree PWM
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 *               : u1_signal - voltage pattern
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_pattern_first60_comp (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                             uint8_t                                         u1_signal)
{
    /* set voltage pattern */
    if (MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CW == p_ctrl->signals.direction) /* check rotational direction */
    {
        switch (u1_signal)
        {
            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_V:                                  /* from W phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_ON_V_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_U_V: /* from U phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_U_PWM_VN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_U_W: /* from U phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_ON_W_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_V_W: /* from V phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_V_PWM_WN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_V_U: /* from V phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_ON_U_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CW_W_U: /* from W phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_W_PWM_UN_ON;
                break;
            }

            default:                   /* hall signal pattern error */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_ERROR;
                break;
            }
        }
    }
    else if (MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CCW == p_ctrl->signals.direction) /* check rotational direction */
    {
        switch (u1_signal)
        {
            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_V:                                       /* from W phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_W_PWM_VN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_W_U: /* from W phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_ON_U_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_V_U: /* from V phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_V_PWM_UN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_V_W: /* from V phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_ON_W_PWM;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_W: /* from U phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_U_PWM_WN_ON;
                break;
            }

            case MOTOR_120DEG_SENSORLESS_PATTERN_CCW_U_V: /* from U phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_ON_V_PWM;
                break;
            }

            default:                   /* hall signal pattern error */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_ERROR;
                break;
            }
        }
    }
    else
    {
        /* Do nothing */
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_speed_ref_set
 * Description   : Set speed reference
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_speed_ref_set (motor_120deg_sensorless_fixed_instance_ctrl_t * const p_ctrl)
{
    int32_t s4_ref_speed_q15_buff;

    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    s4_ref_speed_q15_buff = p_ctrl->signals.ref_speed_ctrl;

    switch (p_ctrl->signals.flag_speed_ref)
    {
        case MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_ZERO_CONST:
        {
            /* voltage constant, frequency zero, alignment */
            s4_ref_speed_q15_buff = 0;
            if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_OPENLOOP == p_ctrl->signals.flag_voltage_ref)
            {
                s4_ref_speed_q15_buff          = p_extended_cfg->data.ol_start_rpm;
                p_ctrl->signals.flag_speed_ref = MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_OPENLOOP_1;
            }

            break;
        }

        case MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_OPENLOOP_1:
        {
            /* voltage constant, frequency variable, draw-in */
            s4_ref_speed_q15_buff += p_extended_cfg->data.ol_mode1_rate_rpm;
            if (s4_ref_speed_q15_buff > p_extended_cfg->data.ol_mode1_change_rpm)
            {
                p_ctrl->signals.flag_speed_ref = MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_OPENLOOP_2;
            }

            break;
        }

        case MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_OPENLOOP_2:
        {
            /* voltage variable, frequency variable, acceleration */
            s4_ref_speed_q15_buff += p_extended_cfg->data.ol_mode2_rate_rpm;
            if (s4_ref_speed_q15_buff > p_extended_cfg->data.ol_mode2_change_rpm)
            {
                p_ctrl->signals.flag_speed_ref = MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_OPENLOOP_3;
            }

            break;
        }

        case MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_OPENLOOP_3:
        {
            /* voltage variable, frequency constant, changing to PI speed area */
            if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT == p_ctrl->signals.flag_voltage_ref)
            {
                p_ctrl->signals.flag_speed_ref = MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_CHANGE;
            }

            break;
        }

        case MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_CHANGE:
        {
            /* Overwrite speed reference from Trajectory speed command */

            int32_t speed_mech_ref_abs = abs(p_ctrl->signals.speed_mech_ref);

            if (speed_mech_ref_abs < s4_ref_speed_q15_buff)
            {
                s4_ref_speed_q15_buff -= p_extended_cfg->data.speed_mech_change_limit;

                if (s4_ref_speed_q15_buff < speed_mech_ref_abs)
                {
                    s4_ref_speed_q15_buff = speed_mech_ref_abs;
                }
            }
            else if (speed_mech_ref_abs > s4_ref_speed_q15_buff)
            {
                s4_ref_speed_q15_buff += p_extended_cfg->data.speed_mech_change_limit;

                if (s4_ref_speed_q15_buff > speed_mech_ref_abs)
                {
                    s4_ref_speed_q15_buff = speed_mech_ref_abs;
                }
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        default:
        {
            s4_ref_speed_q15_buff = 0;
            break;
        }
    }

    p_ctrl->signals.ref_speed_ctrl = s4_ref_speed_q15_buff;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_voltage_ref_set
 * Description   : Set voltage reference
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_voltage_ref_set (motor_120deg_sensorless_fixed_instance_ctrl_t * const p_ctrl)
{
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    int32_t temp_q28;
    int32_t v_ref_buff_q28;
    int32_t v_up_step_q28;

    v_ref_buff_q28 = p_ctrl->signals.v_ref;

    switch (p_ctrl->signals.flag_voltage_ref)
    {
        case MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_ZERO_CONST:
        {
            /* Set start reference voltage(constant) */
            v_ref_buff_q28 = 0;
            if (MOTOR_120DEG_SENSORLESS_FIXED_RUN_MODE_BOOT == p_ctrl->signals.run_mode)
            {
                p_ctrl->signals.flag_voltage_ref = MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_UP;
            }

            break;
        }

        case MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_UP:
        {
            v_up_step_q28 = p_extended_cfg->data.start_v_ref / (int32_t) p_extended_cfg->data.v_up_time;
            temp_q28      = v_ref_buff_q28 + v_up_step_q28;
            if (p_extended_cfg->data.start_v_ref <= v_ref_buff_q28)
            {
                temp_q28 = p_extended_cfg->data.start_v_ref;
                p_ctrl->signals.flag_voltage_ref = MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_CONST;
            }

            /* limit voltage */
            if (temp_q28 > p_extended_cfg->data.max_boot_v)
            {
                v_ref_buff_q28 = p_extended_cfg->data.max_boot_v;
            }
            else
            {
                v_ref_buff_q28 = temp_q28;
            }

            break;
        }

        case MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_CONST:
        {
            p_ctrl->signals.cnt_adj_v++;
            temp_q28 = p_extended_cfg->data.start_v_ref;

            uint32_t u4_const_time = p_extended_cfg->data.v_const_time;
            if (MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_1ST_TIME == p_ctrl->signals.flag_draw_in)
            {
                u4_const_time += p_ctrl->signals.reverse_brake_extra;
            }

            if (u4_const_time <= p_ctrl->signals.cnt_adj_v)
            {
                if (MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_1ST_TIME == p_ctrl->signals.flag_draw_in)
                {
                    temp_q28 = 0;
                    p_ctrl->signals.cnt_adj_v        = 0;
                    p_ctrl->signals.flag_draw_in     = MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_2ND_TIME;
                    p_ctrl->signals.flag_voltage_ref = MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_UP;
                }
                else if (MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_2ND_TIME == p_ctrl->signals.flag_draw_in)
                {
                    temp_q28 = p_extended_cfg->data.ol_start_refv;
                    p_ctrl->signals.cnt_adj_v           = 0;
                    p_ctrl->signals.reverse_brake_extra = 0U; /* brake done; back to normal boot timing */
                    p_ctrl->signals.flag_draw_in        = MOTOR_120DEG_SENSORLESS_FIXED_DRAW_IN_POSITION_INIT;
                    p_ctrl->signals.flag_voltage_ref    = MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_OPENLOOP;
                }
                else
                {
                    /* Do nothing */
                }
            }

            /* limit voltage */
            if (temp_q28 > p_extended_cfg->data.max_boot_v)
            {
                v_ref_buff_q28 = p_extended_cfg->data.max_boot_v;
            }
            else
            {
                v_ref_buff_q28 = temp_q28;
            }

            break;
        }

        case MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_OPENLOOP:
        {
            if (MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_OPENLOOP_2 == p_ctrl->signals.flag_speed_ref)
            {
                v_ref_buff_q28 += p_extended_cfg->data.ol_mode2_rate_refv;

                /* limit voltage */
                if (v_ref_buff_q28 > p_extended_cfg->data.max_boot_v)
                {
                    v_ref_buff_q28 = p_extended_cfg->data.max_boot_v;
                }
            }
            else if (MOTOR_120DEG_SENSORLESS_FIXED_SPEED_REF_OPENLOOP_3 == p_ctrl->signals.flag_speed_ref)
            {
                v_ref_buff_q28 += p_extended_cfg->data.ol_mode3_rate_refv;

                if (v_ref_buff_q28 >= p_extended_cfg->data.ol_mode3_max_refv)
                {
                    v_ref_buff_q28                   = p_extended_cfg->data.ol_mode3_max_refv;
                    p_ctrl->signals.pi_i_term        = v_ref_buff_q28; /* integral part default set */
                    p_ctrl->signals.flag_voltage_ref = MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT;
                }
            }
            else
            {
                /* Do nothing */
            }

            break;
        }

        case MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT:
        {
            /* PI control */
            p_ctrl->signals.cnt_speed_pi++;
            if (p_extended_cfg->data.speed_pi_decimation < p_ctrl->signals.cnt_speed_pi)
            /* check PI period */
            {
                p_ctrl->signals.cnt_speed_pi = 0;

                int32_t speed_err_q15 = p_ctrl->signals.ref_speed_ctrl - p_ctrl->signals.speed_mech;
                p_ctrl->signals.pi_speed_err = speed_err_q15 * MOTOR_120DEG_SENSORLESS_Q13; /* speed error for PI control */
                temp_q28 = rm_motor_120deg_sensorless_pi_ctrl_q28(p_ctrl);

                /* limit voltage */
                if (temp_q28 > p_extended_cfg->data.drive_v_ref_max)
                {
                    v_ref_buff_q28 = p_extended_cfg->data.drive_v_ref_max;
                }
                else if (temp_q28 < p_extended_cfg->data.drive_v_ref_min)
                {
                    v_ref_buff_q28 = p_extended_cfg->data.drive_v_ref_min;
                }
                else
                {
                    v_ref_buff_q28 = temp_q28;
                }
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    p_ctrl->signals.v_ref = v_ref_buff_q28;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_pi_ctrl_q28
 * Description   : PI control (fixed point, q28)
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 * Return Value  : PI control output value [q28 pu]
 **********************************************************************************************************************/
static int32_t rm_motor_120deg_sensorless_pi_ctrl_q28 (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    int32_t s4_err_q28 = p_ctrl->signals.pi_speed_err;
    int32_t s4_kp_q28  = p_extended_cfg->data.pi_ctrl_kp;
    int32_t s4_ki_q28  = p_extended_cfg->data.pi_ctrl_ki;
    int32_t s4_ilimit_q28;
    int32_t s4_refp_q28;
    int32_t s4_refi_q28;

    s4_ilimit_q28 = p_extended_cfg->data.pi_ctrl_ilimit;

    /* P term and I term calculation with shift for precision */
    s4_refp_q28 = (s4_err_q28 / MOTOR_120DEG_SENSORLESS_Q13) * (s4_kp_q28 / MOTOR_120DEG_SENSORLESS_Q15); /* proportional part */
    s4_refi_q28 = p_ctrl->signals.pi_i_term + (s4_err_q28 / MOTOR_120DEG_SENSORLESS_Q13) *
                  (s4_ki_q28 / MOTOR_120DEG_SENSORLESS_Q15);                                              /* integral part */

    /* integral part limit */
    if (s4_refi_q28 > s4_ilimit_q28)
    {
        s4_refi_q28 = s4_ilimit_q28;
    }
    else if (s4_refi_q28 < -s4_ilimit_q28)
    {
        s4_refi_q28 = -s4_ilimit_q28;
    }
    else
    {
        /* Do nothing */
    }

    p_ctrl->signals.pi_i_term = s4_refi_q28;

    return s4_refp_q28 + s4_refi_q28;  /* PI output [Q28] */
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_check_timeout_error
 * Description   : Check timeout error
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 *               : u2_timeout_limit - Hall timeout error detection time,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_check_timeout_error (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                            uint32_t                                        u4_timeout_limit)
{
    if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT == p_ctrl->signals.flag_voltage_ref)
    {
        if (MOTOR_120DEG_SENSORLESS_FIXED_STATUS_ACTIVE == p_ctrl->signals.active) /* check system mode */
        {
            p_ctrl->signals.cnt_timeout++;
        }
        else
        {
            p_ctrl->signals.cnt_timeout = 0;
        }

        if (p_ctrl->signals.cnt_timeout > u4_timeout_limit)
        {
            p_ctrl->signals.timeout_error_flag = MOTOR_FUNDLIB_FLAG_SET; /* bemf timeout error */
        }
        else
        {
            p_ctrl->signals.timeout_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_error_check
 * Description   : Checks the errors
 * Arguments     : p_ctrl - Pointer to motor control structure
 *               : i_u  - U Phase current
 *               : i_v  - V Phase current
 *               : i_w  - W Phase current
 *               : v_dc - Main line voltage [Q28]
 *               : speed_mech - Motor rotational speed [q15]
 * Return Value  : Detected error information
 **********************************************************************************************************************/
static uint16_t rm_motor_120deg_sensorless_error_check (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                        int32_t                                         i_u,
                                                        int32_t                                         i_v,
                                                        int32_t                                         i_w,
                                                        int32_t                                         v_dc,
                                                        int32_t                                         speed_mech)
{
    uint16_t error_flags = 0U;
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    (void) speed_mech;

    /* Over current error check */
    if ((labs(i_u) > p_extended_cfg->data.overcurrent_limit) ||
        (labs(i_v) > p_extended_cfg->data.overcurrent_limit) ||
        (labs(i_w) > p_extended_cfg->data.overcurrent_limit))
    {
        error_flags |= MOTOR_120DEG_SENSORLESS_FIXED_ERROR_OVER_CURRENT_SW;
    }

    /* Over voltage error check */
    if (v_dc > p_extended_cfg->data.overvoltage_limit)
    {
        error_flags |= MOTOR_120DEG_SENSORLESS_FIXED_ERROR_OVER_VOLTAGE;
    }

    /* Low voltage error check */
    if (v_dc < p_extended_cfg->data.lowvoltage_limit)
    {
        error_flags |= MOTOR_120DEG_SENSORLESS_FIXED_ERROR_LOW_VOLTAGE;
    }

    /* Over speed error check */
    if (MOTOR_120DEG_SENSORLESS_FIXED_VOLTAGE_REF_PI_OUTPUT == p_ctrl->signals.flag_voltage_ref)
    {
        int32_t speed_abs_q15     = speed_mech;
        int32_t overspeed_abs_q15 = p_extended_cfg->data.overspeed_limit;

        if (speed_abs_q15 < MOTOR_120DEG_SENSORLESS_0)
        {
            speed_abs_q15 = -speed_abs_q15;
        }

        if (overspeed_abs_q15 < MOTOR_120DEG_SENSORLESS_0)
        {
            overspeed_abs_q15 = -overspeed_abs_q15;
        }

        if ((overspeed_abs_q15 > MOTOR_120DEG_SENSORLESS_0) && (speed_abs_q15 > overspeed_abs_q15))
        {
            error_flags |= MOTOR_120DEG_SENSORLESS_FIXED_ERROR_OVER_SPEED;
        }
    }

    /* timeout error check (undetected zerocross) */
    if (MOTOR_FUNDLIB_FLAG_SET == p_ctrl->signals.timeout_error_flag)
    {
        error_flags |= MOTOR_120DEG_SENSORLESS_FIXED_ERROR_BEMF_TIMEOUT;
    }

    /* Bemf/Hall pattern error check */
    if (MOTOR_FUNDLIB_FLAG_SET == p_ctrl->signals.pattern_error_flag)
    {
        error_flags |= MOTOR_120DEG_SENSORLESS_FIXED_ERROR_BEMF_PATTERN;
    }

    return error_flags;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_trajectory_call
 * Description   : Calls trajectory callback to update speed reference
 * Arguments     : p_ctrl - Pointer to outer control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_trajectory_call (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    motor_algorithm_cfg_t * p_cfg = (motor_algorithm_cfg_t *) p_ctrl->p_cfg;
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_cfg->p_extend;
    motor_120deg_sensorless_fixed_interface_cfg_t * p_interface_cfg =
        (motor_120deg_sensorless_fixed_interface_cfg_t *) p_extended_cfg->p_motor_interface_cfg;
    motor_algorithm_callback_args_t temp_args_t;
    float   speed_ref_rpm = 0.0F;
    float   speed_rpm     = 0.0F;
    int32_t speed_ref_rpm_int;
    int32_t speed_rpm_int;

    /* Check if trajectory callback is registered */
    if (NULL != p_extended_cfg->p_callback)
    {
        speed_ref_rpm_int = (p_ctrl->signals.speed_mech_ref * p_extended_cfg->data.max_speed) /
                            MOTOR_120DEG_SENSORLESS_Q15;
        speed_rpm_int = (p_ctrl->signals.speed_mech * p_extended_cfg->data.max_speed) / MOTOR_120DEG_SENSORLESS_Q15;

        speed_ref_rpm = (float) speed_ref_rpm_int;
        speed_rpm     = (float) speed_rpm_int;

        /* Call trajectory callback to update speed reference */
        temp_args_t.event                = MOTOR_ALGORITHM_EVENT_TRAJECTORY;
        temp_args_t.p_context            = p_interface_cfg->p_context;
        temp_args_t.p_speed_mech_ref_rpm = &speed_ref_rpm;
        temp_args_t.p_speed_mech_rpm     = &speed_rpm;
        (p_extended_cfg->p_callback)(&temp_args_t); /* rm_motor_control_callback */

        /* Update the reference speed with trajectory output */
        p_ctrl->signals.speed_mech_ref =
            ((int32_t) speed_ref_rpm * MOTOR_120DEG_SENSORLESS_Q15) / p_extended_cfg->data.max_speed;
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_start_openloop
 * Description   : start by open loop
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_start_openloop (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    motor_hal_driver_instance_t const            * p_driver_instance = p_ctrl->p_cfg->p_motor_hal_driver_instance;
    motor_120deg_sensorless_fixed_extended_cfg_t * p_extended_cfg    =
        (motor_120deg_sensorless_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    int32_t s4_ref_speed_rpm = (p_ctrl->signals.ref_speed_ctrl * p_extended_cfg->data.max_speed) /
                               MOTOR_120DEG_SENSORLESS_Q15;

    uint32_t u4_ref_speed_rpm = (uint32_t) labs(s4_ref_speed_rpm);
    uint32_t u4_pole_pairs    = (uint32_t) p_extended_cfg->data.motor_pole_pairs;

    if ((u4_ref_speed_rpm == MOTOR_120DEG_SENSORLESS_0) || (u4_pole_pairs == MOTOR_120DEG_SENSORLESS_0))
    {
        u4_ref_speed_rpm = 1U;
        u4_pole_pairs    = 1U;
    }

    uint32_t u4_denominator;
    if (u4_ref_speed_rpm > (UINT32_MAX / u4_pole_pairs))
    {
        u4_denominator = UINT32_MAX;
    }
    else
    {
        u4_denominator = u4_ref_speed_rpm * u4_pole_pairs;
    }

    p_ctrl->signals.ol_pattern_set =
        (u4_denominator ==
         MOTOR_120DEG_SENSORLESS_0) ? MOTOR_120DEG_SENSORLESS_0 : ((uint32_t) p_ctrl->signals.ol_pattern_set_calc /
                                                                   u4_denominator);
    if (p_ctrl->signals.cnt_ol_pattern_set++ > p_ctrl->signals.ol_pattern_set)
    {
        if (NULL != p_driver_instance)
        {
            /* PWM duty set and pattern change */
            p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl,
                                                      p_ctrl->signals.v_ref,
                                                      p_ctrl->signals.v_ref,
                                                      p_ctrl->signals.v_ref);
        }

        rm_motor_120deg_sensorless_ol_signal_set(p_ctrl);
        rm_motor_120deg_sensorless_pattern_set(p_ctrl, p_ctrl->signals.ol_signal);
        p_ctrl->signals.cnt_ol_pattern_set = MOTOR_120DEG_SENSORLESS_0;
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_ol_signal_set
 * Description   : Set voltage pattern for open loop
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_ol_signal_set (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    /* sequence of changing 6 voltage patterns */
    p_ctrl->signals.v_pattern_num++;
    if (p_ctrl->signals.v_pattern_num >= MOTOR_120DEG_SENSORLESS_PATTERN_MAX)
    {
        p_ctrl->signals.v_pattern_num = MOTOR_120DEG_SENSORLESS_PATTERN_FIRST;
    }

    p_ctrl->signals.ol_signal = u1_v_pattern_ol[p_ctrl->signals.direction][p_ctrl->signals.v_pattern_num];
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_generate_pattern
 * Description   : Generate voltage pattern
 * Arguments     : vu_ad, vv_ad, vw_ad - UVW phase voltage [V],
 *               : vn_ad - Neutral voltage[V]
 * Return Value  : voltage pattern
 **********************************************************************************************************************/
static uint8_t rm_motor_120deg_sensorless_generate_pattern (int32_t v_u_ad,
                                                            int32_t v_v_ad,
                                                            int32_t v_w_ad,
                                                            int32_t v_n_ad)
{
    uint8_t u1_temp;

    u1_temp = MOTOR_120DEG_SENSORLESS_0; /* initialize temporary variable */

    if (v_u_ad < v_n_ad)
    {
        u1_temp |= 0x04;
    }
    else
    {
        u1_temp &= (uint8_t) ~0x04;
    }

    if (v_v_ad < v_n_ad)
    {
        u1_temp |= 0x02;
    }
    else
    {
        u1_temp &= (uint8_t) ~0x02;
    }

    if (v_w_ad < v_n_ad)
    {
        u1_temp |= 0x01;
    }
    else
    {
        u1_temp &= (uint8_t) ~0x01;
    }

    return u1_temp;
}

static const uint8_t u1_120deg_sensorless_float_phase_mask[MOTOR_120DEG_SENSORLESS_PATTERN_MAX] =
{0x00U, 0x04U, 0x01U, 0x02U, 0x02U, 0x01U, 0x04U};

static const uint8_t u1_120deg_sensorless_next_pattern_code[MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_MAX][
    MOTOR_120DEG_SENSORLESS_PATTERN_MAX] =
{
    /* CW  */ {0x00U, 5U, 3U, 1U, 6U, 4U, 2U},

    /* CCW */ {0x00U, 3U, 6U, 2U, 5U, 1U, 4U},
};

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_detect_floating
 * Description   : Zero-cross detection on the currently-floating phase only. Returns the
 *                 current commutation code unchanged until the floating phase's back-EMF
 *                 crosses the neutral, then returns the next code in the 6-step sequence.
 *                 By rewriting only the floating phase's bit, the result is provably either
 *                 the current code or its Gray successor -- a bounce cannot produce a spurious
 *                 code, which is what makes closed-loop lock stable.
 * Arguments     : p_ctrl - control instance; vu/vv/vw_ad - phase voltages; vn_ad - neutral
 * Return Value  : detected commutation code
 **********************************************************************************************************************/
static uint8_t rm_motor_120deg_sensorless_detect_floating (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl,
                                                           int32_t                                         v_u_ad,
                                                           int32_t                                         v_v_ad,
                                                           int32_t                                         v_w_ad,
                                                           int32_t                                         v_n_ad)
{
    uint8_t u1_cur = (uint8_t) p_ctrl->signals.cur_pattern_code;

    if ((u1_cur < MOTOR_120DEG_SENSORLESS_PATTERN_FIRST) || (u1_cur > MOTOR_120DEG_SENSORLESS_TIMES))
    {
        return rm_motor_120deg_sensorless_generate_pattern(v_u_ad, v_v_ad, v_w_ad, v_n_ad);
    }

    uint8_t u1_dir  = (MOTOR_120DEG_SENSORLESS_FIXED_ROTATION_DIRECTION_CCW == p_ctrl->signals.direction) ? 1U : 0U;
    uint8_t u1_mask = u1_120deg_sensorless_float_phase_mask[u1_cur];

    int32_t f_float;
    if (0x04U == u1_mask)
    {
        f_float = v_u_ad;
    }
    else if (0x02U == u1_mask)
    {
        f_float = v_v_ad;
    }
    else
    {
        f_float = v_w_ad;
    }

    uint8_t u1_live    = (f_float < v_n_ad) ? u1_mask : MOTOR_120DEG_SENSORLESS_0;
    uint8_t u1_cur_bit = (uint8_t) (u1_cur & u1_mask);

    if (u1_live != u1_cur_bit)
    {
        return u1_120deg_sensorless_next_pattern_code[u1_dir][u1_cur];
    }

    return u1_cur;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_set_angle_shift
 * Description   : set adjust shift value for pattern change
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_set_angle_shift (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    motor_120deg_sensorless_fixed_extended_cfg_t const * p_extend_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;
    uint32_t u4_temp;

    /* calculate count of 30 degrees */
    u4_temp = (p_ctrl->signals.pre_cnt_carrier + p_ctrl->signals.cnt_carrier) >> 2;

    p_ctrl->signals.angle_shift_cnt = (uint32_t) ((int32_t) u4_temp - p_extend_cfg->data.angle_shift_adjust);

    /* adjust to count of shift degrees */

    p_ctrl->signals.pre_cnt_carrier = p_ctrl->signals.cnt_carrier; /* keep previous carrier count */

    p_ctrl->signals.cnt_carrier = MOTOR_120DEG_SENSORLESS_0;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_check_pattern
 * Description   : check voltage pattern
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_check_pattern (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    uint32_t u4_temp;

    if (p_ctrl->signals.bemf_signal != p_ctrl->signals.pre_bemf_signal) /* check changed signal */
    {
        /* calculate three quarters previous count of carrier interrupt */
        u4_temp = (p_ctrl->signals.pre_cnt_carrier * 3) >> 2;

        if (p_ctrl->signals.cnt_carrier > u4_temp) /* check carrier count */
        {
            p_ctrl->signals.flag_pattern_change = MOTOR_120DEG_SENSORLESS_FIXED_PATTERN_CHANGE_FLAG_SET;
        }
        else
        {
            p_ctrl->signals.bemf_signal = p_ctrl->signals.pre_bemf_signal; /* invalid changed signal */
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_shift_angle
 * Description   : Count shift value from zero cross to pattern change
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_shift_angle (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    if (p_ctrl->signals.cnt_carrier == p_ctrl->signals.angle_shift_cnt) /* check count of shift degrees */
    {
        /* change voltage pattern */
        rm_motor_120deg_sensorless_pattern_set(p_ctrl, p_ctrl->signals.bemf_signal);

        uint32_t u4_blank_ref =
            (p_ctrl->signals.bemf_blank_ref > MOTOR_120DEG_SENSORLESS_0) ? p_ctrl->signals.bemf_blank_ref :
            p_ctrl->signals.ol_pattern_set;
        p_ctrl->signals.bemf_blank_cnt = (u4_blank_ref * 3U) >> 3U;
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_wait_motorstop
 * Description   : Wait for motor stop
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_wait_motorstop (motor_120deg_sensorless_fixed_instance_ctrl_t * p_ctrl)
{
    motor_120deg_sensorless_fixed_extended_cfg_t const * p_extend_cfg =
        (motor_120deg_sensorless_fixed_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;

    /* wait motor stop */
    if (MOTOR_FUNDLIB_FLAG_SET == p_ctrl->signals.flag_wait_stop) /* waiting for motor stop */
    {
        if (p_extend_cfg->data.stop_bemf > p_ctrl->signals.v_n_ad)
        {
            p_ctrl->signals.flag_wait_stop = MOTOR_FUNDLIB_FLAG_CLEAR;
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_sensorless_open_rollback
 * Description   : Closes modules opened during a failed Open operation.
 * Arguments     : p_cfg - Module configuration,
 *               : p_extended_cfg - Module extended configuration,
 *               : opened_mask - Successfully opened module mask,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_sensorless_open_rollback (motor_algorithm_cfg_t const * p_cfg,
                                                      motor_120deg_sensorless_fixed_extended_cfg_t const *
                                                      p_extended_cfg,
                                                      uint32_t opened_mask)
{
    if (0U != (opened_mask & MOTOR_120DEG_SENSORLESS_OPENED_TIMER_SPEED))
    {
        (void) p_extended_cfg->p_timer_instance_speed_calc->p_api->close(
            p_extended_cfg->p_timer_instance_speed_calc->p_ctrl);
    }

    if (0U != (opened_mask & MOTOR_120DEG_SENSORLESS_OPENED_TIMER_CYCLIC))
    {
        (void) p_cfg->p_timer_instance->p_api->close(p_cfg->p_timer_instance->p_ctrl);
    }

    if (0U != (opened_mask & MOTOR_120DEG_SENSORLESS_OPENED_HAL_DRIVER))
    {
        (void) p_cfg->p_motor_hal_driver_instance->p_api->close(p_cfg->p_motor_hal_driver_instance->p_ctrl);
    }
}
