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
#include "rm_motor_120deg_hall_fixed.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_120DEG_HALL_OPEN                   (('1' << 24U) | ('2' << 16U) | ('H' << 8U) | ('L' << 0U))

#define     MOTOR_120DEG_HALL_HZ_TRANS               (1000U) /* x1000 */

/* value of hall signal (CW) */
#define     MOTOR_120DEG_HALL_PATTERN_CW_V_U         (5)     /* V phase to U phase */
#define     MOTOR_120DEG_HALL_PATTERN_CW_W_U         (4)     /* W phase to U phase */
#define     MOTOR_120DEG_HALL_PATTERN_CW_W_V         (6)     /* W phase to V phase */
#define     MOTOR_120DEG_HALL_PATTERN_CW_U_V         (2)     /* U phase to V phase */
#define     MOTOR_120DEG_HALL_PATTERN_CW_U_W         (3)     /* U phase to W phase */
#define     MOTOR_120DEG_HALL_PATTERN_CW_V_W         (1)     /* V phase to W phase */
/* value of hall signal (CCW) */
#define     MOTOR_120DEG_HALL_PATTERN_CCW_V_U        (2)     /* V phase to U phase */
#define     MOTOR_120DEG_HALL_PATTERN_CCW_V_W        (6)     /* V phase to W phase */
#define     MOTOR_120DEG_HALL_PATTERN_CCW_U_W        (4)     /* U phase to W phase */
#define     MOTOR_120DEG_HALL_PATTERN_CCW_U_V        (5)     /* U phase to V phase */
#define     MOTOR_120DEG_HALL_PATTERN_CCW_W_V        (1)     /* W phase to V phase */
#define     MOTOR_120DEG_HALL_PATTERN_CCW_W_U        (3)     /* W phase to U phase */

#define     MOTOR_120DEG_HALL_SECONDS_PER_MINUTE     (60U)
#define     MOTOR_120DEG_HALL_OPENED_HAL_DRIVER      (1U << 0U)
#define     MOTOR_120DEG_HALL_OPENED_TIMER_CYCLIC    (1U << 1U)
#define     MOTOR_120DEG_HALL_OPENED_TIMER_SPEED     (1U << 2U)
#define     MOTOR_120DEG_HALL_OPENED_IRQ_U           (1U << 3U)
#define     MOTOR_120DEG_HALL_IRQ_COUNT              (3U)
#define     MOTOR_120DEG_HALL_Q13                    ((int32_t) (1U << 13U))
#define     MOTOR_120DEG_HALL_Q15                    ((int32_t) (1U << 15U))

#ifndef MOTOR_120DEG_HALL_ERROR_RETURN

 #define    MOTOR_120DEG_HALL_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
void        rm_motor_120deg_hall_interrupt(external_irq_callback_args_t * p_args);
void        rm_motor_120deg_hall_speed_cyclic(timer_callback_args_t * p_args);
void        rm_motor_120deg_hall_driver_callback(motor_hal_driver_callback_args_t * p_args);
static void rm_motor_120deg_hall_open_rollback(motor_algorithm_cfg_t const            * p_cfg,
                                               motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg,
                                               uint32_t                                 opened_mask);

static void rm_motor_120deg_hall_reset(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_hall_speed_calc(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_hall_wait_motorstop(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_hall_pattern_set(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl);
static void rm_motor_120deg_hall_pattern_first60(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl,
                                                 uint8_t                                   u1_signal);
static void rm_motor_120deg_hall_pattern_first60_comp(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl,
                                                      uint8_t                                   u1_signal);
static void    rm_motor_120deg_hall_speed_ref_set(motor_120deg_hall_fixed_instance_ctrl_t * const p_ctrl);
static void    rm_motor_120deg_hall_voltage_ref_set(motor_120deg_hall_fixed_instance_ctrl_t * const p_ctrl);
static int32_t rm_motor_120deg_hall_pi_ctrl_q28(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl);
static int32_t rm_motor_120deg_hall_abs(int32_t value);
static int32_t rm_motor_120deg_hall_add_saturate(int32_t lhs, int32_t rhs);
static void    rm_motor_120deg_hall_check_timeout_error(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl,
                                                        uint32_t                                  u4_timeout_limit);
static uint16_t rm_motor_120deg_hall_error_check(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl,
                                                 int32_t                                   f_iu,
                                                 int32_t                                   f_iv,
                                                 int32_t                                   f_iw,
                                                 int32_t                                   f_vdc,
                                                 int32_t                                   f_speed);
static void rm_motor_120deg_hall_trajectory_call(motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl);

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_algorithm_api_t g_motor_algorithm_on_motor_120deg_hall =
{
    .open            = RM_MOTOR_120DEG_HALL_FIXED_Open,
    .close           = RM_MOTOR_120DEG_HALL_FIXED_Close,
    .reset           = RM_MOTOR_120DEG_HALL_FIXED_Reset,
    .run             = RM_MOTOR_120DEG_HALL_FIXED_Run,
    .stop            = RM_MOTOR_120DEG_HALL_FIXED_Stop,
    .controlModeGet  = RM_MOTOR_120DEG_HALL_FIXED_ControlModeGet,
    .controlModeSet  = RM_MOTOR_120DEG_HALL_FIXED_ControlModeSet,
    .statusGet       = RM_MOTOR_120DEG_HALL_FIXED_StatusGet,
    .parameterUpdate = RM_MOTOR_120DEG_HALL_FIXED_ParameterUpdate,
    .errorGet        = RM_MOTOR_120DEG_HALL_FIXED_ErrorGet,
};

/*******************************************************************************************************************//**
 * @addtogroup RM_MOTOR_120DEG_HALL_FIXED
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the motor hall 120 detection module. Implements @ref motor_algorithm_api_t::open.
 *
 * Example:
 * @snippet rm_motor_120deg_hall_fixed_example.c RM_MOTOR_120DEG_HALL_FIXED_Open
 *
 * @param[in,out] p_ctrl            Pointer to the instance control structure.
 * @param[in]     p_cfg             Pointer to the configuration structure.
 *
 * @retval FSP_SUCCESS              Motor 120 driver successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Open (motor_algorithm_ctrl_t * const      p_ctrl,
                                           motor_algorithm_cfg_t const * const p_cfg)
{
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_cfg->p_extend;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    MOTOR_120DEG_HALL_ERROR_RETURN(p_extended_cfg->data.motor_pole_pairs != 0, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_120DEG_HALL_ERROR_RETURN(p_extended_cfg->data.free_run_timer_freq != 0U, FSP_ERR_INVALID_ARGUMENT);
#endif
    p_instance_ctrl->p_cfg = p_cfg;

    fsp_err_t                err                         = FSP_SUCCESS;
    uint32_t                 opened_mask                 = 0U;
    timer_instance_t const * p_timer_instance_speed_calc =
        p_extended_cfg->p_timer_instance_speed_calc;
    external_irq_instance_t const * const p_irq_instance[MOTOR_120DEG_HALL_IRQ_COUNT] =
    {
        p_extended_cfg->p_u_hall_irq_instance,
        p_extended_cfg->p_v_hall_irq_instance,
        p_extended_cfg->p_w_hall_irq_instance
    };

    p_instance_ctrl->signals.speed_mech_ref = 0;
    p_instance_ctrl->signals.speed_mech     = 0;

    p_instance_ctrl->signals.active = MOTOR_120DEG_HALL_FIXED_STATUS_INACTIVE;

    p_instance_ctrl->speed_calc_base_hz =
        (int32_t) (p_extended_cfg->data.free_run_timer_freq * MOTOR_120DEG_HALL_HZ_TRANS * MOTOR_120DEG_HALL_HZ_TRANS);

    /* Open motor hal_driver access module */
    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        err = p_cfg->p_motor_hal_driver_instance->p_api->open(p_cfg->p_motor_hal_driver_instance->p_ctrl,
                                                              p_cfg->p_motor_hal_driver_instance->p_cfg);
        if (FSP_SUCCESS == err)
        {
            opened_mask |= MOTOR_120DEG_HALL_OPENED_HAL_DRIVER;
        }
    }

    /* Open speed cyclic timer module */
    if ((FSP_SUCCESS == err) && (p_cfg->p_timer_instance != NULL))
    {
        err = p_cfg->p_timer_instance->p_api->open(p_cfg->p_timer_instance->p_ctrl, p_cfg->p_timer_instance->p_cfg);
        if (FSP_SUCCESS == err)
        {
            opened_mask |= MOTOR_120DEG_HALL_OPENED_TIMER_CYCLIC;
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
            opened_mask |= MOTOR_120DEG_HALL_OPENED_TIMER_SPEED;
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

    /* Open hall interrupt module */
    if ((FSP_SUCCESS == err) && (p_irq_instance[0] != NULL) && (p_irq_instance[1] != NULL) &&
        (p_irq_instance[2] != NULL))
    {
        for (uint32_t i = 0U; (i < MOTOR_120DEG_HALL_IRQ_COUNT) && (FSP_SUCCESS == err); i++)
        {
            err = p_irq_instance[i]->p_api->open(p_irq_instance[i]->p_ctrl, p_irq_instance[i]->p_cfg);
            if (FSP_SUCCESS == err)
            {
                opened_mask |= (MOTOR_120DEG_HALL_OPENED_IRQ_U << i);
            }
        }

        for (uint32_t i = 0U; (i < MOTOR_120DEG_HALL_IRQ_COUNT) && (FSP_SUCCESS == err); i++)
        {
            err = p_irq_instance[i]->p_api->callbackSet(p_irq_instance[i]->p_ctrl,
                                                        rm_motor_120deg_hall_interrupt,
                                                        p_instance_ctrl,
                                                        NULL);
        }

        for (uint32_t i = 0U; (i < MOTOR_120DEG_HALL_IRQ_COUNT) && (FSP_SUCCESS == err); i++)
        {
            err = p_irq_instance[i]->p_api->enable(p_irq_instance[i]->p_ctrl);
        }
    }

    if (FSP_SUCCESS != err)
    {
        rm_motor_120deg_hall_open_rollback(p_cfg, p_extended_cfg, opened_mask);

        return err;
    }

    /* Mark driver as open */
    p_instance_ctrl->open = MOTOR_120DEG_HALL_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Disables specified motor hall 120 detection module. Implements @ref motor_algorithm_api_t::close.
 *
 * Example:
 * @snippet rm_motor_120deg_hall_fixed_example.c RM_MOTOR_120DEG_HALL_FIXED_Close
 *
 * @param[in,out] p_ctrl            Pointer to the instance control structure.
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Close (motor_algorithm_ctrl_t * const p_ctrl)
{
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    motor_algorithm_cfg_t const            * p_cfg          = p_instance_ctrl->p_cfg;
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    rm_motor_120deg_hall_reset(p_instance_ctrl);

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

    /* close hall interrupt module */
    if ((p_extended_cfg->p_u_hall_irq_instance != NULL) &&
        (p_extended_cfg->p_v_hall_irq_instance != NULL) &&
        (p_extended_cfg->p_w_hall_irq_instance != NULL))
    {
        p_extended_cfg->p_u_hall_irq_instance->p_api->disable(p_extended_cfg->p_u_hall_irq_instance->p_ctrl);
        p_extended_cfg->p_v_hall_irq_instance->p_api->disable(p_extended_cfg->p_v_hall_irq_instance->p_ctrl);
        p_extended_cfg->p_w_hall_irq_instance->p_api->disable(p_extended_cfg->p_w_hall_irq_instance->p_ctrl);
        p_extended_cfg->p_u_hall_irq_instance->p_api->close(p_extended_cfg->p_u_hall_irq_instance->p_ctrl);
        p_extended_cfg->p_v_hall_irq_instance->p_api->close(p_extended_cfg->p_v_hall_irq_instance->p_ctrl);
        p_extended_cfg->p_w_hall_irq_instance->p_api->close(p_extended_cfg->p_w_hall_irq_instance->p_ctrl);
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
 * @snippet rm_motor_120deg_hall_fixed_example.c RM_MOTOR_120DEG_HALL_FIXED_Run
 *
 * @param[in,out] p_ctrl            Pointer to the instance control structure.
 *
 * @retval FSP_SUCCESS              Successfully resetted.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Run (motor_algorithm_ctrl_t * const p_ctrl)
{
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_algorithm_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;
    fsp_err_t err = FSP_SUCCESS;

    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        err = p_cfg->p_motor_hal_driver_instance->p_api->activate(p_cfg->p_motor_hal_driver_instance->p_ctrl);
        MOTOR_120DEG_HALL_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    p_instance_ctrl->signals.active = MOTOR_120DEG_HALL_FIXED_STATUS_ACTIVE;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Stop motor (Stop motor rotation). Implements @ref motor_algorithm_api_t::stop.
 *
 * Example:
 * @snippet rm_motor_120deg_hall_fixed_example.c RM_MOTOR_120DEG_HALL_FIXED_Stop
 *
 * @param[in,out] p_ctrl            Pointer to the instance control structure.
 *
 * @retval FSP_SUCCESS              Successfully resetted.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Stop (motor_algorithm_ctrl_t * const p_ctrl)
{
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_algorithm_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;
    fsp_err_t err = FSP_SUCCESS;

    rm_motor_120deg_hall_reset(p_instance_ctrl);

    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        err = p_cfg->p_motor_hal_driver_instance->p_api->deactivate(p_cfg->p_motor_hal_driver_instance->p_ctrl);
        MOTOR_120DEG_HALL_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    /* Set the flag to wait complete stop */
    p_instance_ctrl->signals.flag_wait_stop = MOTOR_FUNDLIB_FLAG_SET;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of motor hall 120 detection module. Implements @ref motor_algorithm_api_t::reset.
 *
 * Example:
 * @snippet rm_motor_120deg_hall_fixed_example.c RM_MOTOR_120DEG_HALL_FIXED_Reset
 *
 * @param[in,out] p_ctrl            Pointer to the instance control structure.
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Reset (motor_algorithm_ctrl_t * const p_ctrl)
{
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_algorithm_cfg_t const * p_cfg = p_instance_ctrl->p_cfg;
    fsp_err_t err = FSP_SUCCESS;

    rm_motor_120deg_hall_reset(p_instance_ctrl);

    /* reset motor driver access */
    if (p_cfg->p_motor_hal_driver_instance != NULL)
    {
        err = p_cfg->p_motor_hal_driver_instance->p_api->reset(p_cfg->p_motor_hal_driver_instance->p_ctrl);
        MOTOR_120DEG_HALL_ERROR_RETURN(FSP_SUCCESS == err, err);
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Get wait stop flag. Implements @ref motor_api_t::waitStopFlagGet.
 *
 * Example:
 * @snippet rm_motor_120deg_hall_fixed_example.c RM_MOTOR_120DEG_HALL_FIXED_WaitStopFlagGet
 *
 * @param[in]     p_ctrl            Pointer to the instance control structure.
 * @param[out]    p_flag            Pointer to store the wait stop flag.
 *
 * @retval FSP_SUCCESS              Successfully resetted.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_WaitStopFlagGet (motor_algorithm_ctrl_t * const p_ctrl, uint8_t * const p_flag)
{
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_120DEG_HALL_ERROR_RETURN(p_flag != NULL, FSP_ERR_INVALID_ARGUMENT);
#endif

    *p_flag = p_instance_ctrl->signals.flag_wait_stop;

    return FSP_SUCCESS;
}

/********************************************************************************************************************//**
 * @brief ControlModeGet.
 *
 * @param[in]     p_ctrl            Pointer to the instance control structure.
 * @param[out]    p_control_mode    Pointer to store the control mode.
 *
 * @retval FSP_SUCCESS              Successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 ***********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_ControlModeGet (motor_algorithm_ctrl_t * const   p_ctrl,
                                                     motor_algorithm_control_mode_t * p_control_mode)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_control_mode);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get control mode from inner instance */
    *p_control_mode = p_instance_ctrl->signals.control_mode;

    return err;
}

/********************************************************************************************************************//**
 * @brief ControlModeSet.
 *
 * @param[in,out] p_ctrl            Pointer to the instance control structure.
 * @param[in]     control_mode      Control mode to set.
 *
 * @retval FSP_SUCCESS              Successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 ***********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_ControlModeSet (motor_algorithm_ctrl_t * const p_ctrl,
                                                     motor_algorithm_control_mode_t control_mode)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Set control mode to inner instance */
    p_instance_ctrl->signals.control_mode = control_mode;

    return err;
}

/********************************************************************************************************************//**
 * @brief StatusGet.
 *
 * @param[in]     p_ctrl            Pointer to the instance control structure.
 * @param[out]    p_status          Pointer to store the motor status.
 *
 * @retval FSP_SUCCESS              Successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 ***********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_StatusGet (motor_algorithm_ctrl_t * const p_ctrl, uint8_t * const p_status)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    *p_status = p_instance_ctrl->motor_status;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Update the parameters of hall 120 detection module. Implements @ref motor_algorithm_api_t::parameterUpdate
 *
 * Example:
 * @snippet rm_motor_120deg_hall_fixed_example.c RM_MOTOR_120DEG_HALL_FIXED_ParameterUpdate
 *
 * @param[in,out] p_ctrl            Pointer to the instance control structure.
 * @param[in]     p_cfg             Pointer to the configuration structure.
 *
 * @retval FSP_SUCCESS              Successfully data was updated.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT Input parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_ParameterUpdate (motor_algorithm_ctrl_t * const      p_ctrl,
                                                      motor_algorithm_cfg_t const * const p_cfg)
{
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_cfg->p_extend;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    MOTOR_120DEG_HALL_ERROR_RETURN(p_extended_cfg->data.motor_pole_pairs != 0, FSP_ERR_INVALID_ARGUMENT);
    MOTOR_120DEG_HALL_ERROR_RETURN(p_extended_cfg->data.free_run_timer_freq != 0U, FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    p_instance_ctrl->speed_calc_base_hz =
        (int32_t) (p_extended_cfg->data.free_run_timer_freq * MOTOR_120DEG_HALL_HZ_TRANS * MOTOR_120DEG_HALL_HZ_TRANS);

    return FSP_SUCCESS;
}

/********************************************************************************************************************//**
 * @brief ErrorGet.
 *
 * @param[in]     p_ctrl            Pointer to the instance control structure.
 * @param[in,out] p_error_flags     Pointer to the error flags. Detected errors are ORed into this value.
 *
 * @retval FSP_SUCCESS              Successfully.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 * @retval FSP_ERR_INVALID_POINTER  p_error_flags is specified as NULL.
 ***********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_ErrorGet (motor_algorithm_ctrl_t * const p_ctrl, uint32_t * p_error_flags)
{
    fsp_err_t err            = FSP_SUCCESS;
    uint32_t  u4_error_flags = MOTOR_120DEG_HALL_FIXED_ERROR_NONE;

    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_120deg_hall_fixed_instance_ctrl_t *) p_ctrl;

#if MOTOR_120DEG_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_instance_ctrl);
    MOTOR_120DEG_HALL_ERROR_RETURN(MOTOR_120DEG_HALL_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    MOTOR_120DEG_HALL_ERROR_RETURN(p_error_flags != NULL, FSP_ERR_INVALID_POINTER);
#endif

    /* Check errors */
    u4_error_flags  = p_instance_ctrl->signals.error_info;
    *p_error_flags |= u4_error_flags;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Processes the Hall sensor external interrupt.
 *
 * @param[in] p_args Pointer to the external interrupt callback arguments.
 **********************************************************************************************************************/
void rm_motor_120deg_hall_interrupt (external_irq_callback_args_t * p_args)
{
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_hall_fixed_instance_ctrl_t *) p_args->p_context;
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    if (p_instance_ctrl->signals.adc_interrupt_cnt == 0)
    {
        if (MOTOR_FUNDLIB_FLAG_SET != p_instance_ctrl->signals.flag_wait_stop)            /* waiting for motor stop */
        {
            if (MOTOR_120DEG_HALL_FIXED_STATUS_ACTIVE == p_instance_ctrl->signals.active) /* check system mode */
            {
                rm_motor_120deg_hall_pattern_set(p_instance_ctrl);
            }
        }
        else
        {
            p_instance_ctrl->signals.cnt_wait_stop = p_extended_cfg->data.stop_judge_time;
        }

        if (p_instance_ctrl->signals.hall_intr_cnt < (p_extended_cfg->data.hall_wait_cnt + 1))
        {
            p_instance_ctrl->signals.hall_intr_cnt++;
        }

        /* timeout error check */
        if ((MOTOR_120DEG_HALL_FIXED_STATUS_ACTIVE == p_instance_ctrl->signals.active) &&
            (MOTOR_120DEG_HALL_FIXED_RUN_MODE_INIT != p_instance_ctrl->signals.run_mode))

        /* check system & run mode */
        {
            p_instance_ctrl->signals.cnt_timeout = 0; /* timeout counter reset */
        }

        p_instance_ctrl->signals.adc_interrupt_cnt = p_extended_cfg->data.hall_interrupt_mask_value;
    }
}

/*******************************************************************************************************************//**
 * @brief Executes the Hall speed control cyclic process.
 *
 * @param[in] p_args Pointer to the timer callback arguments.
 **********************************************************************************************************************/
void rm_motor_120deg_hall_speed_cyclic (timer_callback_args_t * p_args)
{
    motor_algorithm_instance_t              * p_instance      = (motor_algorithm_instance_t *) p_args->p_context;
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_hall_fixed_instance_ctrl_t *) p_instance->p_ctrl;
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    motor_120deg_hall_fixed_interface_cfg_t * p_outer_cfg =
        (motor_120deg_hall_fixed_interface_cfg_t *) p_extended_cfg->p_motor_interface_cfg;
    motor_algorithm_cfg_t const       * p_cfg             = p_instance->p_cfg;
    motor_hal_driver_instance_t const * p_driver_instance = p_cfg->p_motor_hal_driver_instance;
    uint8_t   u1_temp_flag_offset = 0;
    fsp_err_t driver_err          = FSP_SUCCESS;

    motor_algorithm_callback_args_t temp_args_t;

    if (MOTOR_120DEG_HALL_FIXED_STATUS_ACTIVE == p_instance_ctrl->signals.active)
    {
        /* Speed Control / Position Control main process */
        rm_motor_120deg_hall_trajectory_call(p_instance_ctrl);

        int32_t ref_for_direction = (MOTOR_120DEG_HALL_FIXED_RUN_MODE_DRIVE == p_instance_ctrl->signals.run_mode) ?
                                    p_instance_ctrl->signals.ref_speed_ctrl :
                                    p_instance_ctrl->signals.speed_mech_ref;

        if (ref_for_direction > 0)
        {
            p_instance_ctrl->signals.direction = MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CW;
        }
        else if (ref_for_direction < 0)
        {
            p_instance_ctrl->signals.direction = MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CCW;
        }
        else
        {
            /* keep current direction */
        }

        /* RUN mode state management */
        switch (p_instance_ctrl->signals.run_mode)
        {
            /* Init state */
            case MOTOR_120DEG_HALL_FIXED_RUN_MODE_INIT:
            {
                if (NULL != p_driver_instance)
                {
                    driver_err = p_driver_instance->p_api->flagCurrentOffsetGet(p_driver_instance->p_ctrl,
                                                                                &u1_temp_flag_offset);

                    if (FSP_SUCCESS != driver_err)
                    {
                        p_instance_ctrl->signals.error_info = MOTOR_120DEG_HALL_FIXED_ERROR_UNKNOWN;
                        break;
                    }

                    /* When offset calibration finished & motor stopped, motor control starts. */
                    if ((MOTOR_FUNDLIB_FLAG_SET == u1_temp_flag_offset) &&
                        (MOTOR_FUNDLIB_FLAG_CLEAR == p_instance_ctrl->signals.flag_wait_stop))
                    {
                        p_instance_ctrl->signals.flag_voltage_ref = MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_CONST;
                        rm_motor_120deg_hall_voltage_ref_set(p_instance_ctrl); /* set voltage reference */

                        p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl,
                                                                  p_instance_ctrl->signals.v_ref,
                                                                  p_instance_ctrl->signals.v_ref,
                                                                  p_instance_ctrl->signals.v_ref);

                        rm_motor_120deg_hall_pattern_set(p_instance_ctrl); /* Set voltage pattern */

                        p_instance_ctrl->signals.run_mode = MOTOR_120DEG_HALL_FIXED_RUN_MODE_BOOT;
                    }
                }

                break;
            }

            /* Boot state */
            case MOTOR_120DEG_HALL_FIXED_RUN_MODE_BOOT:
            {
                int32_t min_speed = p_extended_cfg->data.min_speed;

                if (rm_motor_120deg_hall_abs(p_instance_ctrl->signals.speed_mech) >=
                    rm_motor_120deg_hall_abs(min_speed))
                {
                    p_instance_ctrl->signals.run_mode = MOTOR_120DEG_HALL_FIXED_RUN_MODE_DRIVE;

                    /* change to normal(PI) control mode */
                }

                /* set speed reference */
                rm_motor_120deg_hall_speed_ref_set(p_instance_ctrl);

                /* set voltage reference */
                rm_motor_120deg_hall_voltage_ref_set(p_instance_ctrl);

                /* duty calculate */
                if (NULL != p_driver_instance)
                {
                    p_driver_instance->p_api->phaseVoltageSet(p_driver_instance->p_ctrl,
                                                              p_instance_ctrl->signals.v_ref,
                                                              p_instance_ctrl->signals.v_ref,
                                                              p_instance_ctrl->signals.v_ref);
                }

                break;
            }

            /* Normal drive (PI control) state */
            case MOTOR_120DEG_HALL_FIXED_RUN_MODE_DRIVE:
            {
                /* set speed reference */
                rm_motor_120deg_hall_speed_ref_set(p_instance_ctrl);

                /* set voltage reference */
                rm_motor_120deg_hall_voltage_ref_set(p_instance_ctrl);

                /* duty calculate */
                if (NULL != p_driver_instance)
                {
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

        /* Timeout error handling */
        /* check run mode */
        if (MOTOR_120DEG_HALL_FIXED_RUN_MODE_INIT != p_instance_ctrl->signals.run_mode)
        {
            if (p_instance_ctrl->signals.cnt_timeout <= p_extended_cfg->data.timeout_cnt)
            {
                p_instance_ctrl->signals.cnt_timeout++;
            }
        }
        else
        {
            p_instance_ctrl->signals.cnt_timeout = 0;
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
 * @brief Processes callback events from the motor HAL driver.
 *
 * @param[in] p_args Pointer to the motor HAL driver callback arguments.
 **********************************************************************************************************************/
void rm_motor_120deg_hall_driver_callback (motor_hal_driver_callback_args_t * p_args)
{
    motor_algorithm_instance_t              * p_instance      = (motor_algorithm_instance_t *) p_args->p_context;
    motor_120deg_hall_fixed_instance_ctrl_t * p_instance_ctrl =
        (motor_120deg_hall_fixed_instance_ctrl_t *) p_instance->p_ctrl;
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;
    motor_120deg_hall_fixed_interface_cfg_t * p_outer_cfg =
        (motor_120deg_hall_fixed_interface_cfg_t *) p_extended_cfg->p_motor_interface_cfg;
    motor_algorithm_callback_args_t temp_args_t;
    motor_algorithm_cfg_t const   * p_cfg = p_instance->p_cfg;

    switch (p_args->event)
    {
        case MOTOR_HAL_DRIVER_EVENT_CURRENT:
        {
            /* wait motor stop */
            rm_motor_120deg_hall_wait_motorstop(p_instance_ctrl);

            rm_motor_120deg_hall_check_timeout_error(p_instance_ctrl, p_extended_cfg->data.timeout_cnt);

            int32_t temp_speed = 0;
            motor_hal_driver_current_dataset_t current_dataset;

            current_dataset.i_u  = 0;
            current_dataset.i_v  = 0;
            current_dataset.i_w  = 0;
            current_dataset.v_dc = 0;

            if (p_instance != NULL)
            {
                if (p_instance_ctrl->signals.direction == MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CW)
                {
                    temp_speed = p_instance_ctrl->signals.speed_mech;
                }
                else
                {
                    temp_speed = (-p_instance_ctrl->signals.speed_mech);
                }

                if (p_cfg->p_motor_hal_driver_instance != NULL)
                {
                    p_cfg->p_motor_hal_driver_instance->p_api->currentGet(p_cfg->p_motor_hal_driver_instance->p_ctrl,
                                                                          &current_dataset);
                }
            }

            p_instance_ctrl->signals.error_info = (uint32_t) rm_motor_120deg_hall_error_check(p_instance_ctrl,
                                                                                              current_dataset.i_u,
                                                                                              current_dataset.i_v,
                                                                                              current_dataset.i_w,
                                                                                              current_dataset.v_dc,
                                                                                              temp_speed);
            if (p_instance_ctrl->signals.error_info != MOTOR_120DEG_HALL_FIXED_ERROR_NONE)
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

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }
}

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_MOTOR_120DEG_HALL_FIXED)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_reset
 * Description   : Resets driver variables
 * Arguments     : p_ctrl - The pointer to the motor 120 driver instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_reset (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl)
{
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;
    uint8_t u8_loop_cnt;

    p_ctrl->signals.speed_mech_ref = 0;
    p_ctrl->signals.speed_mech     = 0;

    p_ctrl->signals.error_info         = MOTOR_120DEG_HALL_FIXED_ERROR_NONE;
    p_ctrl->signals.active             = MOTOR_120DEG_HALL_FIXED_STATUS_INACTIVE;
    p_ctrl->signals.run_mode           = MOTOR_120DEG_HALL_FIXED_RUN_MODE_INIT;
    p_ctrl->signals.timeout_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_ctrl->signals.pattern_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;

    p_ctrl->signals.direction          = MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CW;
    p_ctrl->signals.v_ref              = 0;
    p_ctrl->signals.ref_speed_ctrl     = 0;
    p_ctrl->signals.cnt_speed_pi       = 0U;
    p_ctrl->signals.flag_wait_stop     = MOTOR_FUNDLIB_FLAG_CLEAR;
    p_ctrl->signals.v_pattern          = MOTOR_HAL_DRIVER_PHASE_PATTERN_ERROR;
    p_ctrl->signals.flag_speed_ref     = MOTOR_120DEG_HALL_FIXED_SPEED_REF_ZERO_CONST;
    p_ctrl->signals.flag_voltage_ref   = MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_ZERO_CONST;
    p_ctrl->signals.cnt_timeout        = 0U;
    p_ctrl->signals.hall_timer_cnt     = 0U;
    p_ctrl->signals.pre_hall_timer_cnt = 0U;
    p_ctrl->signals.timer_cnt_ave      = 0U;

    for (u8_loop_cnt = 0; u8_loop_cnt < MOTOR_120DEG_HALL_TIMES; u8_loop_cnt++)
    {
        p_ctrl->signals.timer_cnt_buf[u8_loop_cnt] = 0U;
    }

    p_ctrl->signals.timer_cnt_num = 0U;
    p_ctrl->signals.cnt_wait_stop = p_extended_cfg->data.stop_judge_time;

    p_ctrl->signals.pi_speed_err = 0;
    p_ctrl->signals.pi_i_term    = 0;

    p_ctrl->signals.hall_intr_cnt = 0U;

    p_ctrl->signals.adc_interrupt_cnt = 0U;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_open_rollback
 * Description   : Closes modules opened during a failed Open operation
 * Arguments     : p_cfg - Module configuration,
 *               : p_extended_cfg - Module extended configuration,
 *               : opened_mask - Successfully opened module mask,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_open_rollback (motor_algorithm_cfg_t const                  * p_cfg,
                                                motor_120deg_hall_fixed_extended_cfg_t * const p_extended_cfg,
                                                uint32_t                                       opened_mask)
{
    external_irq_instance_t const * const p_irq_instance[MOTOR_120DEG_HALL_IRQ_COUNT] =
    {
        p_extended_cfg->p_u_hall_irq_instance,
        p_extended_cfg->p_v_hall_irq_instance,
        p_extended_cfg->p_w_hall_irq_instance
    };

    for (uint32_t i = MOTOR_120DEG_HALL_IRQ_COUNT; i > 0U; i--)
    {
        uint32_t irq_mask = MOTOR_120DEG_HALL_OPENED_IRQ_U << (i - 1U);

        if (0U != (opened_mask & irq_mask))
        {
            (void) p_irq_instance[i - 1U]->p_api->disable(p_irq_instance[i - 1U]->p_ctrl);
            (void) p_irq_instance[i - 1U]->p_api->close(p_irq_instance[i - 1U]->p_ctrl);
        }
    }

    if (0U != (opened_mask & MOTOR_120DEG_HALL_OPENED_TIMER_SPEED))
    {
        (void) p_extended_cfg->p_timer_instance_speed_calc->p_api->close(
            p_extended_cfg->p_timer_instance_speed_calc->p_ctrl);
    }

    if (0U != (opened_mask & MOTOR_120DEG_HALL_OPENED_TIMER_CYCLIC))
    {
        (void) p_cfg->p_timer_instance->p_api->close(p_cfg->p_timer_instance->p_ctrl);
    }

    if (0U != (opened_mask & MOTOR_120DEG_HALL_OPENED_HAL_DRIVER))
    {
        (void) p_cfg->p_motor_hal_driver_instance->p_api->close(p_cfg->p_motor_hal_driver_instance->p_ctrl);
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_speed_calc
 * Description   : Calculate motor speed
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_speed_calc (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl)
{
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    uint32_t       u4_temp           = 0U;
    int32_t        s4_temp_speed_q15 = 0;
    timer_status_t gpt_timer_status;
    gpt_timer_status.counter = 0U;

    if (p_extended_cfg->p_timer_instance_speed_calc != NULL)
    {
        /* get value of timer counter */
        p_extended_cfg->p_timer_instance_speed_calc->p_api->statusGet(
            p_extended_cfg->p_timer_instance_speed_calc->p_ctrl,
            &gpt_timer_status);
        p_ctrl->signals.hall_timer_cnt = gpt_timer_status.counter;

        if (TIMER_DIRECTION_UP == p_ctrl->timer_direction)
        {
            if (p_ctrl->signals.pre_hall_timer_cnt != 0)
            {
                if (p_ctrl->signals.hall_timer_cnt >= p_ctrl->signals.pre_hall_timer_cnt)
                {
                    u4_temp = (p_ctrl->signals.hall_timer_cnt - p_ctrl->signals.pre_hall_timer_cnt);

                    /* calculate timer count in 60 degrees */
                }
                else
                {
                    u4_temp = ((p_extended_cfg->p_timer_instance_speed_calc->p_cfg->period_counts - 1) -
                               p_ctrl->signals.pre_hall_timer_cnt) + p_ctrl->signals.hall_timer_cnt;
                }
            }
            else
            {
                u4_temp = p_ctrl->signals.hall_timer_cnt;
            }
        }
        else
        {
            if (p_ctrl->signals.pre_hall_timer_cnt != 0)
            {
                if (p_ctrl->signals.hall_timer_cnt <= p_ctrl->signals.pre_hall_timer_cnt)
                {
                    u4_temp = (p_ctrl->signals.pre_hall_timer_cnt - p_ctrl->signals.hall_timer_cnt);

                    /* calculate timer count in 60 degrees */
                }
                else
                {
                    u4_temp = ((p_extended_cfg->p_timer_instance_speed_calc->p_cfg->period_counts - 1) -
                               p_ctrl->signals.hall_timer_cnt) + p_ctrl->signals.pre_hall_timer_cnt;
                }
            }
            else
            {
                u4_temp = p_ctrl->signals.hall_timer_cnt;
            }
        }
    }

    /* average 6 times of motor speed timer */
    p_ctrl->signals.timer_cnt_ave -= (int32_t) p_ctrl->signals.timer_cnt_buf[p_ctrl->signals.timer_cnt_num];
    p_ctrl->signals.timer_cnt_buf[p_ctrl->signals.timer_cnt_num] = u4_temp;
    p_ctrl->signals.timer_cnt_ave += (int32_t) u4_temp;

    p_ctrl->signals.timer_cnt_num++;
    if (p_ctrl->signals.timer_cnt_num >= MOTOR_120DEG_HALL_TIMES)
    {
        p_ctrl->signals.timer_cnt_num = 0;
    }

    /* calculate motor speed */
    /* check start calculation */
    if ((MOTOR_120DEG_HALL_FIXED_RUN_MODE_INIT != p_ctrl->signals.run_mode) &&
        (p_ctrl->signals.hall_intr_cnt > p_extended_cfg->data.hall_wait_cnt))
    {
        /* Avoid zero divide */
        if ((p_ctrl->signals.timer_cnt_ave != 0) && (p_extended_cfg->data.motor_pole_pairs > 0) &&
            (p_extended_cfg->data.max_speed > 0))
        {
            s4_temp_speed_q15 =
                (int32_t) ((MOTOR_120DEG_HALL_SECONDS_PER_MINUTE *
                            ((uint32_t) p_ctrl->speed_calc_base_hz / (uint32_t) p_ctrl->signals.timer_cnt_ave) *
                            (1U << 15)) / (uint32_t) p_extended_cfg->data.max_speed /
                           (uint32_t) p_extended_cfg->data.motor_pole_pairs);
        }
        else
        {
            s4_temp_speed_q15 = 0;
        }

        if (p_ctrl->signals.direction == MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CCW)
        {
            s4_temp_speed_q15 = -s4_temp_speed_q15;
        }
    }
    else
    {
        s4_temp_speed_q15 = 0;
    }

    p_ctrl->signals.speed_mech         = s4_temp_speed_q15;
    p_ctrl->signals.pre_hall_timer_cnt = p_ctrl->signals.hall_timer_cnt; /* keep timer counter value */
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_wait_motorstop
 * Description   : Wait for motor stop. A zero count completes the wait on the next eligible callback.
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_wait_motorstop (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl)
{
    /* wait motor stop */
    if (MOTOR_FUNDLIB_FLAG_SET == p_ctrl->signals.flag_wait_stop) /* waiting for motor stop */
    {
        /* Waiting for motor stop */
        if (0U != p_ctrl->speed_calc_base_hz)
        {
            if (p_ctrl->signals.cnt_wait_stop > 1U)
            {
                p_ctrl->signals.cnt_wait_stop--;
            }
            else
            {
                p_ctrl->signals.cnt_wait_stop  = 0U;
                p_ctrl->signals.flag_wait_stop = MOTOR_FUNDLIB_FLAG_CLEAR;
            }
        }
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_pattern_set
 * Description   : Set voltage pattern
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 *               : u1_signal - voltage pattern
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_pattern_set (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl)
{
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;
    motor_hal_driver_instance_t const * p_driver_instance = p_ctrl->p_cfg->p_motor_hal_driver_instance;

    uint32_t u4_temp_level;
    uint8_t  u1_signal = 0x00;

    rm_motor_120deg_hall_speed_calc(p_ctrl);

    /* Get/save the current state of interrupts */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* get hall signal */
    u4_temp_level = R_BSP_PinRead(p_extended_cfg->data.port_hall_sensor_u);
    u1_signal     = (uint8_t) (u4_temp_level << 2);
    u4_temp_level = R_BSP_PinRead(p_extended_cfg->data.port_hall_sensor_v);
    u1_signal    |= (uint8_t) (u4_temp_level << 1);
    u4_temp_level = R_BSP_PinRead(p_extended_cfg->data.port_hall_sensor_w);
    u1_signal    |= (uint8_t) u4_temp_level;

    /* set voltage pattern */
    if (MOTOR_120DEG_HALL_FIXED_CONDUCTION_TYPE_FIRST60 == p_extended_cfg->data.conduction_type)
    {
        /* First 60 degree PWM */
        rm_motor_120deg_hall_pattern_first60(p_ctrl, u1_signal);
    }
    else
    {
        /* Complementary first 60 degree PWM */
        rm_motor_120deg_hall_pattern_first60_comp(p_ctrl, u1_signal);
    }

    if (MOTOR_HAL_DRIVER_PHASE_PATTERN_ERROR == p_ctrl->signals.v_pattern)
    {
        p_ctrl->signals.pattern_error_flag = MOTOR_FUNDLIB_FLAG_SET;
    }
    else
    {
        p_ctrl->signals.pattern_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    }

    if (MOTOR_120DEG_HALL_FIXED_STATUS_ACTIVE == p_ctrl->signals.active) /* check system mode */
    {
        if (NULL != p_driver_instance)
        {
            p_driver_instance->p_api->phasePatternSet(p_driver_instance->p_ctrl, p_ctrl->signals.v_pattern);
        }
    }

    /* Restore the interrupt state */
    FSP_CRITICAL_SECTION_EXIT;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_pattern_first60
 * Description   : Set voltage pattern first 60 degree PWM
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 *               : u1_signal - voltage pattern
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_pattern_first60 (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl, uint8_t u1_signal)
{
    /* set voltage pattern */
    if (MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CW == p_ctrl->signals.direction) /* check rotational direction */
    {
        switch (u1_signal)
        {
            case MOTOR_120DEG_HALL_PATTERN_CW_W_V:                                  /* from W phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_ON_VN_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_U_V: /* from U phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_PWM_VN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_U_W: /* from U phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_ON_WN_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_V_W: /* from V phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_PWM_WN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_V_U: /* from V phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_ON_UN_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_W_U: /* from W phase to U phase */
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
    else if (MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CCW == p_ctrl->signals.direction)
    {
        /* check rotational direction */
        switch (u1_signal)
        {
            case MOTOR_120DEG_HALL_PATTERN_CCW_W_V: /* from W phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_PWM_VN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_W_U: /* from W phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_ON_UN_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_V_U: /* from V phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_PWM_UN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_V_W: /* from V phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_ON_WN_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_U_W: /* from U phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_PWM_WN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_U_V: /* from U phase to V phase */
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
 * Function Name : rm_motor_120deg_hall_pattern_first60_comp
 * Description   : Set voltage pattern first 60 degree PWM
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 *               : u1_signal - voltage pattern
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_pattern_first60_comp (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl,
                                                       uint8_t                                   u1_signal)
{
    /* set voltage pattern */
    if (MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CW == p_ctrl->signals.direction) /* check rotational direction */
    {
        switch (u1_signal)
        {
            case MOTOR_120DEG_HALL_PATTERN_CW_W_V:                                  /* from W phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_ON_V_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_U_V: /* from U phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_U_PWM_VN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_U_W: /* from U phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_UP_ON_W_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_V_W: /* from V phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_V_PWM_WN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_V_U: /* from V phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_ON_U_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CW_W_U: /* from W phase to U phase */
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
    else if (MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CCW == p_ctrl->signals.direction)
    {
        /* check rotational direction */
        switch (u1_signal)
        {
            case MOTOR_120DEG_HALL_PATTERN_CCW_W_V: /* from W phase to V phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_W_PWM_VN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_W_U: /* from W phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_WP_ON_U_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_V_U: /* from V phase to U phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_V_PWM_UN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_V_W: /* from V phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_VP_ON_W_PWM;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_U_W: /* from U phase to W phase */
            {
                p_ctrl->signals.v_pattern = MOTOR_HAL_DRIVER_PHASE_PATTERN_U_PWM_WN_ON;
                break;
            }

            case MOTOR_120DEG_HALL_PATTERN_CCW_U_V: /* from U phase to V phase */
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
 * Function Name : rm_motor_120deg_hall_speed_ref_set
 * Description   : Set speed reference
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_speed_ref_set (motor_120deg_hall_fixed_instance_ctrl_t * const p_ctrl)
{
    int32_t ref_speed_ctrl_q15_buff;
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    ref_speed_ctrl_q15_buff = p_ctrl->signals.ref_speed_ctrl;

    switch (p_ctrl->signals.flag_speed_ref)
    {
        case MOTOR_120DEG_HALL_FIXED_SPEED_REF_ZERO_CONST:
        {
            if (MOTOR_120DEG_HALL_FIXED_RUN_MODE_DRIVE == p_ctrl->signals.run_mode)
            {
                /* Set PI control parameter for start */
                ref_speed_ctrl_q15_buff        = p_ctrl->signals.speed_mech;
                p_ctrl->signals.flag_speed_ref = MOTOR_120DEG_HALL_FIXED_SPEED_REF_CHANGE;
            }

            break;
        }

        case MOTOR_120DEG_HALL_FIXED_SPEED_REF_CHANGE:
        {
            int32_t limit      = p_extended_cfg->data.speed_mech_change_limit;
            int64_t difference = (int64_t) p_ctrl->signals.speed_mech_ref - ref_speed_ctrl_q15_buff;

            if (difference > limit)
            {
                ref_speed_ctrl_q15_buff += limit;
            }
            else if (difference < -(int64_t) limit)
            {
                ref_speed_ctrl_q15_buff -= limit;
            }
            else
            {
                ref_speed_ctrl_q15_buff = p_ctrl->signals.speed_mech_ref;
            }

            break;
        }

        default:
        {
            /* Do nothing */
            break;
        }
    }

    p_ctrl->signals.ref_speed_ctrl = ref_speed_ctrl_q15_buff;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_voltage_ref_set
 * Description   : Set voltage reference
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_voltage_ref_set (motor_120deg_hall_fixed_instance_ctrl_t * const p_ctrl)
{
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    switch (p_ctrl->signals.flag_voltage_ref)
    {
        case MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_CONST:
        {
            /* Set start reference voltage(constant) */
            p_ctrl->signals.v_ref = p_extended_cfg->data.start_v_ref;

            if (MOTOR_120DEG_HALL_FIXED_RUN_MODE_DRIVE == p_ctrl->signals.run_mode)
            {
                /* Set PI control parameter for start */
                p_ctrl->signals.pi_i_term = p_extended_cfg->data.start_v_ref;

                /* State update */
                p_ctrl->signals.flag_voltage_ref = MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_PI_OUTPUT;
            }

            break;
        }

        case MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_PI_OUTPUT:
        {
            /* PI control */
            p_ctrl->signals.cnt_speed_pi++;
            if (p_extended_cfg->data.speed_pi_decimation < p_ctrl->signals.cnt_speed_pi)
            /* check PI period  */
            {
                p_ctrl->signals.cnt_speed_pi = 0;

                int32_t speed_err_q15 = rm_motor_120deg_hall_abs(p_ctrl->signals.ref_speed_ctrl) -
                                        rm_motor_120deg_hall_abs(p_ctrl->signals.speed_mech);
                p_ctrl->signals.pi_speed_err = (int32_t) ((int64_t) speed_err_q15 * MOTOR_120DEG_HALL_Q13);

                /* PU base uses f4_max_drive_v as 1.0 pu */
                int32_t pi_voltage_q28 = rm_motor_120deg_hall_pi_ctrl_q28(p_ctrl);

                /* limit voltage */
                if (pi_voltage_q28 > p_extended_cfg->data.drive_v_ref_max)
                {
                    p_ctrl->signals.v_ref = p_extended_cfg->data.drive_v_ref_max;
                }
                else if (pi_voltage_q28 < p_extended_cfg->data.drive_v_ref_min)
                {
                    p_ctrl->signals.v_ref = p_extended_cfg->data.drive_v_ref_min;
                }
                else
                {
                    p_ctrl->signals.v_ref = pi_voltage_q28;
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
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_pi_ctrl_q28
 * Description   : PI control (fixed point, q28)
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 * Return Value  : PI control output value [q28 pu]
 **********************************************************************************************************************/
static int32_t rm_motor_120deg_hall_pi_ctrl_q28 (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl)
{
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    int32_t s4_err_q28 = p_ctrl->signals.pi_speed_err;
    int32_t s4_kp_q28  = p_extended_cfg->data.pi_ctrl_kp;
    int32_t s4_ki_q28  = p_extended_cfg->data.pi_ctrl_ki;
    int32_t s4_ilimit_q28;
    int32_t s4_refp_q28;
    int32_t s4_refi_q28;
    int32_t integral_delta_q28;

    s4_ilimit_q28 = p_extended_cfg->data.pi_ctrl_ilimit;

    s4_refp_q28        = (s4_err_q28 / MOTOR_120DEG_HALL_Q13) * (s4_kp_q28 / MOTOR_120DEG_HALL_Q15);
    integral_delta_q28 = (s4_err_q28 / MOTOR_120DEG_HALL_Q13) * (s4_ki_q28 / MOTOR_120DEG_HALL_Q15);
    int32_t integral_candidate_q28 = rm_motor_120deg_hall_add_saturate(p_ctrl->signals.pi_i_term, integral_delta_q28);

    if (integral_candidate_q28 > s4_ilimit_q28)
    {
        s4_refi_q28 = s4_ilimit_q28;
    }
    else if (integral_candidate_q28 < -s4_ilimit_q28)
    {
        s4_refi_q28 = -s4_ilimit_q28;
    }
    else
    {
        s4_refi_q28 = integral_candidate_q28;
    }

    int32_t voltage_candidate_q28 = rm_motor_120deg_hall_add_saturate(s4_refp_q28, s4_refi_q28);

    /* Block integration further into output saturation, but allow recovery. */
    if (!(((voltage_candidate_q28 < p_extended_cfg->data.drive_v_ref_min) && (integral_delta_q28 < 0)) ||
          ((voltage_candidate_q28 > p_extended_cfg->data.drive_v_ref_max) && (integral_delta_q28 > 0))))
    {
        p_ctrl->signals.pi_i_term = s4_refi_q28;
    }

    return rm_motor_120deg_hall_add_saturate(s4_refp_q28, p_ctrl->signals.pi_i_term);
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_abs
 * Description   : Absolute value
 * Arguments     : value - Input value
 * Return Value  : Absolute value
 **********************************************************************************************************************/
static int32_t rm_motor_120deg_hall_abs (int32_t value)
{
    if (value >= 0)
    {
        return value;
    }

    if (value == INT32_MIN)
    {
        return INT32_MAX;
    }

    return -value;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_add_saturate
 * Description   : Add two signed 32-bit values with saturation
 * Arguments     : lhs - Left-hand side operand
 *                 rhs - Right-hand side operand
 * Return Value  : Saturated sum of lhs and rhs
 **********************************************************************************************************************/
static int32_t rm_motor_120deg_hall_add_saturate (int32_t lhs, int32_t rhs)
{
    if ((rhs > 0) && (lhs > INT32_MAX - rhs))
    {
        return INT32_MAX;
    }

    if ((rhs < 0) && (lhs < INT32_MIN - rhs))
    {
        return INT32_MIN;
    }

    return lhs + rhs;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_check_timeout_error
 * Description   : Check timeout error
 * Arguments     : p_ctrl - The pointer to the motor 120 driver module instance,
 *               : u2_timeout_limit - Hall timeout error detection time,
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_check_timeout_error (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl,
                                                      uint32_t                                  u4_timeout_limit)
{
    if (p_ctrl->signals.cnt_timeout > u4_timeout_limit)
    {
        p_ctrl->signals.timeout_error_flag = MOTOR_FUNDLIB_FLAG_SET; /* hall timeout error */
    }
    else
    {
        p_ctrl->signals.timeout_error_flag = MOTOR_FUNDLIB_FLAG_CLEAR;
    }
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_error_check
 * Description   : Checks the errors
 * Arguments     : p_ctrl - Pointer to motor control structure
 *               : f_iu  - U Phase current
 *               : f_iv  - V Phase current
 *               : f_iw  - W Phase current
 *               : f_vdc - Main line voltage
 *               : f_speed - Motor rotational speed [rpm]
 * Return Value  : Detected error information
 **********************************************************************************************************************/
static uint16_t rm_motor_120deg_hall_error_check (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl,
                                                  int32_t                                   f_iu,
                                                  int32_t                                   f_iv,
                                                  int32_t                                   f_iw,
                                                  int32_t                                   f_vdc,
                                                  int32_t                                   f_speed)
{
    uint16_t error_flags = 0U;
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_ctrl->p_cfg->p_extend;

    (void) f_speed;

    /* Over current error check */
    if ((labs(f_iu) > p_extended_cfg->data.overcurrent_limit) ||
        (labs(f_iv) > p_extended_cfg->data.overcurrent_limit) ||
        (labs(f_iw) > p_extended_cfg->data.overcurrent_limit))
    {
        error_flags |= MOTOR_120DEG_HALL_FIXED_ERROR_OVER_CURRENT_SW;
    }

    /* Over voltage error check */
    if (f_vdc > p_extended_cfg->data.overvoltage_limit)
    {
        error_flags |= MOTOR_120DEG_HALL_FIXED_ERROR_OVER_VOLTAGE;
    }

    /* Low voltage error check */
    if (f_vdc < p_extended_cfg->data.lowvoltage_limit)
    {
        error_flags |= MOTOR_120DEG_HALL_FIXED_ERROR_LOW_VOLTAGE;
    }

    /* Over speed error check */
    if (MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_PI_OUTPUT == p_ctrl->signals.flag_voltage_ref)
    {
        int32_t speed_abs_q15     = abs(p_ctrl->signals.speed_mech);
        int32_t overspeed_abs_q15 = abs(p_extended_cfg->data.overspeed_limit);

        if ((overspeed_abs_q15 > 0) && (speed_abs_q15 > overspeed_abs_q15))
        {
            error_flags |= MOTOR_120DEG_HALL_FIXED_ERROR_OVER_SPEED;
        }
    }

    /* timeout error check (undetected zerocross) */
    if (MOTOR_FUNDLIB_FLAG_SET == p_ctrl->signals.timeout_error_flag)
    {
        error_flags |= MOTOR_120DEG_HALL_FIXED_ERROR_HALL_TIMEOUT;
    }

    /* Bemf/Hall pattern error check */
    if (MOTOR_FUNDLIB_FLAG_SET == p_ctrl->signals.pattern_error_flag)
    {
        error_flags |= MOTOR_120DEG_HALL_FIXED_ERROR_HALL_PATTERN;
    }

    return error_flags;
}

/***********************************************************************************************************************
 * Function Name : rm_motor_120deg_hall_trajectory_call
 * Description   : Calls trajectory callback to update speed reference
 * Arguments     : p_ctrl - Pointer to outer control instance
 * Return Value  : None
 **********************************************************************************************************************/
static void rm_motor_120deg_hall_trajectory_call (motor_120deg_hall_fixed_instance_ctrl_t * p_ctrl)
{
    motor_algorithm_cfg_t * p_cfg = (motor_algorithm_cfg_t *) p_ctrl->p_cfg;
    motor_120deg_hall_fixed_extended_cfg_t * p_extended_cfg =
        (motor_120deg_hall_fixed_extended_cfg_t *) p_cfg->p_extend;
    motor_120deg_hall_fixed_interface_cfg_t * p_interface_cfg =
        (motor_120deg_hall_fixed_interface_cfg_t *) p_extended_cfg->p_motor_interface_cfg;
    motor_algorithm_callback_args_t temp_args_t;
    float speed_ref_rpm = 0.0F;
    float speed_rpm     = 0.0F;

    /* Check if trajectory callback is registered */
    if ((NULL != p_extended_cfg->p_callback) && (p_extended_cfg->data.max_speed > 0))
    {
        speed_ref_rpm = (float) ((p_ctrl->signals.speed_mech_ref * p_extended_cfg->data.max_speed) /
                                 MOTOR_120DEG_HALL_Q15);
        speed_rpm = (float) ((p_ctrl->signals.speed_mech * p_extended_cfg->data.max_speed) /
                             MOTOR_120DEG_HALL_Q15);

        /* Call trajectory callback to update speed reference */
        temp_args_t.event                = MOTOR_ALGORITHM_EVENT_TRAJECTORY;
        temp_args_t.p_context            = p_interface_cfg->p_context;
        temp_args_t.p_speed_mech_ref_rpm = &speed_ref_rpm;
        temp_args_t.p_speed_mech_rpm     = &speed_rpm;
        (p_extended_cfg->p_callback)(&temp_args_t); /* rm_motor_control_callback */

        /* Update the reference speed with trajectory output */
        p_ctrl->signals.speed_mech_ref = (((int32_t) speed_ref_rpm * MOTOR_120DEG_HALL_Q15) /
                                          p_extended_cfg->data.max_speed);
    }
}
