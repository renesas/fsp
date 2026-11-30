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
#include <stdio.h>
#include "rm_motor_sensor_hall_fixed.h"
#include "rm_motor_mc_lib.h"
#include "rm_motor_sensor_hall_fixed_cfg.h"
#include "rm_motor_sensor_api.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_pu_scale.h"
#include "rm_motor_sensor_hall_pu_bind.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

#define     MOTOR_SENSOR_HALL_FIXED_OPEN    (0X484C4658UL) /* "HLFX" */

#ifndef MOTOR_SENSOR_HALL_ERROR_RETURN

 #define MOTOR_SENSOR_HALL_ERROR_RETURN(a, err)    FSP_ERROR_RETURN((a), (err))
#endif

#define     MOTOR_SENSOR_HALL_U_SHIFT                  (2)
#define     MOTOR_SENSOR_HALL_V_SHIFT                  (1)
#define     MOTOR_SENSOR_HALL_CALCULATE_KHZ            (1000.0F)
#define     MOTOR_SENSOR_HALL_CALCULATE_MSEC           (1000.0F)
#define     MOTOR_SENSOR_HALL_FLAG_SET                 (1)
#define     MOTOR_SENSOR_HALL_FLAG_CLEAR               (0)

#define     MOTOR_SENSOR_HALL_HALL_SIGNAL_NUMBER       (6)
#define     MOTOR_SENSOR_HALL_360DEGREE_Q              (g_motor_sensor_hall_360degree_q)
#define     MOTOR_SENSOR_HALL_60DEGREE_Q               (g_motor_sensor_hall_60degree_q)
#define     MOTOR_SENSOR_HALL_30DEGREE_Q               (g_motor_sensor_hall_30degree_q)
#define     MOTOR_SENSOR_HALL_DEGREE_STEP_Q            (g_motor_sensor_hall_degree_step_q)
#define     MOTOR_SENSOR_HALL_MIX_ONE_Q                CCAL_1(MTR_Q_ANGLE)

/* Speed-mixing ratio: integer part by one 32-bit divide, fraction by restoring division (no 64-bit math).
 * The ratio saturates at INT32_MAX (~8.0 in Q28), which is above every clamp point in the weight formula. */
#define     MOTOR_SENSOR_HALL_MIX_RATIO_FRAC_BITS      (16)
#define     MOTOR_SENSOR_HALL_MIX_RATIO_INT_MAX        (INT32_MAX >> MTR_Q_ANGLE)

#define     MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT        (13)
#define     MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT_AVG    (15)
#define     MOTOR_SENSOR_HALL_MIN_EDGE_COUNTS          (2U)

/* Id/Iq state */
#define     MOTOR_SENSOR_HALL_ID_STATE_DEFAULT         (3)
#define     MOTOR_SENSOR_HALL_IQ_STATE_DEFAULT         (1)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

static ccal_num_t rm_motor_sensor_hall_clamp01(ccal_num_t input);
static ccal_num_t rm_motor_sensor_hall_mix_ratio(ccal_num_t numerator, ccal_num_t denominator);
static ccal_num_t rm_motor_sensor_hall_speed_mixed_calc(motor_sensor_ctrl_t * const p_ctrl,
                                                        ccal_num_t                  speed_fast,
                                                        ccal_num_t                  speed_precision);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/
static const ccal_num_t g_motor_sensor_hall_360degree_q   = 1686629760;
static const ccal_num_t g_motor_sensor_hall_60degree_q    = 281104960;
static const ccal_num_t g_motor_sensor_hall_30degree_q    = 140552480;
static const ccal_num_t g_motor_sensor_hall_degree_step_q = 281104960;

/***********************************************************************************************************************
 * Global variables
 **********************************************************************************************************************/
const motor_sensor_api_t g_motor_sensor_on_motor_sensor_hall_fixed =
{
    .open             = RM_MOTOR_SENSOR_HALL_FIXED_Open,
    .close            = RM_MOTOR_SENSOR_HALL_FIXED_Close,
    .reset            = RM_MOTOR_SENSOR_HALL_FIXED_Reset,
    .parameterUpdate  = RM_MOTOR_SENSOR_HALL_FIXED_ParameterUpdate,
    .angleSpeedInit   = RM_MOTOR_SENSOR_HALL_FIXED_AngleSpeedInit,
    .angleSpeedCalc   = RM_MOTOR_SENSOR_HALL_FIXED_AngleSpeedCalc,
    .positionSpeedGet = RM_MOTOR_SENSOR_HALL_FIXED_PositionSpeedGet,
};

/*******************************************************************************************************************//**
 * @addtogroup RM_MOTOR_SENSOR_HALL_FIXED
 * @{
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Opens and configures the Angle Estimation module. Implements
 * @ref motor_sensor_api_t::open.
 *
 * Example:
 * @snippet rm_motor_sensor_hall_fixed_example.c RM_MOTOR_SENSOR_HALL_FIXED_Open
 *
 * @retval FSP_SUCCESS              MTR_ANGL_EST successfully configured.
 * @retval FSP_ERR_ASSERTION        Null pointer, or one or more configuration options is invalid.
 * @retval FSP_ERR_ALREADY_OPEN     Module is already open.  This module can only be opened once.
 * @retval FSP_ERR_INVALID_ARGUMENT Configuration parameter error.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_HALL_FIXED_Open (motor_sensor_ctrl_t * const p_ctrl, motor_sensor_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ASSERT(p_cfg != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_HALL_FIXED_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
    FSP_ERROR_RETURN(NULL != p_cfg->p_extend, FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(0U < ((motor_sensor_hall_fixed_extended_cfg_t *) p_cfg->p_extend)->default_counts,
                     FSP_ERR_INVALID_ARGUMENT);
#endif

    p_instance_ctrl->p_cfg = p_cfg;

    /* Mark driver as open */
    p_instance_ctrl->signals.angle_el = CCAL_ZERO;
    p_instance_ctrl->open             = MOTOR_SENSOR_HALL_FIXED_OPEN;

    p_instance_ctrl->to_inner.mode_sensor       = MOTOR_CTRLMODE_DEFAULT;
    p_instance_ctrl->signals.state_id_ref       = MOTOR_SENSOR_HALL_ID_STATE_DEFAULT;
    p_instance_ctrl->signals.state_iq_ref       = MOTOR_SENSOR_HALL_IQ_STATE_DEFAULT;
    p_instance_ctrl->signals.hall_signal_status = MOTOR_SENSOR_HALL_FIXED_SIGNAL_STATUS_INITIAL;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Disables specified Angle Estimation module. Implements @ref motor_sensor_api_t::close.
 *
 * Example:
 * @snippet rm_motor_sensor_hall_fixed_example.c RM_MOTOR_SENSOR_HALL_FIXED_Close
 *
 * @retval FSP_SUCCESS              Successfully closed.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_HALL_FIXED_Close (motor_sensor_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_HALL_FIXED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * @brief Reset variables of Angle Estimation module. Implements @ref motor_sensor_api_t::reset
 *
 * Example:
 * @snippet rm_motor_sensor_hall_fixed_example.c RM_MOTOR_SENSOR_HALL_FIXED_Reset
 *
 * @retval FSP_SUCCESS              Successfully reset.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_HALL_FIXED_Reset (motor_sensor_ctrl_t * const p_ctrl)
{
    uint8_t   i;
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_HALL_FIXED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Reset valid period tracking for correct first-revolution speed calculation */
    p_instance_ctrl->signals.hall_signal_count              = 0U;
    p_instance_ctrl->signals.period_counter                 = 0U;
    p_instance_ctrl->signals.carrier_count                  = 0U;
    p_instance_ctrl->signals.last_hall_signal               = 0U;
    p_instance_ctrl->signals.hall_signal                    = 0U;
    p_instance_ctrl->signals.hall_signal_status             = MOTOR_SENSOR_HALL_FIXED_SIGNAL_STATUS_INITIAL;
    p_instance_ctrl->signals.direction                      = MOTOR_SENSOR_HALL_FIXED_DIRECTION_CW;
    p_instance_ctrl->signals.last_direction                 = MOTOR_SENSOR_HALL_FIXED_DIRECTION_CW;
    p_instance_ctrl->signals.calculated_speed_el            = CCAL_ZERO;
    p_instance_ctrl->signals.calculated_speed_el_last_pulse = CCAL_ZERO;
    p_instance_ctrl->signals.calculated_speed_el_mvavg      = CCAL_ZERO;
    p_instance_ctrl->signals.calculated_angle_el            = CCAL_ZERO;
    p_instance_ctrl->signals.calculated_angle_el_per_count  = CCAL_ZERO;
    p_instance_ctrl->signals.weight   = CCAL_ZERO;
    p_instance_ctrl->signals.speed_el = CCAL_ZERO;
    p_instance_ctrl->signals.angle_el = CCAL_ZERO;

    /* Clear period history */
    for (i = 0U; i < MOTOR_SENSOR_HALL_SPEED_COUNTS; i++)
    {
        p_instance_ctrl->signals.hall_period[i] = 0U;
    }

    return err;
}

/********************************************************************************************************************
 * @brief Update the parameters of Angle&Speed Estimation. Implements @ref motor_sensor_api_t::parameterUpdate
 *
 * Example:
 * @snippet rm_motor_sensor_hall_fixed_example.c RM_MOTOR_SENSOR_HALL_FIXED_ParameterUpdate
 *
 * @retval FSP_SUCCESS              Successfully data is update.
 * @retval FSP_ERR_ASSERTION        Null pointer.
 * @retval FSP_ERR_INVALID_ARGUMENT Invalid Hall period configuration.
 * @retval FSP_ERR_NOT_OPEN         Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_HALL_FIXED_ParameterUpdate (motor_sensor_ctrl_t * const      p_ctrl,
                                                      motor_sensor_cfg_t const * const p_cfg)
{
    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_cfg != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_HALL_FIXED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (FSP_SUCCESS == err)
    {
        FSP_ERROR_RETURN(NULL != p_cfg->p_extend, FSP_ERR_INVALID_ARGUMENT);
        FSP_ERROR_RETURN(0U < ((motor_sensor_hall_fixed_extended_cfg_t *) p_cfg->p_extend)->default_counts,
                         FSP_ERR_INVALID_ARGUMENT);
        p_instance_ctrl->p_cfg = p_cfg;

        if (NULL != p_instance_ctrl->p_from_inner)
        {
            rm_motor_sensor_hall_pu_bind(&p_instance_ctrl->signals, &p_instance_ctrl->p_from_inner->pu_param,
                                         (const motor_sensor_hall_fixed_extended_cfg_t *) p_cfg->p_extend);
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Sets output pointers for speed, angle, and extra data for the inner loop estimation.
 *
 * This function assigns the addresses of the internal speed and angle variables to the provided pointers,
 * and sets up the pointer to extra output data for the inner loop. Also copies control period values from
 * the inner loop input data to the internal signal structure and stores a reference to the inner data.
 *
 * Example:
 * @snippet rm_motor_sensor_hall_fixed_example.c RM_MOTOR_SENSOR_HALL_FIXED_AngleSpeedInit
 *
 * @param[in]   p_ctrl             Pointer to the motor sensor control structure.
 * @param[out]  pp_speed           Address of pointer to store the speed variable address.
 * @param[out]  pp_angle           Address of pointer to store the angle variable address.
 * @param[out]  p_out_extra_data   Address of pointer to store extra output data address.
 *
 * @retval FSP_SUCCESS             Pointers set successfully.
 * @retval FSP_ERR_ASSERTION       Null pointer.
 * @retval FSP_ERR_NOT_OPEN        Module is not open.
 *
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_HALL_FIXED_AngleSpeedInit (motor_sensor_ctrl_t * const          p_ctrl,
                                                     float                             ** pp_speed,
                                                     float                             ** pp_angle,
                                                     motor_sensor_data_exchange_t * const p_out_extra_data)
{
    motor_sensor_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_ctrl != NULL);
    FSP_ASSERT(pp_speed != NULL);
    FSP_ASSERT(pp_angle != NULL);
    FSP_ASSERT(p_out_extra_data != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_HALL_FIXED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    const motor_shared_sensor_data_exchange_t * p_extra_data =
        (motor_shared_sensor_data_exchange_t *) p_out_extra_data;
    const motor_shared_inner_to_position_speed_t * p_from_inner =
        (const motor_shared_inner_to_position_speed_t *) p_extra_data->p_in_extra_data;

    /* Set float pointers (FSP API contract: float** unchanged  Efsp fields are placeholders only) */
    *pp_speed = &(p_instance_ctrl->speed_el_fsp);
    *pp_angle = &(p_instance_ctrl->angle_el_fsp);

    /* Pass QINT pointers back via the exchange struct (avoids FLOAT boundary in motor_inner_angle_cyclic) */
    if (p_extra_data->pp_speed_el_out != NULL)
    {
        *(p_extra_data->pp_speed_el_out) = &(p_instance_ctrl->signals.speed_el);
        *(p_extra_data->pp_angle_el_out) = &(p_instance_ctrl->signals.angle_el);
    }

    /* Set the pointers to the extra data to inner loop */
    *(p_extra_data->pp_out_extra_data) = &(p_instance_ctrl->to_inner);

    /* Initial configuration from inner */
    p_instance_ctrl->p_from_inner                 = p_from_inner;
    p_instance_ctrl->signals.inner_control_period = p_from_inner->inner_control_period;

    rm_motor_sensor_hall_pu_bind(&p_instance_ctrl->signals, &p_from_inner->pu_param,
                                 (const motor_sensor_hall_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief Calculates angle and speed based on Hall sensor inputs.
 *
 * This function reads Hall sensor signals, determines rotation direction,
 * calculates speed and angle, and updates the relevant output pointers.
 *
 * Example:
 * @snippet rm_motor_sensor_hall_fixed_example.c RM_MOTOR_SENSOR_HALL_FIXED_AngleSpeedCalc
 *
 * @param[in]  p_ctrl   Pointer to motor angle control structure.
 * @param[in]  p_inner  Pointer to inner loop input data.
 * @param[in]  p_outer  Pointer to outer loop input data.
 *
 * @retval FSP_SUCCESS         Calculation performed successfully.
 * @retval FSP_ERR_ASSERTION   Null pointer or invalid state detected.
 * @retval FSP_ERR_NOT_OPEN    Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_HALL_FIXED_AngleSpeedCalc (motor_sensor_ctrl_t * const        p_ctrl,
                                                     motor_sensor_input_inner_t * const p_inner,
                                                     motor_sensor_input_outer_t * const p_outer)
{
    ccal_num_t temp_angle = CCAL_ZERO;

    fsp_err_t err = FSP_SUCCESS;
    motor_sensor_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl;
    motor_sensor_input_inner_t              * p_inner_data    = p_inner;
    motor_shared_outer_to_position_speed_t  * p_outer_data    = (motor_shared_outer_to_position_speed_t *) p_outer;

    (void) p_inner_data;
    (void) p_outer_data;
#if (RM_MOTOR_SENSOR_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_inner != NULL);
    FSP_ASSERT(p_outer != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_HALL_FIXED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    if (FSP_SUCCESS == err)
    {
        motor_sensor_hall_fixed_extended_cfg_t * p_extended_cfg =
            (motor_sensor_hall_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

        uint32_t uvw_sum    = 0U;
        uint32_t temp_level = 0U;

        uint8_t    i                     = 0U;
        ccal_num_t est_speed_el_max      = CCAL_ZERO;
        ccal_num_t speed_reversal_factor = MOTOR_SENSOR_HALL_60DEGREE_Q;
        ccal_num_t temp0;
        ccal_num_t valid_angle;
        uint8_t    valid_pulse_count = 0U;
        uint8_t    idx;

        /* Position acquisition (hall sensor) */
        p_instance_ctrl->signals.last_hall_signal = p_instance_ctrl->signals.hall_signal;

        temp_level = R_BSP_PinRead(p_extended_cfg->port_hall_sensor_u);
        p_instance_ctrl->signals.hall_signal = (uint8_t) (temp_level << MOTOR_SENSOR_HALL_U_SHIFT);
        temp_level = R_BSP_PinRead(p_extended_cfg->port_hall_sensor_v);
        p_instance_ctrl->signals.hall_signal |= (uint8_t) (temp_level << MOTOR_SENSOR_HALL_V_SHIFT);
        temp_level = R_BSP_PinRead(p_extended_cfg->port_hall_sensor_w);
        p_instance_ctrl->signals.hall_signal |= (uint8_t) temp_level;

        for (i = 0U; i < MOTOR_SENSOR_HALL_SPEED_COUNTS; i++)
        {
            if (p_instance_ctrl->signals.hall_signal == p_extended_cfg->hall_pattern[i])
            {
                break;
            }
        }

        if (i == MOTOR_SENSOR_HALL_SPEED_COUNTS)
        {
            p_instance_ctrl->signals.hall_signal = p_instance_ctrl->signals.last_hall_signal;

            return FSP_SUCCESS;
        }

        if (0U == p_instance_ctrl->signals.last_hall_signal)
        {
            return FSP_SUCCESS;
        }

        /* Count time with limitation */
        p_instance_ctrl->signals.carrier_count++;
        if (p_instance_ctrl->signals.carrier_count > p_extended_cfg->maximum_period)
        {
            p_instance_ctrl->signals.carrier_count = p_extended_cfg->maximum_period;
        }

        /* Speed & angle estimation */
        /* At the boundary of hall signal change */
        if (p_instance_ctrl->signals.hall_signal != p_instance_ctrl->signals.last_hall_signal)
        {
            if (p_instance_ctrl->signals.carrier_count < MOTOR_SENSOR_HALL_MIN_EDGE_COUNTS)
            {
                p_instance_ctrl->signals.hall_signal = p_instance_ctrl->signals.last_hall_signal;

                return FSP_SUCCESS;
            }

            /* Rotation direction judge */
            p_instance_ctrl->signals.last_direction = p_instance_ctrl->signals.direction;

            for (i = 1; i < MOTOR_SENSOR_HALL_SPEED_COUNTS + 1; i++)
            {
                if (p_instance_ctrl->signals.hall_signal == p_extended_cfg->hall_pattern[i])
                {
                    if (p_instance_ctrl->signals.last_hall_signal == p_extended_cfg->hall_pattern[i - 1])
                    {
                        p_instance_ctrl->signals.direction = MOTOR_SENSOR_HALL_FIXED_DIRECTION_CW;
                    }
                }
            }

            for (i = 0; i < MOTOR_SENSOR_HALL_SPEED_COUNTS; i++)
            {
                if (p_instance_ctrl->signals.hall_signal == p_extended_cfg->hall_pattern[i])
                {
                    if (p_instance_ctrl->signals.last_hall_signal == p_extended_cfg->hall_pattern[i + 1])
                    {
                        p_instance_ctrl->signals.direction = MOTOR_SENSOR_HALL_FIXED_DIRECTION_CCW;
                    }
                }
            }

            if (MOTOR_SENSOR_HALL_FIXED_SIGNAL_STATUS_INITIAL == p_instance_ctrl->signals.hall_signal_status)
            {
                /* The first edge ends the standstill dwell, not a measured 60-degree interval. */
                p_instance_ctrl->signals.hall_signal_status =
                    MOTOR_SENSOR_HALL_FIXED_SIGNAL_STATUS_CAPTURED;
                p_instance_ctrl->signals.last_direction                 = p_instance_ctrl->signals.direction;
                p_instance_ctrl->signals.hall_signal_count              = 0U;
                p_instance_ctrl->signals.period_counter                 = 0U;
                p_instance_ctrl->signals.calculated_speed_el            = CCAL_ZERO;
                p_instance_ctrl->signals.calculated_speed_el_mvavg      = CCAL_ZERO;
                p_instance_ctrl->signals.calculated_speed_el_last_pulse = CCAL_ZERO;

                if (MOTOR_SENSOR_HALL_FIXED_DIRECTION_CW == p_instance_ctrl->signals.direction)
                {
                    p_instance_ctrl->signals.calculated_angle_el           = -MOTOR_SENSOR_HALL_30DEGREE_Q;
                    p_instance_ctrl->signals.calculated_angle_el_per_count =
                        MOTOR_SENSOR_HALL_60DEGREE_Q / (ccal_num_t) p_extended_cfg->default_counts;
                }
                else
                {
                    p_instance_ctrl->signals.calculated_angle_el           = MOTOR_SENSOR_HALL_30DEGREE_Q;
                    p_instance_ctrl->signals.calculated_angle_el_per_count =
                        -(MOTOR_SENSOR_HALL_60DEGREE_Q / (ccal_num_t) p_extended_cfg->default_counts);
                }
            }
            else
            {
                /* Store current period into ring buffer */
                p_instance_ctrl->signals.hall_period[p_instance_ctrl->signals.period_counter] =
                    p_instance_ctrl->signals.carrier_count;

                p_instance_ctrl->signals.period_counter++;

                if (p_instance_ctrl->signals.period_counter >= MOTOR_SENSOR_HALL_SPEED_COUNTS)
                {
                    p_instance_ctrl->signals.period_counter = 0;
                }

                /* When the change of rotational direction happens */
                if (p_instance_ctrl->signals.last_direction != p_instance_ctrl->signals.direction)
                {
                    /* Seed the full averaging window with a known low-speed period. */
                    for (i = 0U; i < MOTOR_SENSOR_HALL_SPEED_COUNTS; i++)
                    {
                        p_instance_ctrl->signals.hall_period[i] = p_extended_cfg->default_counts;
                    }

                    p_instance_ctrl->signals.period_counter = 0U;

                    p_instance_ctrl->signals.hall_signal_count = MOTOR_SENSOR_HALL_SPEED_COUNTS;

                    speed_reversal_factor = CCAL_ZERO;
                }
                else
                {
                    /* ====== Accumulation of effective pulse count (up to 6) ====== */
                    if (p_instance_ctrl->signals.hall_signal_count < MOTOR_SENSOR_HALL_SPEED_COUNTS)
                    {
                        p_instance_ctrl->signals.hall_signal_count++;
                    }

                    speed_reversal_factor = MOTOR_SENSOR_HALL_60DEGREE_Q;
                }

                /* Obtain the number of active pulses (minimum 1, maximum 6) */
                valid_pulse_count = p_instance_ctrl->signals.hall_signal_count;
                if (valid_pulse_count == 0U)
                {
                    valid_pulse_count = 1U;
                }

                /* Calculate the total time of only the active pulses. */
                uvw_sum = 0U;

                /* Sum the most recent valid_pulse_count from the ring buffer. */
                idx = p_instance_ctrl->signals.period_counter;
                for (i = 0U; i < valid_pulse_count; i++)
                {
                    if (idx == 0U)
                    {
                        idx = MOTOR_SENSOR_HALL_SPEED_COUNTS;
                    }

                    idx--;
                    uvw_sum += (uint32_t) p_instance_ctrl->signals.hall_period[idx];
                }

                /* Avoid zero division */
                if (uvw_sum == 0U)
                {
                    uvw_sum = 1U;
                }

                valid_angle = MOTOR_SENSOR_HALL_60DEGREE_Q * (ccal_num_t) valid_pulse_count;
                temp0       =
                    (p_instance_ctrl->signals.inner_control_period >> MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT_AVG) *
                    (ccal_num_t) uvw_sum;
                if (temp0 == CCAL_ZERO)
                {
                    temp0 = 1;
                }

                /* Increase direction */
                if (MOTOR_SENSOR_HALL_FIXED_DIRECTION_CW == p_instance_ctrl->signals.direction)
                {
                    p_instance_ctrl->signals.calculated_angle_el = -(MOTOR_SENSOR_HALL_30DEGREE_Q);

                    /* Q28 angle / Q0 count -> Q28 angle per count (avoid CCAL_DIV shift on integer denominator) */
                    p_instance_ctrl->signals.calculated_angle_el_per_count =
                        (valid_angle / (ccal_num_t) uvw_sum);
                    p_instance_ctrl->signals.calculated_speed_el_mvavg =
                        CCAL_DIV(valid_angle,
                                 temp0,
                                 MTR_Q_AFREQ_ELEC + (MTR_Q_CTRL_TIME - MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT_AVG) -
                                 MTR_Q_ANGLE);
                }
                /* Decrease direction */
                else
                {
                    p_instance_ctrl->signals.calculated_angle_el           = MOTOR_SENSOR_HALL_30DEGREE_Q;
                    p_instance_ctrl->signals.calculated_angle_el_per_count =
                        -(valid_angle / (ccal_num_t) uvw_sum);
                    p_instance_ctrl->signals.calculated_speed_el_mvavg =
                        -CCAL_DIV(valid_angle,
                                  temp0,
                                  MTR_Q_AFREQ_ELEC + (MTR_Q_CTRL_TIME - MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT_AVG) -
                                  MTR_Q_ANGLE);
                }

                temp0 = (p_instance_ctrl->signals.inner_control_period >> MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT) *
                        (ccal_num_t) p_instance_ctrl->signals.carrier_count;
                if (temp0 == CCAL_ZERO)
                {
                    temp0 = 1;
                }

                p_instance_ctrl->signals.calculated_speed_el_last_pulse =
                    CCAL_DIV(speed_reversal_factor, temp0,
                             MTR_Q_AFREQ_ELEC - MTR_Q_ANGLE + (MTR_Q_CTRL_TIME - MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT));

                if (MOTOR_SENSOR_HALL_FIXED_DIRECTION_CCW == p_instance_ctrl->signals.direction)
                {
                    p_instance_ctrl->signals.calculated_speed_el_last_pulse =
                        -p_instance_ctrl->signals.calculated_speed_el_last_pulse;
                }

                /* Select the speed output */
                switch (p_extended_cfg->speed_select)
                {
                    case MOTOR_SENSOR_HALL_FIXED_SPEED_SELECT_MOVAVG:
                    {
                        p_instance_ctrl->signals.calculated_speed_el =
                            p_instance_ctrl->signals.calculated_speed_el_mvavg;
                        break;
                    }

                    case MOTOR_SENSOR_HALL_FIXED_SPEED_SELECT_LAST_PULSE:
                    {
                        p_instance_ctrl->signals.calculated_speed_el =
                            p_instance_ctrl->signals.calculated_speed_el_last_pulse;
                        break;
                    }

                    case MOTOR_SENSOR_HALL_FIXED_SPEED_SELECT_AUTO:
                    default:
                    {
                        p_instance_ctrl->signals.calculated_speed_el =
                            rm_motor_sensor_hall_speed_mixed_calc((motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl,
                                                                  p_instance_ctrl->signals.calculated_speed_el_last_pulse,
                                                                  p_instance_ctrl->signals.calculated_speed_el_mvavg);
                        break;
                    }
                }
            }

            p_instance_ctrl->signals.carrier_count = 0U;
        }
        /* During the same hall signal is detected */
        else
        {
            p_instance_ctrl->signals.calculated_angle_el = p_instance_ctrl->signals.calculated_angle_el +
                                                           p_instance_ctrl->signals.calculated_angle_el_per_count;
            if (p_instance_ctrl->signals.calculated_angle_el > MOTOR_SENSOR_HALL_30DEGREE_Q)
            {
                p_instance_ctrl->signals.calculated_angle_el = MOTOR_SENSOR_HALL_30DEGREE_Q;
            }
            else if (p_instance_ctrl->signals.calculated_angle_el < -(MOTOR_SENSOR_HALL_30DEGREE_Q))
            {
                p_instance_ctrl->signals.calculated_angle_el = -(MOTOR_SENSOR_HALL_30DEGREE_Q);
            }
            else
            {
                /* Do nothing */
            }
        }

        /* Calculate estimated maximum speed by time elapse after last edge */
        const int32_t est_speed_div_shift =
            (MTR_Q_AFREQ_ELEC - MTR_Q_ANGLE + (MTR_Q_CTRL_TIME - MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT));
        const ccal_num_t est_speed_div_denom_min = (ccal_num_t) (1U << (est_speed_div_shift >> 1));
        temp0 = (p_instance_ctrl->signals.inner_control_period >> MOTOR_SENSOR_HALL_Q_MAX_COUNT_SHIFT) *
                (ccal_num_t) p_instance_ctrl->signals.carrier_count;
        if (temp0 == CCAL_ZERO)
        {
            temp0 = 1;
        }

        if (temp0 < est_speed_div_denom_min)
        {
            temp0 = est_speed_div_denom_min;
        }

        ccal_num_t est_speed_numerator =
            CCAL_MUL(MOTOR_SENSOR_HALL_MIX_ONE_Q +
                     p_extended_cfg->speed_mix_deviation_threshold,
                     MOTOR_SENSOR_HALL_60DEGREE_Q,
                     MTR_Q_ANGLE);
        ccal_num_t est_speed_quotient     = est_speed_numerator / (temp0 >> (est_speed_div_shift >> 1));
        ccal_num_t est_speed_quotient_max = INT32_MAX >> (est_speed_div_shift - (est_speed_div_shift >> 1));
        est_speed_el_max = (est_speed_quotient > est_speed_quotient_max) ?
                           INT32_MAX :
                           (est_speed_quotient << (est_speed_div_shift - (est_speed_div_shift >> 1)));

        if (est_speed_el_max >= p_instance_ctrl->signals.speed_limit_min)
        {
            if (p_instance_ctrl->signals.calculated_speed_el > est_speed_el_max)
            {
                p_instance_ctrl->signals.calculated_speed_el = est_speed_el_max;
            }
            else if (p_instance_ctrl->signals.calculated_speed_el < -est_speed_el_max)
            {
                p_instance_ctrl->signals.calculated_speed_el = -est_speed_el_max;
            }
            else
            {
                /*do nothing*/
            }
        }

        /* If the time elapsed reach the maximum, the speed should be assumed as 0 */
        if (p_instance_ctrl->signals.carrier_count == p_extended_cfg->maximum_period)
        {
            p_instance_ctrl->signals.calculated_speed_el = CCAL_ZERO;
        }

        /* Set the angle according to hall signal */
        temp_angle = p_instance_ctrl->signals.angle_correct +
                     p_instance_ctrl->signals.calculated_angle_el;
        for (i = 0; i < MOTOR_SENSOR_HALL_SPEED_COUNTS; i++)
        {
            if (p_instance_ctrl->signals.hall_signal == p_extended_cfg->hall_pattern[i])
            {
                temp_angle += MOTOR_SENSOR_HALL_DEGREE_STEP_Q * i;
                break;
            }
        }

        /* Converted angle within 0..2PI */
        if (temp_angle > MOTOR_SENSOR_HALL_360DEGREE_Q)
        {
            temp_angle = temp_angle - MOTOR_SENSOR_HALL_360DEGREE_Q;
        }
        else if (temp_angle < CCAL_ZERO)
        {
            temp_angle = temp_angle + MOTOR_SENSOR_HALL_360DEGREE_Q;
        }
        else
        {
            /* Do nothing */
        }

        /* Position acquisition (hall sensor) */
        p_instance_ctrl->signals.last_hall_signal = p_instance_ctrl->signals.hall_signal;
        p_instance_ctrl->signals.speed_el         = p_instance_ctrl->signals.calculated_speed_el;
        p_instance_ctrl->signals.angle_el         = temp_angle;

        /* Update float mirror for external interfaces */
        /* angleSpeedInit() is requesting a float* , this conversion is unavoidable.*/
        p_instance_ctrl->speed_el_fsp =
            motor_scale_afreq_elec_to_si(&p_instance_ctrl->signals.pu, p_instance_ctrl->signals.speed_el);
        p_instance_ctrl->angle_el_fsp =
            motor_scale_angle_to_si(p_instance_ctrl->signals.angle_el);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Get mechanical position and speed from Hall sensor measurements.
 *
 * This function retrieves the current mechanical rotational position and speed from the Hall sensor controller.
 * The speed output is normalized to mechanical units [rad/s mech] by dividing the electrical speed by the
 * number of pole pairs. The position output is currently set to zero and must be implemented.
 *
 * Example:
 * @snippet rm_motor_sensor_hall_fixed_example.c RM_MOTOR_SENSOR_HALL_FIXED_PositionSpeedGet
 *
 * @param[in]  p_ctrl   Pointer to the Hall sensor instance control structure.
 * @param[out] p_pos    Pointer to store the resulting mechanical position [rad mech].
 * @param[out] p_speed  Pointer to store the resulting mechanical speed [rad/s mech].
 *
 * @retval FSP_SUCCESS         Mechanical position and speed were obtained successfully.
 * @retval FSP_ERR_ASSERTION   Null pointer.
 * @retval FSP_ERR_NOT_OPEN    Module is not open.
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_HALL_FIXED_PositionSpeedGet (motor_sensor_ctrl_t * const p_ctrl,
                                                       float * const               p_pos,
                                                       float * const               p_speed)
{
    fsp_err_t err = FSP_SUCCESS;

    motor_sensor_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl;

#if (RM_MOTOR_SENSOR_HALL_FIXED_CFG_PARAM_CHECKING_ENABLE)
    FSP_ASSERT(p_instance_ctrl != NULL);
    FSP_ASSERT(p_pos != NULL);
    FSP_ASSERT(p_speed != NULL);
    FSP_ERROR_RETURN(MOTOR_SENSOR_HALL_FIXED_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* speed_el is electrical PU; the mechanical PU anchor differs by the pole pair count, so the
     * raw value is shared and only the SI restore differs. */
    *p_speed = motor_scale_speed_mech_to_si(&p_instance_ctrl->signals.pu, p_instance_ctrl->signals.speed_el);

    *p_pos = 0.0F;                     // Mechanical angle  [rad mech]

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSOR_HALL)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Clamp the input value to the range [0.0, 1.0].
 *
 * @param[in]  input        Input value to clamp.
 *
 * @retval     Clamped value within [0.0, 1.0].
 **********************************************************************************************************************/
static ccal_num_t rm_motor_sensor_hall_clamp01 (ccal_num_t input)
{
    if (input < CCAL_ZERO)
    {
        return CCAL_ZERO;
    }

    if (input > MOTOR_SENSOR_HALL_MIX_ONE_Q)
    {
        return MOTOR_SENSOR_HALL_MIX_ONE_Q;
    }

    return input;
}

/*******************************************************************************************************************//**
 * @brief Overflow-safe ratio of two non-negative values in the same Q format, returned in Q(MTR_Q_ANGLE).
 *
 * @param[in]  numerator    Numerator (negative values are treated as 0).
 * @param[in]  denominator  Denominator (non-positive values are treated as 1 LSB).
 *
 * @retval     numerator / denominator in Q(MTR_Q_ANGLE), truncated to MOTOR_SENSOR_HALL_MIX_RATIO_FRAC_BITS
 *             fractional bits and saturated to INT32_MAX (~8.0).
 **********************************************************************************************************************/
static ccal_num_t rm_motor_sensor_hall_mix_ratio (ccal_num_t numerator, ccal_num_t denominator)
{
    uint32_t   num      = (numerator > CCAL_ZERO) ? (uint32_t) numerator : 0U;
    uint32_t   den      = (denominator > CCAL_ZERO) ? (uint32_t) denominator : 1U;
    uint32_t   int_part = num / den;
    uint32_t   rem      = num - (int_part * den);
    uint32_t   frac     = 0U;
    uint32_t   i;
    ccal_num_t ratio;

    if (int_part > (uint32_t) MOTOR_SENSOR_HALL_MIX_RATIO_INT_MAX)
    {
        ratio = INT32_MAX;
    }
    else
    {
        /* rem < den <= INT32_MAX, so (rem << 1) always fits in uint32_t. */
        for (i = 0U; i < MOTOR_SENSOR_HALL_MIX_RATIO_FRAC_BITS; i++)
        {
            rem  <<= 1U;
            frac <<= 1U;
            if (rem >= den)
            {
                rem  -= den;
                frac |= 1U;
            }
        }

        ratio = (ccal_num_t) ((int_part << MTR_Q_ANGLE) |
                              (frac << (MTR_Q_ANGLE - MOTOR_SENSOR_HALL_MIX_RATIO_FRAC_BITS)));
    }

    return ratio;
}

/*******************************************************************************************************************//**
 * @brief Calculates a weighted speed value based on fast and precision speed estimates.
 *
 * This function mixes a fast speed estimate with a precision speed estimate using a dynamically
 * calculated weight. The weight is determined by the absolute speed and the deviation between
 * the precision and fast speed estimates, with thresholds and clamping applied for stability.
 *
 * @param[in]  p_ctrl             Pointer to the motor angle control structure.
 * @param[in]  speed_fast         Fast speed estimate, electrical PU in Q(MTR_Q_AFREQ_ELEC).
 * @param[in]  speed_precision    Precision speed estimate, electrical PU in Q(MTR_Q_AFREQ_ELEC).
 *
 * @retval Weighted speed value, electrical PU in Q(MTR_Q_AFREQ_ELEC).
 **********************************************************************************************************************/
static ccal_num_t rm_motor_sensor_hall_speed_mixed_calc (motor_sensor_ctrl_t * const p_ctrl,
                                                         ccal_num_t                  speed_fast,
                                                         ccal_num_t                  speed_precision)
{
    ccal_num_t speed_ret = CCAL_ZERO;
    ccal_num_t abs_speed_fast;
    ccal_num_t speed_denom;
    ccal_num_t speed_dev;
    uint32_t   speed_dev_abs;
    ccal_num_t speed_ratio;
    ccal_num_t speed_dev_ratio;
    ccal_num_t weight_fast;

    motor_sensor_hall_fixed_instance_ctrl_t * p_instance_ctrl = (motor_sensor_hall_fixed_instance_ctrl_t *) p_ctrl;
    motor_sensor_hall_fixed_extended_cfg_t  * p_extended_cfg  =
        (motor_sensor_hall_fixed_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend;

    /* Denominator |speed_fast| + avoid-zero term in Q(MTR_Q_AFREQ_ELEC), saturated to int32.
     * INT32_MIN is excluded because CCAL_ABS() cannot represent its magnitude. */
    abs_speed_fast = (INT32_MIN == speed_fast) ? INT32_MAX : CCAL_ABS(speed_fast);
    if (abs_speed_fast > (INT32_MAX - p_instance_ctrl->signals.speed_avoid_zero_div))
    {
        speed_denom = INT32_MAX;
    }
    else
    {
        speed_denom = abs_speed_fast + p_instance_ctrl->signals.speed_avoid_zero_div;
    }

    /* The float reference computes 1/|speed| first, which leaves Q28 below 0.125 PU. Instead compare first:
     * speed_ratio = threshold / denom >= 1 makes speed_ratio^4 >= 1, so the clamped weight is exactly 1. */
    if (speed_denom <= p_instance_ctrl->signals.speed_mix_switch_threshold)
    {
        weight_fast = MOTOR_SENSOR_HALL_MIX_ONE_Q;
        speed_ret   = speed_fast;
    }
    else
    {
        /* speed_ratio < 1 here, so speed_ratio^2 and speed_ratio^4 stay within Q(MTR_Q_ANGLE). */
        speed_ratio = rm_motor_sensor_hall_mix_ratio(p_instance_ctrl->signals.speed_mix_switch_threshold, speed_denom);

        /* |speed_precision - speed_fast| via unsigned arithmetic (well-defined wrap), saturated to int32. */
        speed_dev_abs = (speed_precision >= speed_fast) ?
                        ((uint32_t) speed_precision - (uint32_t) speed_fast) :
                        ((uint32_t) speed_fast - (uint32_t) speed_precision);
        speed_dev = (speed_dev_abs > (uint32_t) INT32_MAX) ? INT32_MAX : (ccal_num_t) speed_dev_abs;

        /* Saturates at ~8.0; anything >= 1 + threshold already clamps the deviation term to 1. */
        speed_dev_ratio = rm_motor_sensor_hall_mix_ratio(speed_dev, speed_denom);

        /* Calculate the weight of fast speed
         * weight_fast(absolute speed term)  = speed_ratio^4
         * weight_fast(speed deviation term) = speed_dev_ratio - threshold, clamped to range 0 ~ 1 */
        weight_fast  = CCAL_MUL(speed_ratio, speed_ratio, MTR_Q_ANGLE);
        weight_fast  = CCAL_MUL(weight_fast, weight_fast, MTR_Q_ANGLE);
        weight_fast += rm_motor_sensor_hall_clamp01((speed_dev_ratio - p_extended_cfg->speed_mix_deviation_threshold));

        /* Clamp the weight of low latency estimation to range 0 ~ 1 */
        weight_fast = rm_motor_sensor_hall_clamp01(weight_fast);

        speed_ret = CCAL_MUL(speed_fast, weight_fast, MTR_Q_ANGLE) +
                    CCAL_MUL(speed_precision, (MOTOR_SENSOR_HALL_MIX_ONE_Q - weight_fast), MTR_Q_ANGLE);
    }

    /* Save the weight for monitoring */
    p_instance_ctrl->signals.weight = weight_fast;

    return speed_ret;
}
