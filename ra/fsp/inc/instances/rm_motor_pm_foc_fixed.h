/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @addtogroup RM_MOTOR_PM_FOC_FIXED
 * @{
 **********************************************************************************************************************/

#ifndef RM_PM_FOC_FIXED_H
#define RM_PM_FOC_FIXED_H

#if !defined(CCAL_QINT)
 #error "rm_motor_pm_foc_fixed.h requires CCAL_QINT. Use rm_motor_pm_foc.h for floating-point builds."
#endif

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_motor_tuner_api.h"
#include "rm_motor_algorithm_api.h"
#include "rm_motor_shared_data_foc.h"
#include "rm_motor_shared_pos_speed_data.h"
#include "rm_motor_pm_foc_outer_fnc_fixed.h"

/* Include CCAL types for QINT build */
#ifdef CCAL_QINT
 #include "rm_motor_shared_ccal_types.h"
#endif
#include "rm_motor_shared_pu_param.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define MOTOR_PM_FOC_SHARED_BUFFER_COUNT    (2U) ///< Number of double-buffered shared data structures

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Error information */
typedef enum e_rm_motor_pm_foc_fixed_error
{
    MOTOR_PM_FOC_ERROR_NONE                     = 0x0000, ///< No error
    MOTOR_PM_FOC_ERROR_OVER_CURRENT_HW          = 0x0001, ///< Hardware Detection entered
    MOTOR_PM_FOC_ERROR_OVER_VOLTAGE             = 0x0002, ///< vdc High voltage
    MOTOR_PM_FOC_ERROR_OVER_SPEED               = 0x0004, ///< The motor's speed limit has been exceeded
    MOTOR_PM_FOC_ERROR_HALL_TIMEOUT             = 0x0008, ///< Unable to get value from hall sensor
    MOTOR_PM_FOC_ERROR_BEMF_TIMEOUT             = 0x0010, ///< Back electromotive force cannot be obtained from the sensor
    MOTOR_PM_FOC_ERROR_HALL_PATTERN             = 0x0020, ///< The hall pattern is different from what was expected
    MOTOR_PM_FOC_ERROR_BEMF_PATTERN             = 0x0040, ///< The back electromotive force reception pattern is different from what was expected
    MOTOR_PM_FOC_ERROR_LOW_VOLTAGE              = 0x0080, ///< vdc low voltage
    MOTOR_PM_FOC_ERROR_OVER_CURRENT_SW          = 0x0100, ///< u,v,w, Which one is over limit
    MOTOR_PM_FOC_ERROR_INDUCTION_CORRECT        = 0x0200, ///< The motor inductance setting is incorrect
    MOTOR_PM_FOC_ERROR_ABNOMAL_OFFSET_VALUE     = 0x0400, ///< Current offset value (result) is exceeding n% or more
    MOTOR_PM_FOC_ERROR_PHASE_CONNECTION_FAILURE = 0x0800, ///< Detects the difference of Duty waveform and current waveform
    MOTOR_PM_FOC_ERROR_DISCONNECTION_DETECTION  = 0x1000, ///< Current value always 0A when duty outputs
    MOTOR_PM_FOC_ERROR_MTPA_INCORRECT           = 0x2000, ///< MTPA Parameters incorrect error
    MOTOR_PM_FOC_ERROR_FLUX_WEAKENING           = 0x4000, ///< Flux weakening error
    MOTOR_PM_FOC_ERROR_UNKNOWN                  = 0xFFFF, ///< Does not exist error
} motor_error_pm_foc_fixed_t;

/** Configuration parameters. */
typedef struct st_motor_pm_foc_inner_fixed_cfg
{
    void const * p_context;            ///< Placeholder for user data
    void const * p_extend;             ///< Pointer to extended configuration
} motor_pm_foc_inner_fixed_cfg_t;

/** Configuration parameters. */
typedef struct st_pm_foc_motor_outer_fixed_cfg
{
    void const * p_context;            ///< Placeholder for user data.
    void const * p_extend;             ///< Pointer to extended configuration

    /* Callback function to perform at trajectory interrupt */
    void (* p_trajectory_callback)(void const * p_context, float * p_speed_ref);
} motor_pm_foc_outer_fixed_cfg_t;

/** Sample delay compensation enable/disable selection */
typedef enum  e_motor_inner_fixed_sample_delay_compensation
{
    MOTOR_INNER_SAMPLE_DELAY_COMPENSATION_DISABLE = 0, ///< Sample delay compensation disabled
    MOTOR_INNER_SAMPLE_DELAY_COMPENSATION_ENABLE  = 1  ///< Sample delay compensation enabled
} motor_inner_fixed_sample_delay_compensation_t;

/** Sensor slot selection for inner control */
typedef enum  e_motor_inner_fixed_sensor_selected_slot
{
    MOTOR_INNER_SLOT_1_ENABLE = 0,     ///< Use sensor slot 1
    MOTOR_INNER_SLOT_2_ENABLE = 1      ///< Use sensor slot 2
} motor_inner_fixed_sensor_selected_slot_t;

/** Structure to retrieve motor voltage references */
typedef struct st_motor_inner_fixed_get_voltage
{
    ccal_num_t v_u_ref;                ///< U phase voltage reference [V]
    ccal_num_t v_v_ref;                ///< V phase voltage reference [V]
    ccal_num_t v_w_ref;                ///< W phase voltage reference [V]
    ccal_num_t v_d_ref;                ///< d-axis voltage reference
    ccal_num_t v_q_ref;                ///< q-axis voltage reference
} motor_inner_fixed_get_voltage_t;

/** Control mode data structure from inner to outer loop */
typedef struct st_motor_mode_fixed_inner_to_outer
{
    ccal_num_t id_ref_ow;              ///< d-axis current reference overwrite value in QINT PU
    ccal_num_t iq_ref_ow;              ///< q-axis current reference overwrite value in QINT PU
    uint8_t    mode_outer;             ///< Control mode specification for outer loop
} motor_mode_fixed_inner_to_outer_t;

/** Outer loop function pointer type definition */
typedef void (OuterLoopFunction)(void * p_ctrl, void * p_cfg);

/** Outerloop Function Pointer Table */
typedef struct motor_pm_foc_outer_fixed_loop_func_table
{
    OuterLoopFunction * control_mode_ctrl; ///< Position/Speed control function pointer
    OuterLoopFunction * mtpa_ctrl;         ///< MTPA (Maximum Torque Per Ampere) control function pointer
    OuterLoopFunction * fw_ctrl;           ///< Fluxweak Control function pointer
    OuterLoopFunction * spdobsv_ctrl;      ///< Speed Observer function pointer
} motor_pm_foc_outer_fixed_loop_func_table_t;

/** Design parameter structure for outer control */
typedef struct motor_outer_fixed_design_params
{
    float speed_omega;                 ///< Natural frequency[Hz] for speed loop gain design
    float speed_zeta;                  ///< Damping ratio for speed loop gain design
    float observer_omega;              ///< Natural frequency[Hz] for speed observer and extended observer
    float observer_zeta;               ///< Damping ratio for speed observer
} motor_outer_fixed_design_params_t;

/** Outer control status enumeration */
typedef enum  e_motor_outer_fixed_ctrl_status
{
    MOTOR_SPEED_FIXED_CTRL_STATUS_INIT = 0, ///< Speed control initialization state
    MOTOR_SPEED_FIXED_CTRL_STATUS_BOOT,     ///< Speed control bootstrap state
    MOTOR_SPEED_FIXED_CTRL_STATUS_RUN,      ///< Speed control running state
} motor_outer_fixed_ctrl_status_t;

/** Motor outer control instance control block */
typedef struct st_motor_pm_foc_outer_fixed_instance_signals_ctrl
{
    uint32_t   error_info;                             ///< Error flags detected during outer loop execution
    uint8_t    active;                                 ///< Flag to set active/inactive the speed control
    ccal_num_t i_q_ref_disturbance;                    ///< Anti disturbance Q-axis current reference in CCAL domain (set by extobsrv_ctrl)
    ccal_num_t speed_mech_que_ref;                     ///< Command speed value for speed PI control[rad/s]

    /* This speeds required to upgrade to a higher-level API*/
    float speed_mech_ref;                              ///< Low-pass filtered speed [rad/s]
    float speed_mech;                                  ///< Mechanical Speed used by outer control loop [rad/s]

    ccal_num_t speed_mech_ccal;                        ///< Measured mechanical speed in CCAL domain (set once per outer cycle, used by all speed-filter variants)
    ccal_num_t speed_ref_que_mech;                     ///< Command speed value for speed PI control in CCAL domain
    ccal_num_t speed_ref_mech;                         ///< Speed reference value in CCAL domain
    ccal_num_t speed_mech_lpf;                         ///< Low-pass filtered speed in CCAL domain (feeds speed PI directly)

    /* Flux Weakening related variables */
    motor_flux_weakening_t flux_weakening_ctrl;        ///< Flux-weakening control data

    motor_mode_fixed_inner_to_outer_t inner_mode_data; ///< control mode data from inner loop (request to overwrite references)
    pi_ctrl_t speed_pi_ctrl;                           ///< Speed PI controller data

    /* Speed observer related */
    motor_common_lpf_t  speed_lpf_ctrl;                ///< Speed low-pass filter data
    motor_spdobserver_t speed_observer_ctrl;           ///< Speed observer data
    motor_extobserver_t extobserver_ctrl;              ///< Disturbance torque/speed observer data
} motor_pm_foc_outer_fixed_instance_signals_ctrl_t;

typedef struct st_motor_pm_foc_outer_fixed_instance_ctrl
{
    motor_pm_foc_outer_fixed_instance_signals_ctrl_t signals;                               ///< Motor outer control instance control block
    motor_pm_foc_outer_fixed_cfg_t const           * p_cfg;                                 ///< Pointer to configuration structure

    /* cyclic timer callback */
    timer_callback_args_t timer_args;                                                       ///< Cyclic timer callback

    motor_sensor_instance_t const * p_sensor_active_instance;                               ///< Sensor instance used for controlling the motor
#ifdef CCAL_QINT
    ccal_num_t * p_speed_el;                                                                ///< Sensor QINT electrical speed, resolved once by rm_motor_outer_init()
#endif

    /* pointers to shared data */
    const motor_shared_inner_to_outer_foc_t * p_from_inner;                                 ///< Pointer to Input data structure
    motor_shared_outer_to_inner_foc_t       * p_to_inner[MOTOR_PM_FOC_SHARED_BUFFER_COUNT]; ///< Pointer to Output data structure -- two pointers to manage inner loop interrupting outer loop
    motor_shared_outer_to_inner_foc_t       * p_to_inner_active;                            ///< Active output pointer
    motor_shared_outer_to_inner_foc_t       * p_to_inner_copy;                              ///< Buffered pointer
} motor_pm_foc_outer_fixed_instance_ctrl_t;

/** Motor inner control instance control block */
typedef struct st_motor_pm_foc_inner_fixed_instance_signals_ctrl
{
    uint32_t error_info;                                 ///< Error flags detected during inner loop execution
    uint8_t  active;                                     ///< Flag to set active/inactive the current control
    motor_algorithm_control_mode_t control_mode;         ///< Current control mode

    motor_shared_inner_to_position_speed_t to_pos_speed; ///< Data structure for sensor module (it includes iu, iv, iw)
    pi_ctrl_t               id_pi_ctrl;                  ///< D-axis current PI controller
    pi_ctrl_t               iq_pi_ctrl;                  ///< Q-axis current PI controller
    motor_volt_error_comp_t vcomp_ctrl;                  ///< Voltage error compensation data

    ccal_num_t angle_el;                                 ///< Electrical rotor angle in CCAL domain
    ccal_num_t speed_el;                                 ///< Electrical rotor speed in CCAL domain
    ccal_num_t v_d_ref;                                  ///< D-axis voltage reference (PI output) in CCAL domain
    ccal_num_t v_q_ref;                                  ///< Q-axis voltage reference (PI output) in CCAL domain
    ccal_num_t i_d;                                      ///< Measured d-axis current in CCAL domain (feedback)
    ccal_num_t i_q;                                      ///< Measured q-axis current in CCAL domain (feedback)
    ccal_num_t v_dc;                                     ///< DC bus voltage in CCAL domain (QINT PU)
    ccal_num_t sample_delay_period_magnitude;            ///< Cached inner_control_period * period_magnitude_value
    ccal_num_t v_u_ref;                                  ///< U phase voltage reference in CCAL domain (no float round-trip)
    ccal_num_t v_v_ref;                                  ///< V phase voltage reference in CCAL domain (no float round-trip)
    ccal_num_t v_w_ref;                                  ///< W phase voltage reference in CCAL domain (no float round-trip)
} motor_pm_foc_inner_fixed_instance_signals_ctrl_t;

/** Motor inner control instance control block */
typedef struct st_motor_pm_foc_inner_fixed_instance_ctrl
{
    motor_pm_foc_inner_fixed_instance_signals_ctrl_t signals;                               ///< Motor inner control instance control block
    motor_pm_foc_inner_fixed_cfg_t const           * p_cfg;                                 ///< Pointer to configuration structure

    motor_sensor_instance_t const     * p_sensor_instance;                                  ///< Angle sensor instance (Slot 1)
    motor_sensor_instance_t const     * p_sensor_instance2;                                 ///< Angle sensor instance (Slot 2)
    motor_hal_driver_instance_t const * p_hal_driver_instance;                              ///< Motor driver instance

    /* pointers to shared data */
    ccal_num_t * p_angle_el;                                                                ///< Pointer to electrical angle in QINT (connected to sensor module)
    ccal_num_t * p_speed_el;                                                                ///< Pointer to electrical speed in QINT PU (connected to sensor module)
    const motor_shared_pos_speed_to_inner_t * p_from_pos_speed;                             ///< Pointer to data from position speed to inner

    /* Sensor monitor pointers */
    ccal_num_t * p_speed_el_monitor;                                                        ///< Pointer to Speed monitoring value QINT PU
    ccal_num_t * p_angle_el_monitor;                                                        ///< Pointer to Rotor angle monitoring value QINT
    const motor_shared_outer_to_inner_foc_t * p_from_outer;                                 ///< Pointer to Input data structure
    motor_shared_inner_to_outer_foc_t       * p_to_outer[MOTOR_PM_FOC_SHARED_BUFFER_COUNT]; ///< Pointer to Output data structure
    motor_shared_inner_to_outer_foc_t       * p_to_outer_active;                            ///< Active output pointer
    motor_shared_inner_to_outer_foc_t       * p_to_outer_copy;                              ///< Output data working pointer(p_output[0], p_output[1] selected)
} motor_pm_foc_inner_fixed_instance_ctrl_t;

/* motor_per_unit_parameter_t moved to L3 rm_motor_shared_pu_param.h (Phase 2b'):
 * the sensor modules need the same contract without depending on this PM-FOC-specific header. */

// **  Q-axis current controller parameters in Q-format */
typedef struct st_motor_q_parameter_PI_gain
{
    uint8_t u1_q_acr_kp;               ///< Q-format of proportional inner loop
    uint8_t u1_q_acr_ki;               ///< Q-format of integral inner loop
    uint8_t u1_q_asr_kp;               ///< Q-format of proportional outer loop
    uint8_t u1_q_asr_ki;               ///< Q-format of integral outer loop
} motor_q_parameter_PI_gain_t;

// ** Fixed configuration parameters for PM FOC control */
typedef struct st_motor_pm_foc_fixed_cfg
{
    motor_per_unit_parameter_t  pu_param; ///< Per-unit parameters
    motor_q_parameter_PI_gain_t q_param;  ///< Q-axis current controller parameters
} motor_pm_foc_fixed_cfg_t;

/** Extended configurations for motor PM FOC control */
typedef struct st_motor_pm_foc_fixed_extended_data_cfg
{
    float comp_v[MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE];                     ///< Voltage error compensation table: voltage axis
    float comp_i[MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE];                     ///< Voltage error compensation table: current axis
    float comp_vdc_ref;                                                     ///< Voltage error compensation: DC bus reference voltage for table
    float comp_limit_factor;                                                ///< Voltage error compensation: limit factor
    motor_volt_error_comp_select_t                vcomp_enable;             ///< Enable/disable voltage error compensation
    motor_inner_fixed_sample_delay_compensation_t sample_delay_comp_enable; ///< Enable/disable sample delay compensation
    motor_inner_fixed_sensor_selected_slot_t      sensor_slot;              ///< Selected sensor slot

    ccal_num_t outer_control_period;                                        ///< Speed control period [sec]
    ccal_num_t speed_mech_change_limit;                                     ///< Maximum speed reference change rate in CCAL domain (QINT PU)
    ccal_num_t speed_mech_cmd_limit;                                        ///< Maximum speed command value in CCAL domain (QINT PU)
    ccal_num_t overspeed_limit;                                             ///< Over-speed detection limit in CCAL domain (QINT PU)
    ccal_num_t fw_threshold_speed_mech;                                     ///< Flux weakening activation threshold in mechanical-speed PU

    ccal_num_t speed_lpf_omega_t;                                           ///< Speed LPF omega*t coefficient
    ccal_num_t speed_lpf_gain_ka;                                           ///< Speed LPF feedback coefficient
    ccal_num_t speed_lpf_gain_kb;                                           ///< Speed LPF input coefficient
    ccal_num_t iq_limit;                                                    ///< Limit of q-axis current [A]

    /* CCAL domain (QINT PU) versions of error detection limits for use in hot path */
    ccal_num_t current_limit;                                               ///< Current limit [A]
    ccal_num_t period_magnitude_value;                                      ///< Period magnification value for sampling delay compensation
    ccal_num_t inner_control_period;                                        ///< Current control period [usec]
    ccal_num_t overcurrent_limit;                                           ///< Over-current limit in CCAL domain (Q28, PU)
    ccal_num_t overvoltage_limit;                                           ///< Over-voltage limit in CCAL domain (Q28, PU)
    ccal_num_t lowvoltage_limit;                                            ///< Low-voltage limit in CCAL domain (Q28, PU)
} motor_pm_foc_fixed_extended_data_cfg_t;

typedef struct st_motor_pm_foc_fixed_extended_cfg
{
    motor_pm_foc_fixed_extended_data_cfg_t     data;
    motor_pm_foc_inner_fixed_instance_ctrl_t * pm_foc_inner_instance_ctrl; ///< Inner control instance
    motor_pm_foc_outer_fixed_instance_ctrl_t * pm_foc_outer_instance_ctrl; ///< Outer control instance

    motor_parameter_si_t              * pm_motor_parameter;                ///< Motor parameters (SI, source: written by L1/ICS)
    motor_parameter_pu_t              * pm_motor_parameter_pu;             ///< Motor parameters (PU/Q, derived by L2, read-only for L3)
    motor_design_param_t              * pm_inner_design_parameter;         ///< Inner loop design parameters
    motor_outer_fixed_design_params_t * pm_outer_design_parameter;         ///< Design parameter for speed control

    motor_shared_buffer_foc_t                * p_shared_data;              ///< Pointer to shared data buffer
    motor_pm_foc_outer_fixed_loop_func_table_t outerfunc_table;            ///< Outerloop Function Pointer Table

    /* Callback function */
    void (* p_callback)(motor_algorithm_callback_args_t * p_args);         ///< User callback function

    motor_tuner_instance_t const         * p_tuner_instance;               ///< Tuner instance for parameter adjustment
    motor_pm_foc_outer_fixed_cfg_t const * p_motor_outer_cfg;              ///< Outer loop configuration
    motor_pm_foc_inner_fixed_cfg_t const * p_motor_inner_cfg;              ///< Inner loop configuration
    motor_pm_foc_fixed_cfg_t const       * p_motor_fixed_data_cfg;         ///< Fixed configuration (if needed)
} motor_pm_foc_fixed_extended_cfg_t;

/** PM FOC control instance control block */
typedef struct st_motor_pm_foc_fixed_instance_ctrl
{
    uint32_t open;                                                    ///< Vector control open flag
    uint8_t  sensor_control_mode;                                     ///< Sensor control mode
    uint8_t  motor_status;                                            ///< Motor Status
    motor_pm_foc_inner_fixed_instance_ctrl_t * p_inner_instance_ctrl; ///< Pointer to inner control instance
    motor_pm_foc_outer_fixed_instance_ctrl_t * p_outer_instance_ctrl; ///< Pointer to outer control instance
    motor_algorithm_cfg_t const              * p_cfg;
} motor_pm_foc_fixed_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance. */
extern const motor_algorithm_api_t g_motor_algorithm_on_motor_pm_foc_fixed;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_PM_FOC_FIXED_Open(motor_algorithm_ctrl_t * const p_ctrl, motor_algorithm_cfg_t const * const p_cfg);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_Close(motor_algorithm_ctrl_t * const p_ctrl);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_Reset(motor_algorithm_ctrl_t * const p_ctrl);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_Run(motor_algorithm_ctrl_t * const p_ctrl);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_Stop(motor_algorithm_ctrl_t * const p_ctrl);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_ControlModeGet(motor_algorithm_ctrl_t * const   p_ctrl,
                                               motor_algorithm_control_mode_t * p_control_mode);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_ControlModeSet(motor_algorithm_ctrl_t * const p_ctrl,
                                               motor_algorithm_control_mode_t control_mode);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_StatusGet(motor_algorithm_ctrl_t * const p_ctrl, uint8_t * const p_status);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_ParameterUpdate(motor_algorithm_ctrl_t * const      p_ctrl,
                                                motor_algorithm_cfg_t const * const p_cfg);
fsp_err_t RM_MOTOR_PM_FOC_FIXED_ErrorGet(motor_algorithm_ctrl_t * const p_ctrl, uint32_t * p_error_flags);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 // RM_PM_FOC_FIXED_H

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_MOTOR_PM_FOC_FIXED)
 **********************************************************************************************************************/
