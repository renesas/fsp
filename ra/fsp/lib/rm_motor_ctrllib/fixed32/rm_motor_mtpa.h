/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_MTPA_H
 #define RM_MOTOR_MTPA_H

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 ***********************************************************************************************************************/
 #include "rm_motor_fundlib.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/
 #define MOTOR_MTPA_LDLQ_RATIO    1.01F /* MTPA Ld/Lq arrowable threshold ratio. 1.00 = 100%,
                                         *  typical IPMSM ratio is greater than 1.2 */

/***********************************************************************************************************************
 * Structure definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/
 #ifdef __cplusplus
extern "C" {
 #endif

uint16_t rm_motor_mtpa_run(const motor_parameter_pu_t * p_mtr, ccal_num_t * p_id_ref, ccal_num_t * p_iq_ref);
uint16_t rm_motor_mtpa_wekn_judge(const motor_parameter_pu_t * p_mtr,
                                  ccal_num_t                   speed_el,
                                  ccal_num_t                   va_max,
                                  ccal_num_t                   idref_mtpa,
                                  ccal_num_t                   idref_weak,
                                  ccal_num_t                 * p_id_ref);

 #ifdef __cplusplus
}
 #endif

#endif                                 /* RM_MOTOR_MTPA_H */
