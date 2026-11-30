/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_IPD_H
#define RM_MOTOR_IPD_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_fundlib.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* Voltage inject states */
#define MOTOR_IPD_STATE_INIT       (0)      /* Initial state */
#define MOTOR_IPD_STATE_UV         (1)      /* Inject U to V phase */
#define MOTOR_IPD_STATE_VU         (2)      /* Inject V to U phase */
#define MOTOR_IPD_STATE_WV         (3)      /* Inject W to V phase */
#define MOTOR_IPD_STATE_VW         (4)      /* Inject V to W phase */
#define MOTOR_IPD_STATE_WU         (5)      /* Inject W to U phase */
#define MOTOR_IPD_STATE_UW         (6)      /* Inject U to W phase */
#define MOTOR_IPD_STATE_END        (7)      /* After state all pattern injected */

/* Wait status */
#define MOTOR_IPD_INJECT           (0)      /* Inject state */
#define MOTOR_IPD_MINUS            (1)      /* Inject negative voltage state */
#define MOTOR_IPD_WAIT             (2)      /* Wait state */

/* Max current index */
#define MOTOR_IPD_IUV              (0)      /* Maximum current index for U-to-V injection */
#define MOTOR_IPD_IVU              (1)      /* Maximum current index for V-to-U injection */
#define MOTOR_IPD_IWV              (2)      /* Maximum current index for W-to-V injection */
#define MOTOR_IPD_IVW              (3)      /* Maximum current index for V-to-W injection */
#define MOTOR_IPD_IWU              (4)      /* Maximum current index for W-to-U injection */
#define MOTOR_IPD_IUW              (5)      /* Maximum current index for U-to-W injection */
#define MOTOR_IPD_INDEX_NUM        (6)      /* The size of max current array */

/* Angle definitions */
#define MOTOR_IPD_ANGLE_15_DEG     (15.0F)  /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_45_DEG     (45.0F)  /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_75_DEG     (75.0F)  /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_105_DEG    (105.0F) /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_135_DEG    (135.0F) /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_165_DEG    (165.0F) /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_195_DEG    (195.0F) /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_225_DEG    (225.0F) /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_255_DEG    (255.0F) /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_285_DEG    (285.0F) /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_315_DEG    (315.0F) /* IPD angle constant [deg] */
#define MOTOR_IPD_ANGLE_345_DEG    (345.0F) /* IPD angle constant [deg] */

/*******************************************************************************************************************
 * Typedef definitions
 *******************************************************************************************************************/

/* Configuration parameters for the IPD algorithm. */
typedef struct st_motor_ipd_cfg
{
    uint8_t u1_input_count;            ///< Duration of pulse injection
    uint8_t u1_wait_count;             ///< Wait time for current falling
    float   f4_inj_voltage;            ///< Injection voltage amplitude [V]
    float   f4_iq_ref_const;           ///< Constant Iq reference for IPD [A]
} motor_ipd_cfg_t;

/* IPD working structure */
typedef struct st_motor_ipd
{
    uint8_t u1_ipd_count;                   ///< Internal counter
    uint8_t u1_ipd_inj_status;              ///< The voltage injection status
    uint8_t u1_ipd_wait_status;             ///< The wait status

    uint8_t u1_flag_ipd_end;                ///< Set to 1 when angle estimation completed

    float f4_vu_ref;                        ///< U phase voltage reference [V]
    float f4_vv_ref;                        ///< V phase voltage reference [V]
    float f4_vw_ref;                        ///< W phase voltage reference [V]

    float f4_iuvw_max[MOTOR_IPD_INDEX_NUM]; ///< Store max value of current [A]

    float f4_iuv_dif;                       ///< |Iuv - Ivu|
    float f4_iuw_dif;                       ///< |Iuw - Iwu|
    float f4_ivw_dif;                       ///< |Ivw - Iwv|
    float f4_idif_max;                      ///< Maximum of the above diffs

    float f4_ipd_angle_rad;                 ///< Estimated electrical angle [rad]
} motor_ipd_ctrl_t;

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/

/** Initialize IPD instance with default parameters */
void rm_motor_ipd_init(motor_ipd_ctrl_t * p_ipd);
void rm_motor_ipd_reset(motor_ipd_ctrl_t * p_ipd);
void rm_motor_ipd_run(motor_ipd_ctrl_t      * p_ipd,
                      motor_ipd_cfg_t const * p_cfg,
                      float                   f4_iu_det,
                      float                   f4_iv_det,
                      float                   f4_iw_det);
void rm_motor_ipd_est_angle(motor_ipd_ctrl_t * p_ipd);

#endif                                 /* RM_MOTOR_IPD_H */
