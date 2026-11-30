/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SHARED_QFORMAT_H
#define RM_MOTOR_SHARED_QFORMAT_H

#include "rm_motor_shared_constants.h"
#include "rm_motor_shared_qmacros.h"

/* Basic physics quantities */
#define MTR_Q_ANGLE                    (28) /* Q-format of angle(rotation) */
#define MTR_Q_CURRENT                  (28) /* Q-format of current */
#define MTR_Q_VOLTAGE                  (28) /* Q-format of voltage */
#define MTR_Q_SPEED_MECH               (28) /* Q-format of mechanical angular speed */
#define MTR_Q_AFREQ_ELEC               (28) /* Q-format of electrical angular frequency */
#define MTR_Q_CTRL_TIME                (31) /* Q-format of control execution period */
#define MTR_Q_RESISTANCE               (31) /* Q-format of resistance */
#define MTR_Q_INDUCTANCE               (32) /* Q-format of inductance */
#define MTR_Q_BEMF_CONST               (28) /* Q-format of flux */
#define MTR_Q_INERTIA                  (25) /* Q-format of inertia */
#define MTR_Q_TORQUE                   (28) /* Q-format of torque */
#define MTR_Q_SPEED_LPF_CO             (31) /* Q-format of speed LPF coefficient */
#define MTR_Q_SPEED_HPF                (28) /* Q-format of speed HPF coefficient */
#define MTR_Q_PP                       (28) /* Q-format of pole pairs (speed observer) */

/* BEMF observer / PLL estimator quantities */
#define MTR_Q_BEMF_GAIN                (14) /* Q-format of BEMF observer gain */
#define MTR_Q_RECIR                    (28) /* Q-format of reciprocal of resistance */
#define MTR_Q_PLL_ERR_PRESHIFT         (14) /* Pre-shift applied to the PLL phase error before multiplying by ki */
#define MTR_Q_BEMF_INV                 (24) /* Q-format of cached reciprocal BEMF magnitude */

/* P2'(atan2 fallback-rate reduction): atan(x) is approximated as x - x^3/3 (3rd-order
 * Taylor series) instead of x alone. Host fixed-point evaluation (Q28) shows this cubic
 * term keeps the angle error smaller at x=0.5 (-0.30 deg) than the plain linear term
 * used to have at the old x=0.3 limit (-0.49 deg), so the linear-region limit can be
 * raised from 0.3 to 0.5 without any regression in worst-case angle error. This lowers
 * the fraction of cycles that fall back to R_motor_atan2_FIX28 (sdiv) while keeping the
 * same safety margin. See OPT_REPORT_2026-09-10.md section 8.4.1 (P2'). */
#define MTR_BEMF_LINEAR_LIMIT          FIX_CONST(0.5F, MTR_Q_ANGLE)
#define MTR_ANGLE_CUBIC_ONE_THIRD      FIX_CONST(1.0F / 3.0F, MTR_Q_ANGLE)
#define MTR_BEMF_MIN_E_FLOOR           FIX_CONST(1.0F / 64.0F, MTR_Q_VOLTAGE)

/* Damping control quantities */
#define MTR_Q_DAMP_K                   (24) /* Q-format of damping factor */
#define MTR_Q_DAMP_HPF_CO              (31) /* Q-format of HPF for damping control */
#define MTR_Q_DAMP_SL_RATE             (33) /* Q-format of Speed limit rate for damping control */
#define MTR_Q_SWTIME                   (26) /* Q-format of open-loop to sensorless switch time */

/* Field-Weakening Control quantities */
#define MTR_Q_FW_I_SQ                  (27) /* Q-format of current squared for Field-Weakening Control */

/* External disturbance observer quantities */
#define MTR_Q_EXTOBS_GAIN_DISTB_DT     (22) /* Q-format of the disturbance-estimator gain * dt (torque domain) */
#define MTR_Q_EXTOBS_INV_INERTIA_DT    (31) /* Q-format of (1/J) * dt (torque domain) */
#define MTR_Q_EXTOBS_GAIN_SPD_DT       (30) /* Q-format of the speed-estimator gain * dt (dimensionless) */
#define MTR_Q_EXTOBS_RATIO             (28) /* Q-format of the dimensionless current-derate ratio */

/* voltage leading phase coefficient quantities */
#define MTR_Q_V_PHASE_LEAD_COEF        (30) /* Q-format of voltage leading phase coefficient */

/* Voltage error compensation quantities */
#define MTR_Q_VOLT_COMP_LIMIT          (31) /* Q-format of voltage error compensation limit factor */
#define MTR_Q_VOLT_COMP_REF_VOLTAGE    (31) /* Q-format of voltage error compensation reference voltage */

/* Common conversion */
#define MTR_Q_SIN_COS_DSP              (28) /* Q-format of DSP module sin cos */
#define MTR_Q_DUTY                     (12) /* Q-format of angular frequency */
#define MTR_Q_INV_VDC                  (13) /* Q-format of reciprocal of DC bus voltage */

#define MOTOR_FUNDLIB_CONST_Q          (28) /* Q-format of DSP module constant */

#define CCAL_ANGLE_FROM_RAD(x)     FIX_CONST((x), MTR_Q_ANGLE)
#define CCAL_ANGLE_TO_RAD(x)       FIX_tofloat((x), MTR_Q_ANGLE)
#define CCAL_RATIO(x, q)           FIX_CONST((x), (q))
#define CCAL_DUTY_FROM_RATIO(x)    FIX_CONST((x), MTR_Q_DUTY)

#define MOTOR_FUNDLIB_SQRT_2_PU     FIX_CONST(MOTOR_FUNDLIB_SQRT_2, MOTOR_FUNDLIB_CONST_Q)          /* Sqrt(2) */
#define MOTOR_FUNDLIB_INV_SQRT_2    FIX_CONST((1.0F / MOTOR_FUNDLIB_SQRT_2), MOTOR_FUNDLIB_CONST_Q) /* 1/Sqrt(2) */
#define MOTOR_FUNDLIB_SQRT_3_PU     FIX_CONST(MOTOR_FUNDLIB_SQRT_3, MOTOR_FUNDLIB_CONST_Q)          /* Sqrt(3) */
#define MOTOR_FUNDLIB_INV_SQRT_3    FIX_CONST((1.0F / MOTOR_FUNDLIB_SQRT_3), MOTOR_FUNDLIB_CONST_Q) /* 1/Sqrt(3) */
#define MOTOR_FUNDLIB_TWOPI_LIM     FIX_CONST(MOTOR_FUNDLIB_TWOPI, MTR_Q_ANGLE)                     /* 2*pi, used for angle limit */

/* safe check */
#if (MTR_Q_ANGLE != 28)
 #error Angle Q must be a 28
#endif

#if (MTR_Q_VOLTAGE + MTR_Q_RECIV - MTR_Q_VMOD < 0)
 #error RSFT_MOD must be a non-negative number
#endif

#endif                                 /* RM_MOTOR_SHARED_QFORMAT_H */
