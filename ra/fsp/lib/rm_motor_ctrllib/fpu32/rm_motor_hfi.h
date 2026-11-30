/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_HFI_H
#define RM_MOTOR_HFI_H

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/
#define MOTOR_HFI_ANG_THRESHOLD                     (0.009F)   /* Absolute angle change threshold for convergence [rad] */
#define MOTOR_HFI_CONVERGENCE_COUNT                 (10)       /* Angle convergence count required to complete position estimation */
#define MOTOR_HFI_TABLE_SIZE                        (8)        /* Number of samples in each injected-current table */
#define MOTOR_HFI_SLOW_TO_HIGH_WAIT_TIME            (100)      /* Wait counter threshold for Slow-to-High transition */
#define MOTOR_HFI_HIGH_TO_SLOW_WAIT_TIME            (100)      /* Wait counter threshold for High-to-Slow transition */
#define MOTOR_HFI_CHARGECNT_TOHIGH                  (2)        /* Transition count required to enter High mode */
#define MOTOR_HFI_CHARGECNT_TOSLOW                  (1)        /* Transition count required to enter Slow mode */
#define MOTOR_HFI_PF_START_CNT                      (25)       /* Wait counter threshold before starting PF calculation */

#define     MOTOR_SENSOR_ERROR_NONE                 0x00000000 /* No sensor error */
#define     MOTOR_SENSOR_ERROR_HFI_FAIL_POLES       0x00000100 /* HFI polarity detection failure flag */
#define     MOTOR_SENSOR_ERROR_HFI_FAIL_POSITION    0x00000200 /* HFI position estimation convergence failure flag */
#define     MOTOR_SENSOR_ERROR_HFI_MASK             0xFFFFFF00 /* Mask for HFI sensor error bits */

/*********************************************************************************************************************
 * Typedef definitions
 *********************************************************************************************************************/

typedef struct st_motor_hfi_est
{
    uint16_t u2_ang_est_count;                    ///< Cycle count during initial position detection
    uint16_t u2_estmode_state_chg_cnt;            ///< Wait count during transition between Slow and High
    uint8_t  u1_div_ang_cnt;                      ///< Convergence count for angle during initial position detection
    uint8_t  u1_pf_calculated;                    ///< Completed flag of calculation for polarity detection
    uint8_t  u1_posest_calculated;                ///< Completed flag of convergence of angle estimation during initial position detection
    uint8_t  u1_pulse_freq;                       ///< The ratio of the HFI frequency
    uint8_t  u1_cur_chg_cnt;                      ///< Count of transition between Slow and High
    uint8_t  u1_pulse_cnt;                        ///< Count of same-direction voltage applications per injected-voltage cycle
    uint8_t  u1_pulse_sign;                       ///< The direction of injected voltage, 0 : minus, 1 : plus
    uint8_t  u1_pf_start_cnt;                     ///< Wait count before starting PF calculation
    float    f4_div_ang;                          ///< Difference between new angle and old angle from HFI
    float    f4_last_ang;                         ///< Last estimation angle
    float    f4_pf;                               ///< PF reperesents the change in current response resulting from magnetic saturation
    float    f4_volt_pulse_inj;                   ///< The magnitude of injected voltage
    float    f4_array_id_p[MOTOR_HFI_TABLE_SIZE]; ///< Table of detected d-axis current under injecteing HFI for positive side
    float    f4_array_id_n[MOTOR_HFI_TABLE_SIZE]; ///< Table of detected d-axis current under injecteing HFI for negative side
    float    f4_array_iq_p[MOTOR_HFI_TABLE_SIZE]; ///< Table of detected q-axis current under injecteing HFI for positive side
    float    f4_array_iq_n[MOTOR_HFI_TABLE_SIZE]; ///< Table of detected q-axis current under injecteing HFI for negative side
    float    f4_delta_id;                         ///< Delta of d-axis current
    float    f4_delta_iq;                         ///< Delta Iq
    float    f4_delta_ang;                        ///< Estimation error of angle used in HFI
    float    f4_ref_pulse_inj;                    ///< The injected voltage
    float    f4_id_ad_ave;                        ///< Average of d-axis current
    float    f4_iq_ad_ave;                        ///< Average of q-axis current
    float    f4_id_peak_p;                        ///< Peak of d-axis current during injecting voltage for positive side
    float    f4_id_peak_n;                        ///< Peak of d-axis current during injecting voltage for negative side
    float    f4_pf_last_idc_plus;                 ///< Last positive value of peak of d-axis current for PF
    float    f4_pf_last_idc_minus;                ///< Last negative value of peak of d-axis current for PF
    float    f4_ctrl_period;                      ///< Control period
    float    f4_boot_pulse_vd_inj;                ///< The magnitude of injected voltage during Boot (initial positin detection)
    float    f4_drive_pulse_vd_inj;               ///< The magnitude of injected voltage during Drive
    uint8_t  u1_boot_pulse_freq;                  ///< The ratio of the HFI frequency at boot to the current control frequency
    uint8_t  u1_drive_pulse_freq;                 ///< The ratio of the HFI frequency at drive to the current control frequency
} motor_hfi_est_t;

typedef struct st_motor_hfi_pll_est
{
    float f4_kp_est_speed;             ///< The proportional gain for PLL
    float f4_ki_est_speed;             ///< The integral gain for PLL
    float f4_i_est_speed;              ///< The integrator for PLL
} motor_hfi_pll_est_t;

/***********************************************************************************************************************
 * Exported global functions (to be accessed by other files)
 ***********************************************************************************************************************/

/**********************************************************************************************************************
 * Public Function Prototypes
 **********************************************************************************************************************/
void rm_motor_hfi_init(motor_hfi_est_t * p_hfi);
void rm_motor_hfi_reset(motor_hfi_est_t * p_hfi);
void rm_motor_hfi_save_current(motor_hfi_est_t * p_hfi, float f4_id_ad, float f4_iq_ad);
void rm_motor_hfi_vd_pulse_injection(motor_hfi_est_t * p_hfi);
void rm_motor_hfi_calc_current(motor_hfi_est_t * p_hfi);
void rm_motor_hfi_calc_pf(motor_hfi_est_t * p_hfi);
void rm_motor_hfi_calc_dtheta(motor_hfi_est_t * p_hfi, float f4_ld, float f4_lq);
void rm_motor_hfi_pll(motor_hfi_pll_est_t * p_hfi_pll_est, float f4_phase_err, float * p_f4_speed);
void rm_motor_hfi_pll_gain_calc(motor_hfi_pll_est_t * p_hfi_pll_est,
                                float                 f4_pll_est_omega,
                                float                 f4_pll_est_zeta,
                                float                 f4_ctrl_period);
void rm_motor_hfi_pll_reset(motor_hfi_pll_est_t * p_hfi_pll_est);
void rm_motor_hfi_parameter_update(motor_hfi_est_t * p_hfi,
                                   float             f4_boot_pulse_vd_inj,
                                   float             f4_drive_pulse_vd_inj,
                                   uint8_t           u1_boot_pulse_freq,
                                   uint8_t           u1_drive_pulse_freq,
                                   float             f4_ctrl_period);

#endif                                 /* RM_MOTOR_HFI_H */
