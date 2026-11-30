/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_VOLT_ERROR_COMP_H
 #define RM_MOTOR_VOLT_ERROR_COMP_H

/***********************************************************************************************************************
 * Includes
 ***********************************************************************************************************************/
 #include "rm_motor_shared_ccal_types.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
 #define MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE    (5)
 #define MOTOR_VOLT_ERR_COMP_SLOPE_ARRAY_SIZE    (6)
 #define MOTOR_VOLT_ERR_COMP_PHASE_ARRAY_SIZE    (3)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef enum  e_motor_inner_voltage_compensation_select
{
    MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_DISABLE = 0,
    MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_ENABLE  = 1
} motor_volt_error_comp_select_t;

/* QINT version: all dynamic fields stored in PU fixed-point */
typedef struct st_motor_inner_voltage_compensation
{
    float      f_comp_v[MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE];
    float      f_comp_i[MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE];
    ccal_num_t comp_i[MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE]; /* f_comp_i converted to QINT PU for comparison */
    ccal_num_t slope[MOTOR_VOLT_ERR_COMP_SLOPE_ARRAY_SIZE];
    ccal_num_t intcept[MOTOR_VOLT_ERR_COMP_SLOPE_ARRAY_SIZE];
    ccal_num_t volt_comp_array[MOTOR_VOLT_ERR_COMP_PHASE_ARRAY_SIZE];
    ccal_num_t vdc;
    ccal_num_t comp_limit_factor;
    ccal_num_t volt_comp_limit;
    ccal_num_t comp_vdc_ref;
    ccal_num_t vdc_ratio;
    float      f_pu_current;           ///< PU current (1.0 / current_base) for scale factor calculation
    float      f_pu_voltage;           ///< PU voltage (1.0 / voltage_base) for reference calculation
    motor_volt_error_comp_select_t u1_volt_err_comp_enable;
} motor_volt_error_comp_t;

/***********************************************************************************************************************
 * Prototype definition
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

void rm_motor_volt_error_comp_init(motor_volt_error_comp_t * st_volt_comp);
void rm_motor_volt_error_comp_reset(motor_volt_error_comp_t * st_volt_comp);
void rm_motor_volt_error_comp_vdc_update(motor_volt_error_comp_t * st_volt_comp, ccal_num_t vdc);
void rm_motor_volt_error_comp_main(motor_volt_error_comp_t * st_volt_comp,
                                   ccal_num_t              * p_v_array,
                                   ccal_num_t              * p_i_array,
                                   ccal_num_t                vdc);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_VOLT_ERROR_COMP_H */
