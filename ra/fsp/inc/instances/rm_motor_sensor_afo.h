/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @addtogroup MOTOR_SENSOR_AFO
 * @{
 **********************************************************************************************************************/

#ifndef RM_MOTOR_SENSOR_AFO_H
#define RM_MOTOR_SENSOR_AFO_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_sensor_api.h"
#include "rm_motor_shared_pos_speed_data.h"
#include "rm_motor_shared_data_foc.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

typedef enum e_motor_sensor_afo_slow_mode
{
    MOTOR_MCSENSOR_AFO_WITH_OPENLOOP = 1, ///< AFO with open-loop
    MOTOR_MCSENSOR_AFO_WITH_HFI      = 0, ///< AFO with HFI
} motor_sensor_afo_slow_mode_t;

typedef enum e_motor_sensor_afo_standstill_mode
{
    MOTOR_MCSENSOR_AFO_FROM_DEFAULT = 1, ///< Default based on slow mode
    MOTOR_MCSENSOR_AFO_FROM_IPD     = 0, ///< IPD
} motor_sensor_afo_standstill_mode_t;

/** Design parameter for open-loop damping*/
typedef struct st_motor_mcsensor_design_params_afo
{
    float ed_hpf_omega;                ///< Natural frequency[Hz] for HPF in open-loop damping gain design
    float ol_damping_zeta;             ///< Damping ratio for open-loop damping gain design
} motor_mcsensor_design_params_afo_t;

/** Extended configuration for sensor af module */
typedef struct st_motor_sensor_afo_extended_cfg
{
    motor_oldamp_t                     ol_param;            ///< Parameter for open-loop damping
    motor_oldamp_sub_t                 ol_sub_param;        ///< Sub parameter for open-loop damping
    motor_mcsensor_design_params_afo_t d_param;             ///< Design parameter for speed control
    motor_openloop_damping_t           openloop_damping;    ///< *Openloop damping active flag

    float    afo_res_coeff;                                 ///< Coefficient for observer Gain related with resistance [-]
    float    afo_speed_coeff;                               ///< Coefficient for observer Gain related with speed [-]
    float    afo_mech_speed_limit_for_gain;                 ///< Speed limit for speed coeff [rad/s]
    float    afo_mech_speed_limit_for_model;                ///< Speed limit for speed in model [rad/s]
    float    afo_adaptive_omega;                            ///< Cut-off frequency for adaptive speed [rad/s]
    float    afo_speed_coeff_lpf_omega;                     ///< Cut-off frequency for speed coeff [rad/s]
    uint8_t  afo_fc_div_fs;                                 ///< Current cyclic freq divided by Speed cycle freq [-]
    float    hfi_pll_est_omega;                             ///< Natural frequency of PLL speed estimate loop for HFI [Hz]
    float    hfi_pll_est_zeta;                              ///< Damping ratio of PLL speed estimate loop for HFI
    uint16_t hfi_posest_time;                               ///< Minimum initial position detection time [cycle]
    float    hfi_pf_threshold;                              ///< Threshold of PF whether finishing initial position detection
    uint8_t  hfi_pulsefreq_boot;                            ///< The ratio of the HFI frequency at boot to the current control frequency
    uint8_t  hfi_pulsefreq_drive;                           ///< The ratio of the HFI frequency at drive to the current control frequency
    uint16_t u2_est_timeout_cnt;                            ///< Timeout count for HFI estimation
    float    hfi_pulsevolt_boot;                            ///< The magnitude of injected voltage during Boot (initial position detection)
    float    hfi_pulsevolt_drive;                           ///< The magnitude of injected voltage during Drive
    float    hfi_mech_speed_slow_to_high;                   ///< The threshold mechanical speed from slow to high when using HFI [rad/s]
    float    hfi_mech_speed_high_to_slow;                   ///< The threshold mechanical speed from high to slow when using HFI [rad/s]
    motor_sensor_afo_slow_mode_t       afo_slow_mode;       ///< AFO slow mode selection
    motor_sensor_afo_standstill_mode_t afo_standstill_mode; ///< AFO slow mode selection
    motor_ipd_cfg_t ipd_cfg;                                ///< IPD configuration parameters
} motor_sensor_afo_extended_cfg_t;

/** Signals for AFO sensorless control */
typedef struct st_motor_sensor_afo_instance_signals_ctrl
{
    float   speed_el;                           ///< Estimated electrical speed [rad/s]
    float   angle_el;                           ///< Estimated electrical angle [rad]
    float   inner_control_period;               ///< Inner control cycle period [sec]
    float   outer_control_period;               ///< Outer control cycle period [sec]
    float   angle_err_el;                       ///< Estimated electrical angle error [rad]
    uint8_t speed_pi_status_flag;               ///< Flag for speed pi ctrl

    /* Openloop damping related variable */
    uint8_t flag_id_up_executed;                ///< Initial rotor pole position detection executed flag
    uint8_t flag_down_to_ol;                    ///< Open-loop drive transition flag
    float   ol_iq_down_step;                    ///< Q-axis current reference ramping down rate [A/control period]
    float   speed_el_damp_comp;                 ///< Speed compensation for open-loop damping [rad/s]
    float   speed_el_lpf;                       ///< Low-pass filtered electrical speed [rad/s]
    uint8_t state_id_ref;                       ///< D-axis current command state
    uint8_t state_iq_ref;                       ///< Q-axis current command state
    uint8_t state_estmode;                      ///< Estimation mode when using HFI
    float   speed_ref_el_ctrl;                  ///< Command electrical speed value [rad/s]
    motor_shared_pos_speed_to_inner_t to_inner; ///< Structure of data to be sent to inner loop

    motor_oldamp_sub_t  openloop_ctrl;          ///< Open-loop damping control structure
    motor_af_observer_t af_obs_ctrl;            ///< AFO control structure
    motor_hfi_pll_est_t hfi_pll_est_ctrl;       ///< PLL in HFI estimator control structure
    motor_hfi_est_t     hfi_ctrl;               ///< HFI control structure
    motor_ipd_ctrl_t    ipd_ctrl;               ///< IPD control structure
} motor_sensor_afo_instance_signals_ctrl_t;

/** AFO sensor instance control block */
typedef struct st_motor_sensor_afo_instance_ctrl
{
    uint32_t open;                                               ///< module open flag
    motor_sensor_afo_instance_signals_ctrl_t       signals;      ///< Signals and controls structure
    const motor_shared_inner_to_position_speed_t * p_from_inner; ///< pointer to data from inner loop
    motor_sensor_cfg_t const * p_cfg;                            ///< Angle related configuration structure
} motor_sensor_afo_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const motor_sensor_api_t g_motor_sensor_on_motor_sensor_afo;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_SENSOR_AFO_Open(motor_sensor_ctrl_t * const p_ctrl, motor_sensor_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_SENSOR_AFO_Close(motor_sensor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSOR_AFO_Reset(motor_sensor_ctrl_t * const p_ctrl);

fsp_err_t RM_MOTOR_SENSOR_AFO_ParameterUpdate(motor_sensor_ctrl_t * const      p_ctrl,
                                              motor_sensor_cfg_t const * const p_cfg);

fsp_err_t RM_MOTOR_SENSOR_AFO_AngleSpeedInit(motor_sensor_ctrl_t * const          p_ctrl,
                                             float                             ** pp_speed,
                                             float                             ** pp_angle,
                                             motor_sensor_data_exchange_t * const p_out_extra_data);

fsp_err_t RM_MOTOR_SENSOR_AFO_AngleSpeedCalc(motor_sensor_ctrl_t * const        p_ctrl,
                                             motor_sensor_input_inner_t * const p_input_inner,
                                             motor_sensor_input_outer_t * const p_input_outer);

fsp_err_t RM_MOTOR_SENSOR_AFO_PositionSpeedGet(motor_sensor_ctrl_t * const p_ctrl,
                                               float * const               p_pos,
                                               float * const               p_speed);

FSP_FOOTER

#endif                                 // RM_MOTOR_SENSOR_AFO_H

/*******************************************************************************************************************//**
 * @} (end addtogroup MOTOR_SENSOR_AFO)
 **********************************************************************************************************************/
