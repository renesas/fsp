/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_VOLT_ERR_COMP_LIBRARY_H
#define RM_MOTOR_VOLT_ERR_COMP_LIBRARY_H

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE    (5) /* Number of current and voltage compensation table points */
#define MOTOR_VOLT_ERR_COMP_SLOPE_ARRAY_SIZE    (6) /* Number of piecewise-linear compensation segments */
#define MOTOR_VOLT_ERR_COMP_PHASE_ARRAY_SIZE    (3) /* Number of phases: U, V and W */

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/
typedef enum  e_motor_volt_error_comp_select
{
    MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_DISABLE = 0,
    MOTOR_CURRENT_VOLTAGE_COMPENSATION_SELECT_ENABLE  = 1
} motor_volt_error_comp_select_t;

typedef struct st_motor_volt_error_comp
{
    float f_comp_v[MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE];          /* Voltage error table, normalized by f4_ref_vdc in set_table */
    float f_comp_i[MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE];          /* Current breakpoints for the compensation table */
    float f_slope[MOTOR_VOLT_ERR_COMP_SLOPE_ARRAY_SIZE];           /* Slopes of the piecewise-linear compensation segments */
    float f_intcept[MOTOR_VOLT_ERR_COMP_SLOPE_ARRAY_SIZE];         /* Intercepts of the piecewise-linear compensation segments */
    float f_volt_comp_array[MOTOR_VOLT_ERR_COMP_PHASE_ARRAY_SIZE]; /* Compensation voltages for U, V and W phases */
    float f_vdc;                                                   /* Inverter DC bus voltage */
    float f_comp_limit_factor;                                     /* DC bus voltage multiplier for the compensation voltage limit */
    float f_volt_comp_limit;                                       /* Compensation voltage limit */
    float f_comp_vdc_ref;                                          /* Reference DC bus voltage used to scale the compensation table */
    motor_volt_error_comp_select_t u1_volt_err_comp_enable;        /* Voltage error compensation enable selection */
} motor_volt_error_comp_t;

/***********************************************************************************************************************
 * Prototype definition
 ***********************************************************************************************************************/
void rm_motor_volt_error_comp_calc(float * p_f4_i_array, motor_volt_error_comp_t * st_volt_comp);
void rm_motor_volt_error_comp_init(motor_volt_error_comp_t * st_volt_comp);
void rm_motor_volt_error_comp_reset(motor_volt_error_comp_t * st_volt_comp);
void rm_motor_volt_error_comp_main(motor_volt_error_comp_t * st_volt_comp,
                                   float                   * p_f4_v_array,
                                   float                   * p_f4_i_array,
                                   float                     f4_vdc);
void rm_motor_volt_error_comp_set_table(motor_volt_error_comp_t * st_volt_comp,
                                        const float             * f4_current_table,
                                        const float             * f4_volterr_table,
                                        float                     f4_ref_vdc);

#endif                                 /* RM_MOTOR_VOLT_ERR_COMP_LIBRARY_H */
