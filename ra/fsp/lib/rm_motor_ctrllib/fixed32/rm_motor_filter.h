/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_FILTER_H
 #define RM_MOTOR_FILTER_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
 #include "rm_motor_fundlib.h"
 #include "rm_motor_shared_ccal_types.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Structure definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Global function definitions
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

ccal_num_t rm_motor_filter_limitf_abs(ccal_num_t value, ccal_num_t limit_value);
ccal_num_t rm_motor_filter_upper_limitf(ccal_num_t value, ccal_num_t max);
ccal_num_t rm_motor_filter_lower_limitf(ccal_num_t value, ccal_num_t min);
void       rm_motor_filter_second_order_lpff_init(motor_fundlib_2nd_lpf_t * p_st_lpf);
void       rm_motor_filter_second_order_lpff_reset(motor_fundlib_2nd_lpf_t * p_st_lpf);
ccal_num_t rm_motor_filter_second_order_lpff(motor_fundlib_2nd_lpf_t * p_st_lpf, ccal_num_t f4_input);
void       rm_motor_filter_first_order_lpff_init(motor_common_lpf_t * p_st_lpf);
void       rm_motor_filter_first_order_lpff_reset(motor_common_lpf_t * p_st_lpf);
void       rm_motor_filter_first_order_lpff_gain_calc(motor_common_lpf_t * p_st_lpf,
                                                      float                f4_omega,
                                                      float                f4_ctrl_period);
ccal_num_t rm_motor_filter_first_order_lpff(motor_common_lpf_t * p_st_lpf, ccal_num_t input);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_FILTER_H */
