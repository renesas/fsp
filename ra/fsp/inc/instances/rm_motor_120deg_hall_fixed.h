/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************//**
 * @addtogroup RM_MOTOR_120DEG_HALL_FIXED
 * @{
 **********************************************************************************************************************/

#ifndef RM_MOTOR_120DEG_HALL_FIXED_H
#define RM_MOTOR_120DEG_HALL_FIXED_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

#include "r_three_phase_api.h"
#include "r_external_irq_api.h"
#include "rm_motor_hal_driver_api.h"
#include "rm_motor_120deg_hall_fixed_cfg.h"
#include "rm_motor_algorithm_api.h"
#include "rm_motor_mc_lib.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define MOTOR_120DEG_HALL_TIMES    (6U) ///< Number of 60 degree sections in 360 degrees

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Error information */
typedef enum e_rm_motor_120deg_hall_fixed_error
{
    MOTOR_120DEG_HALL_FIXED_ERROR_NONE                     = 0x0000,
    MOTOR_120DEG_HALL_FIXED_ERROR_OVER_CURRENT_HW          = 0x0001, ///< Hardware Detection entered
    MOTOR_120DEG_HALL_FIXED_ERROR_OVER_VOLTAGE             = 0x0002, ///< vdc High voltage
    MOTOR_120DEG_HALL_FIXED_ERROR_OVER_SPEED               = 0x0004, ///< The motor's speed limit has been exceeded
    MOTOR_120DEG_HALL_FIXED_ERROR_HALL_TIMEOUT             = 0x0008, ///< Unable to get value from hall sensor
    MOTOR_120DEG_HALL_FIXED_ERROR_BEMF_TIMEOUT             = 0x0010, ///< Back electromotive force cannot be obtained from the sensor
    MOTOR_120DEG_HALL_FIXED_ERROR_HALL_PATTERN             = 0x0020, ///< The hall pattern is different from what was expected
    MOTOR_120DEG_HALL_FIXED_ERROR_BEMF_PATTERN             = 0x0040, ///< The back electromotive force reception pattern is different from what was expected
    MOTOR_120DEG_HALL_FIXED_ERROR_LOW_VOLTAGE              = 0x0080, ///< vdc low voltage
    MOTOR_120DEG_HALL_FIXED_ERROR_OVER_CURRENT_SW          = 0x0100, ///< u,v,w, Which one is over limit
    MOTOR_120DEG_HALL_FIXED_ERROR_INDUCTION_CORRECT        = 0x0200, ///< The motor inductance setting is incorrect
    MOTOR_120DEG_HALL_FIXED_ERROR_ABNOMAL_OFFSET_VALUE     = 0x0400, ///< Current offset value (result) is exceeding n% or more
    MOTOR_120DEG_HALL_FIXED_ERROR_PHASE_CONNECTION_FAILURE = 0x0800, ///< Detects the difference of Duty waveform and current waveform
    MOTOR_120DEG_HALL_FIXED_ERROR_DISCONNECTION_DETECTION  = 0x1000, ///< Current value always 0A when duty outputs
    MOTOR_120DEG_HALL_FIXED_ERROR_MTPA_INCORRECT           = 0x2000, ///< MTPA Parameters incorrect error
    MOTOR_120DEG_HALL_FIXED_ERROR_FLUX_WEAKENING           = 0x4000, ///< Flux weakening error
    MOTOR_120DEG_HALL_FIXED_ERROR_UNKNOWN                  = 0xFFFF, ///< Does not exist error
} motor_120deg_hall_fixed_error_t;

typedef enum e_motor_120deg_hall_fixed_conduction_type
{
    MOTOR_120DEG_HALL_FIXED_CONDUCTION_TYPE_FIRST60 = 0,   ///< First 60 degree PWM
    MOTOR_120DEG_HALL_FIXED_CONDUCTION_TYPE_COMPLEMENTARY, ///< Complementary first 60 degree PWM
} motor_120deg_hall_fixed_conduction_type_t;

/** 120 control status */
typedef enum e_motor_120deg_hall_fixed_status
{
    MOTOR_120DEG_HALL_FIXED_STATUS_INACTIVE = 0, ///< 120 control status inactive
    MOTOR_120DEG_HALL_FIXED_STATUS_ACTIVE   = 1, ///< 120 control status active
} motor_120deg_hall_fixed_status_t;

/** Run mode */
typedef enum e_motor_120deg_hall_fixed_run_mode
{
    MOTOR_120DEG_HALL_FIXED_RUN_MODE_INIT  = 0, ///< Run mode init
    MOTOR_120DEG_HALL_FIXED_RUN_MODE_BOOT  = 1, ///< Run mode boot
    MOTOR_120DEG_HALL_FIXED_RUN_MODE_DRIVE = 2, ///< Run mode drive
} motor_120deg_hall_fixed_run_mode_t;

/** Rotation direction */
typedef enum e_motor_120deg_hall_fixed_rotation_direction
{
    MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CW  = 0, ///< Clockwise
    MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_CCW = 1, ///< Counter clockwise
    MOTOR_120DEG_HALL_FIXED_ROTATION_DIRECTION_MAX = 2, ///< Maximum value
} motor_120deg_hall_fixed_rotation_direction_t;

/** Speed reference status */
typedef enum e_motor_120deg_hall_fixed_speed_ref
{
    MOTOR_120DEG_HALL_FIXED_SPEED_REF_ZERO_CONST = 0, ///< Speed reference zero const
    MOTOR_120DEG_HALL_FIXED_SPEED_REF_OPENLOOP_1 = 1, ///< Speed reference openloop 1
    MOTOR_120DEG_HALL_FIXED_SPEED_REF_OPENLOOP_2 = 2, ///< Speed reference openloop 2
    MOTOR_120DEG_HALL_FIXED_SPEED_REF_OPENLOOP_3 = 3, ///< Speed reference openloop 3
    MOTOR_120DEG_HALL_FIXED_SPEED_REF_CHANGE     = 4, ///< Speed reference change
} motor_120deg_hall_fixed_speed_ref_t;

/** Voltage reference status */
typedef enum e_motor_120deg_hall_fixed_voltage_ref
{
    MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_ZERO_CONST = 0, ///< Voltage reference zero const
    MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_UP         = 1, ///< Voltage reference up
    MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_CONST      = 2, ///< Voltage reference const
    MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_OPENLOOP   = 3, ///< Voltage reference opneloop
    MOTOR_120DEG_HALL_FIXED_VOLTAGE_REF_PI_OUTPUT  = 4, ///< Voltage reference pi output
} motor_120deg_hall_fixed_voltage_ref_t;

/** Configuration parameters. */
typedef struct st_motor_120deg_hall_fixed_interface_cfg
{
    void const * p_context;            ///< Placeholder for user data.
    void const * p_extend;             ///< Pointer to extended configuration

    /* Callback function to perform at trajectory interrupt */
    void (* p_trajectory_callback)(void const * p_context, float * p_speed_ref);
} motor_120deg_hall_fixed_interface_cfg_t;

typedef struct st_motor_120deg_hall_fixed_signals_ctrl
{
    /* Control status and mode */
    motor_algorithm_control_mode_t control_mode;            ///< Current control mode
    uint32_t error_info;                                    ///< Error flags detected during control execution
    uint8_t  active;                                        ///< Flag to set active/inactive the speed control

    motor_120deg_hall_fixed_run_mode_t           run_mode;  ///< Drive mode (INIT/BOOT/DRIVE)
    motor_120deg_hall_fixed_rotation_direction_t direction; ///< Rotational direction (CW/CCW)
    uint8_t timeout_error_flag;                             ///< Timeout error status
    uint8_t pattern_error_flag;                             ///< Hall pattern error status
    uint8_t flag_wait_stop;                                 ///< Flag for waiting for motor stop

    /* Speed and voltage references */
    int32_t speed_mech_ref;                                 ///< Speed reference value [q15 pu]
    int32_t speed_mech;                                     ///< Mechanical speed used by control loop [q15 pu]
    int32_t ref_speed_ctrl;                                 ///< Motor speed reference for PI control [q15 pu]
    int32_t v_ref;                                          ///< Voltage reference (output of speed PI control) Q28

    /* PI control related */
    int32_t pi_speed_err;                                   ///< PI control error [q28 pu]
    int32_t pi_i_term;                                      ///< PI control integral term [q28 pu]

    /* Speed reference and voltage reference status */
    motor_120deg_hall_fixed_speed_ref_t   flag_speed_ref;   ///< Speed reference flag
    motor_120deg_hall_fixed_voltage_ref_t flag_voltage_ref; ///< Voltage reference flag

    /* Timer and counter */
    uint32_t cnt_speed_pi;                                  ///< Counter for period of speed PI control
    uint32_t cnt_wait_stop;                                 ///< Counter for waiting motor stop
    uint32_t cnt_timeout;                                   ///< Counter for timeout error
    uint32_t hall_timer_cnt;                                ///< Value of timer counter
    uint32_t pre_hall_timer_cnt;                            ///< Previous value of timer counter
    int32_t  timer_cnt_ave;                                 ///< Counts for 360 degrees
    uint32_t timer_cnt_buf[MOTOR_120DEG_HALL_TIMES];        ///< Counts for 60 degrees
    uint32_t timer_cnt_num;                                 ///< Array element number before 360 degrees

    /* Hall signal processing */
    motor_hal_driver_phase_pattern_t v_pattern;             ///< Voltage pattern
    uint32_t hall_intr_cnt;                                 ///< For start timing of speed calculation
    uint32_t adc_interrupt_cnt;                             ///< Number of ADC interrupt processing
} motor_120deg_hall_fixed_signals_ctrl_t;

/** Extended data configuration for motor 120 control hall */
typedef struct st_motor_120deg_hall_fixed_extended_data_cfg
{
    /*  Motor Basic Parameters  */
    uint16_t motor_pole_pairs;                                 ///< Motor pole pairs count
    motor_120deg_hall_fixed_conduction_type_t conduction_type; ///< Conduction type (First 60 / Complementary)

    /*  Hardware Configuration  */
    bsp_io_port_pin_t port_hall_sensor_u;                      ///< Hall sensor port U
    bsp_io_port_pin_t port_hall_sensor_v;                      ///< Hall sensor port V
    bsp_io_port_pin_t port_hall_sensor_w;                      ///< Hall sensor port W
    uint32_t          hall_wait_cnt;                           ///< Wait counts for speed calculation
    uint32_t          hall_interrupt_mask_value;               ///< Hall interrupt mask value

    /*  Control Parameters  */
    int32_t  start_v_ref;                                      ///< Reference voltage for boot mode [Q28]
    uint32_t stop_judge_time;                                  ///< Stop judge time
    uint32_t timeout_cnt;                                      ///< Timeout counter

    /*  Voltage Control Parameters  */
    int32_t drive_v_ref_max;                                   ///< Maximum drive voltage [Q28]
    int32_t drive_v_ref_min;                                   ///< Minimum drive voltage [Q28]

    /*  Speed Control Parameters  */
    int32_t  max_speed;                                        ///< Maximum speed [rpm]
    int32_t  min_speed;                                        ///< Minimum speed limit [Q15 pu]
    int32_t  speed_mech_change_limit;                          ///< Speed reference change per control period [Q15 pu]
    uint32_t speed_pi_decimation;                              ///< Speed PI decimation counter
    uint32_t free_run_timer_freq;                              ///< Free run timer frequency [MHz]

    /*  PI Control Parameters  */
    int32_t pi_ctrl_kp;                                        ///< PI control proportional gain [Q28]
    int32_t pi_ctrl_ki;                                        ///< PI control integral gain [Q28]
    int32_t pi_ctrl_ilimit;                                    ///< PI control integral limit [Q28]

    /*  Error Detection Limits  */
    int32_t overcurrent_limit;                                 ///< Over-current detection limit [Q28]
    int32_t overvoltage_limit;                                 ///< Over-voltage detection limit [Q28]
    int32_t lowvoltage_limit;                                  ///< Low-voltage detection limit [Q28]
    int32_t overspeed_limit;                                   ///< Over-speed detection limit [Q15]
} motor_120deg_hall_fixed_extended_data_cfg_t;

/** Extended configurations for motor 120 control hall */
typedef struct st_motor_120deg_hall_fixed_extended_cfg
{
    /*  Configuration Data  */
    motor_120deg_hall_fixed_extended_data_cfg_t data;                      ///< Configuration data parameters

    /*  Interface Configuration  */
    motor_120deg_hall_fixed_interface_cfg_t const * p_motor_interface_cfg; ///< Outer loop configuration

    /*  Hardware Instance References  */
    external_irq_instance_t const * p_u_hall_irq_instance;                 ///< U phase Hall IRQ instance
    external_irq_instance_t const * p_v_hall_irq_instance;                 ///< V phase Hall IRQ instance
    external_irq_instance_t const * p_w_hall_irq_instance;                 ///< W phase Hall IRQ instance
    timer_instance_t const        * p_timer_instance_speed_calc;           ///< Timer instance for speed calculation

    /*  Motor Driver Instance Reference  */
    motor_hal_driver_instance_t const * p_hal_driver_instance;             ///< Motor driver instance

    /*  Callback Function  */
    void (* p_callback)(motor_algorithm_callback_args_t * p_args);         ///< User callback function
} motor_120deg_hall_fixed_extended_cfg_t;

/** 120 control hall instance control block */
typedef struct st_motor_120deg_hall_fixed_instance_ctrl
{
    uint32_t open;                                  ///< Vector control open flag
    uint8_t  motor_status;                          ///< Motor Status
    motor_120deg_hall_fixed_signals_ctrl_t signals; ///< Motor control instance signals
    motor_algorithm_cfg_t const          * p_cfg;   ///< Pointer of configuration structure

    int32_t           speed_calc_base_hz;           ///< Free run timer frequency for speed calculation (Hz)
    timer_direction_t timer_direction;              ///< Hold timer direction
} motor_120deg_hall_fixed_instance_ctrl_t;

/**********************************************************************************************************************
 * Exported global variables
 **********************************************************************************************************************/

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in interface API structure for this instance. */
extern const motor_algorithm_api_t g_motor_algorithm_on_motor_120deg_hall;

/** @endcond */

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Open(motor_algorithm_ctrl_t * const      p_ctrl,
                                          motor_algorithm_cfg_t const * const p_cfg);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Close(motor_algorithm_ctrl_t * const p_ctrl);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Reset(motor_algorithm_ctrl_t * const p_ctrl);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Run(motor_algorithm_ctrl_t * const p_ctrl);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_Stop(motor_algorithm_ctrl_t * const p_ctrl);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_ControlModeGet(motor_algorithm_ctrl_t * const   p_ctrl,
                                                    motor_algorithm_control_mode_t * p_control_mode);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_ControlModeSet(motor_algorithm_ctrl_t * const p_ctrl,
                                                    motor_algorithm_control_mode_t control_mode);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_StatusGet(motor_algorithm_ctrl_t * const p_ctrl, uint8_t * const p_status);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_WaitStopFlagGet(motor_algorithm_ctrl_t * const p_ctrl, uint8_t * const p_flag);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_ParameterUpdate(motor_algorithm_ctrl_t * const      p_ctrl,
                                                     motor_algorithm_cfg_t const * const p_cfg);
fsp_err_t RM_MOTOR_120DEG_HALL_FIXED_ErrorGet(motor_algorithm_ctrl_t * const p_ctrl, uint32_t * p_error_flags);

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER

#endif                                 /* RM_MOTOR_120DEG_HALL_FIXED_H */

/*******************************************************************************************************************//**
 * @} (end addtogroup RM_MOTOR_120DEG_HALL_FIXED)
 **********************************************************************************************************************/
