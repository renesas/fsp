/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "rm_motor_fundlib.h"
#include "rm_motor_filter.h"
#include "rm_motor_extobserver.h"
#include "rm_motor_shared_ccal_macros.h"

/**********************************************************************************************************************
 * Macro definitions
 *
 * PU/Q derivation notes (2026-07-03, backlog #12-4):
 * The extended (disturbance) observer is a standard 3rd-order Luenberger observer. Its two runtime gains
 * and the reciprocal of inertia are computed once, in SI float, at design time (rm_motor_extobserver_natural_freq_set()/
 * rm_motor_extobserver_inertia_set()) -- exactly like every other gain-calc function in this codebase (ASR/ACR/
 * spdobserver) -- then quantized into CCAL/PU. The per-cycle recursion (rm_motor_extobserver_start()) is pure CCAL.
 *
 * Domains used:
 *   - speed_err / LPF output / estimated_speed   : MTR_Q_SPEED_MECH
 *   - estimated_distb / torque_cmd                : MTR_Q_TORQUE (EXTOBS_PU_SF_TORQUE), matching the torque PU domain
 *                                                    already established in rm_motor_spdobserver.c's ref_torque
 *                                                    (Torque_pu = Torque_Nm * PU_SF_CURRENT*PU_SF_VOLTAGE/PU_SF_AFREQ).
 *
 * The control period is folded into the disturbance-estimator gain and into 1/J at design time (same "gain*dt" idiom
 * used for PI ki*dt), so the hot path needs no extra period multiply:
 *   distb_increment   = temp1 * (gain_distb_est * dt)                      [Nm]
 *   speed_increment    = temp1 * (gain_speed_est * dt)
 *                      + (torque_cmd - estimated_distb) * ((1/J) * dt)     [rad/s]
 * Deriving the required PU scale factors for the two torque-domain gains (distb_est_dt and inv_inertia_dt) from
 * dimensional analysis (temp1[1/s] * gain[Nm*s] = Nm, and diff[Nm] * inv_j_dt[s/(kg*m^2)] = 1/s) gives:
 *   gain_distb_est_dt = CCAL_fromfloat(gain_distb_est_dt_si, PU_SF_AFREQ / EXTOBS_PU_SF_TORQUE, ...)
 *   inv_inertia_dt    = CCAL_fromfloat(inv_j_dt_si,          EXTOBS_PU_SF_TORQUE / PU_SF_AFREQ, ...)
 * gain_speed_est_dt is dimensionless (omega*dt), so its PU representation equals its SI value directly (no PU_SF).
 *
 * NOTE: rm_motor_extobserver_init()/_natural_freq_set()/_inertia_set()/_current_limit_set()/
 * _disturbance_current_limit() have no call sites anywhere in this codebase (float or QINT build) -- this
 * observer is not wired into any project's outerfunc_table.spdobsv_ctrl today (only _start()/_reset()/
 * _mech_speed_get()/_disturbance_get(), called from motor_outer_fnctbl_extobsrv_ctrl(), are reachable), so
 * end-to-end behavior cannot be exercised by the current FMU simulation.
 *
 * FIXED (2026-07-03): _init() used to call rm_motor_extobserver_natural_freq_set() (which computes the LPF
 * gains) followed by rm_motor_filter_first_order_lpff_init() (which zeroes those same gains back out), so
 * the LPF inside the observer always started with zero gain. _init() now calls _lpff_init() first and
 * _natural_freq_set() second. _reset() now calls rm_motor_filter_first_order_lpff_reset() (state-only;
 * preserves gains) instead of the gain-wiping _lpff_init(). This mirrors the equivalent fix applied to the
 * fpu32 baseline in the same change.
 *
 * Q-FORMAT SPLIT (2026-07-03, backlog #12 follow-up): gain_distb_est_dt and inv_inertia_dt used to
 * share one Q-format (MTR_Q_EXTOBS_GAIN_DT, Q24), but their realistic magnitudes sit at opposite ends of
 * int32's dynamic range once quantized into their (dimensionally-required) pu_scale domain: gain_distb_est_dt
 * scales with natural_freq_hz^2 * inertia_kgms2 * ctrl_period_s and can reach O(10..1e4) or overflow Q24 for
 * moderately large natural_freq_hz/inertia (e.g. natural_freq_hz=50, ctrl_period_s=0.001, inertia=2e-4
 * overflows int32 in Q24), while inv_inertia_dt = (1/inertia_kgms2)*ctrl_period_s is O(1e-9..1e-5) in that same
 * domain and was quantizing to 0-13 raw counts in Q24 for realistic inertia/period combinations -- i.e. CCAL_MUL's
 * (FIX_mul_rs, rm_motor_shared_qmacros.h) split-shift multiply was not the primary source of loss: the operand
 * was already zero (or near it) at the CCAL_fromfloat() quantization step, before any multiply ran. Each gain
 * now gets its own Q-format (MTR_Q_EXTOBS_GAIN_DISTB_DT / MTR_Q_EXTOBS_INV_INERTIA_DT below), each sized against
 * a concrete parameter envelope grounded in this project's known constants (outer_control_period=0.5ms across
 * every generated project configuration, rotor inertia 3.666e-6 kgm^2 from r_mtr_motor_parameter.h): ctrl_period_s in
 * [1e-4, 1e-3] s, inertia_kgms2 in [1e-6, 1e-4] kgm^2, natural_freq_hz in [1, 50] Hz. See
 * scripts/verify_qint_extobserver_gain_scaling.py, which sweeps this envelope and asserts neither gain
 * over/underflows -- re-run it (with updated bounds if needed) against the adopting project's actual
 * natural_freq_hz/inertia_kgms2/ctrl_period_s design point before this observer is ever wired into
 * outerfunc_table.spdobsv_ctrl in a generated project configuration; the two Q constants below are not universally safe for
 * arbitrary parameter combinations outside that envelope. As a safety net for out-of-envelope inputs, both
 * quantizations below saturate to INT32_MAX/INT32_MIN (rm_motor_extobserver_ccal_fromfloat_gain_calc(), mirroring
 * rm_motor_pi_fromfloat_gain_calc() in rm_motor_pi_gain_calc.c) instead of silently wrapping.
 *********************************************************************************************************************/

/*********************************************************************************************************************
 * Typedef definitions
 *********************************************************************************************************************/

/***********************************************************************************************************************
 * Private (static) variables and functions
 ***********************************************************************************************************************/

/* Saturating variant of CCAL_fromfloat (rm_motor_shared_ccal_macros.h), for the two design-time-only gain
 * quantizations whose Q-formats are sized against a documented parameter envelope (see file header) rather
 * than a universal range. Mirrors rm_motor_pi_fromfloat_gain_calc() in rm_motor_pi_gain_calc.c: an
 * out-of-envelope natural_freq_hz/inertia_kgms2/ctrl_period_s combination saturates to INT32_MAX/INT32_MIN
 * instead of silently wrapping to a wrong-sign/wrong-magnitude gain. */
static ccal_num_t rm_motor_extobserver_ccal_fromfloat_gain_calc (float f4_val, float f4_pu_scale, uint8_t u1_q)
{
    float f4_scaled = ldexpf(f4_val / f4_pu_scale, (int) u1_q);

    if (f4_scaled > (float) INT32_MAX)
    {
        return INT32_MAX;
    }

    if (f4_scaled < (float) INT32_MIN)
    {
        return INT32_MIN;
    }

    return (ccal_num_t) f4_scaled;
}                                      /* End of function rm_motor_extobserver_ccal_fromfloat_gain_calc */

/***********************************************************************************************************************
 * Global functions definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * @brief Initializes the extended observer with given parameters.
 *
 * This function sets up the extended observer structure with the specified natural frequency, control period,
 * motor inertia, output limits, and nominal current. It initializes the estimated speed and disturbance,
 * calculates internal limits and ratings, and sets up the natural frequency and low-pass filter for observer calculations.
 *
 * @param[in] p_st_extobs        Pointer to the extended observer structure.
 * @param[in] f4_natural_freq_hz Natural frequency [Hz] that determines gain of the observer.
 * @param[in] f4_ctrl_period_s   Sample period [s].
 * @param[in] f4_inertia_kgms2   Inertia moment [kgm/s^2].
 * @param[in] f4_outputlim_start Output limit start [RPM].
 * @param[in] f4_outputlim_end   Output limit end [RPM].
 * @param[in] f4_nominal_current Nominal current value.
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_extobserver_init (motor_extobserver_t * p_st_extobs,
                                float                 f4_natural_freq_hz,
                                float                 f4_ctrl_period_s,
                                float                 f4_inertia_kgms2,
                                float                 f4_outputlim_start,
                                float                 f4_outputlim_end,
                                float                 f4_nominal_current)
{
    p_st_extobs->estimated_speed  = CCAL_ZERO;
    p_st_extobs->estimated_distb  = CCAL_ZERO;
    p_st_extobs->f4_inertia_kgms2 = f4_inertia_kgms2;
    p_st_extobs->f4_ctrl_period_s = f4_ctrl_period_s;

    p_st_extobs->outputlim_start_rad =
        FIX_fromfloat(f4_outputlim_start * MOTOR_FUNDLIB_RPM2RAD * p_st_extobs->pu_mech_frequency, MTR_Q_SPEED_MECH);
    p_st_extobs->outputlim_end_rad =
        FIX_fromfloat(f4_outputlim_end * MOTOR_FUNDLIB_RPM2RAD * p_st_extobs->pu_mech_frequency, MTR_Q_SPEED_MECH);

    p_st_extobs->nominal_cur      = FIX_fromfloat(f4_nominal_current * p_st_extobs->pu_current, MTR_Q_CURRENT);
    p_st_extobs->nominal_cur_peak =
        FIX_fromfloat(f4_nominal_current * MOTOR_FUNDLIB_SQRT_3 * p_st_extobs->pu_current, MTR_Q_CURRENT);

    /* Clear the LPF state/gains first, then compute the real gains, so the freshly-computed
     * gains are not immediately zeroed back out (rm_motor_filter_first_order_lpff_init() wipes
     * gain_ka/gain_kb along with the state). See file header note (fixed 2026-07-03). */
    rm_motor_filter_first_order_lpff_init(&p_st_extobs->st_lpf);
    rm_motor_extobserver_natural_freq_set(p_st_extobs, f4_natural_freq_hz, f4_ctrl_period_s);
}                                      /* End of function rm_motor_extobserver_init */

/***********************************************************************************************************************
 * @brief Resets the extended observer state.
 *
 * This function resets the estimated speed and disturbance values of the extended observer,
 * and reinitializes the internal low-pass filter. It does not modify any configuration parameters.
 *
 * @param[in] p_st_extobs Pointer to the extended observer structure.
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_extobserver_reset (motor_extobserver_t * p_st_extobs)
{
    p_st_extobs->estimated_speed = CCAL_ZERO;
    p_st_extobs->estimated_distb = CCAL_ZERO;
    rm_motor_filter_first_order_lpff_reset(&p_st_extobs->st_lpf);
}                                      /* End of function rm_motor_extobserver_reset */

/***********************************************************************************************************************
 * @brief Executes one observer update step for disturbance and speed estimation.
 *
 * This function updates the internal state of the extended observer by estimating the disturbance torque
 * and mechanical speed based on the input torque command and rotor speed. It applies a first-order low-pass
 * filter to the speed error, uses observer gains to update disturbance and speed estimates, and integrates
 * these over the control period. This function should be called at each control tick.
 *
 * @param[in] p_st_extobs       Pointer to the extended observer structure.
 * @param[in] torque_cmd_nm Torque command, PU (MTR_Q_TORQUE); use actual torque if Iq saturates.
 * @param[in] speed_rad     Rotor speed, PU (MTR_Q_SPEED_MECH).
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_extobserver_start (motor_extobserver_t * p_st_extobs, ccal_num_t torque_cmd_nm, ccal_num_t speed_rad)
{
    ccal_num_t temp1;
    ccal_num_t temp2;
    ccal_num_t speed_err;
    ccal_num_t torque_diff;

    /* Calculate speed error */
    speed_err = speed_rad - p_st_extobs->estimated_speed;

    /* Calculate disturbance torque (dt already folded into gain_distb_est_dt, see file header) */
    temp1 = rm_motor_filter_first_order_lpff(&p_st_extobs->st_lpf, speed_err);
    temp2 =
        CCAL_MUL(temp1, p_st_extobs->gain_distb_est_dt, MTR_Q_SPEED_MECH + MTR_Q_EXTOBS_GAIN_DISTB_DT - MTR_Q_TORQUE);
    p_st_extobs->estimated_distb += temp2;

    /* Calculate estimated speed (dt already folded into gain_speed_est_dt / inv_inertia_dt) */
    torque_diff = torque_cmd_nm - p_st_extobs->estimated_distb;
    temp2       = CCAL_MUL(temp1,
                           p_st_extobs->gain_speed_est_dt,
                           MTR_Q_SPEED_MECH + MTR_Q_EXTOBS_GAIN_SPD_DT - MTR_Q_SPEED_MECH);
    temp2 += CCAL_MUL(torque_diff,
                      p_st_extobs->inv_inertia_dt,
                      MTR_Q_TORQUE + MTR_Q_EXTOBS_INV_INERTIA_DT - MTR_Q_SPEED_MECH);
    p_st_extobs->estimated_speed += temp2;
}                                      /* End of function rm_motor_extobserver_start */

/*******************************************************************************************************************//**
 * @brief Gets the estimated mechanical speed
 *
 * @param[in]  p_st_extobs - The pointer to the extended observer structure
 *
 * @return Estimated mechanical speed: rad/s with CCAL_FLOAT, or PU (MTR_Q_SPEED_MECH) with CCAL_QINT.
 **********************************************************************************************************************/
ccal_num_t rm_motor_extobserver_mech_speed_get (motor_extobserver_t * p_st_extobs)
{
    return p_st_extobs->estimated_speed;
}                                      /* End of function rm_motor_extobserver_mech_speed_get */

/***********************************************************************************************************************
 * @brief Gets the estimated disturbance torque.
 *
 * This function returns the current estimated disturbance torque value from the extended observer structure.
 *
 * @param[in]  p_st_extobs - Pointer to the extended observer structure.
 *
 * @retval The estimated disturbance torque, PU (MTR_Q_TORQUE).
 ***********************************************************************************************************************/
ccal_num_t rm_motor_extobserver_disturbance_get (motor_extobserver_t * p_st_extobs)
{
    return p_st_extobs->estimated_distb;
}                                      /* End of function rm_motor_extobserver_disturbance_get */

/***********************************************************************************************************************
 * @brief Sets the natural frequency of the extended observer estimators.
 *
 * This function configures the internal observer gains based on the specified natural frequency and control period.
 * It calculates the gain values for disturbance and speed estimation using the provided parameters, updating the
 * observer structure accordingly. Additionally, it initializes the low-pass filter used for observer calculations.
 *
 * @param[in] p_st_extobs        Pointer to the extended observer structure.
 * @param[in] f4_natural_freq_hz Natural frequency [Hz] to set for the observer.
 * @param[in] f4_ctrl_period_s   Control period [s].
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_extobserver_natural_freq_set (motor_extobserver_t * p_st_extobs,
                                            float                 f4_natural_freq_hz,
                                            float                 f4_ctrl_period_s)
{
    float f4_omega_rad_s  = f4_natural_freq_hz * MOTOR_FUNDLIB_TWOPI;
    float f4_omega_mult_3 = 3.0F * f4_omega_rad_s;
    float f4_omega_cubic  = f4_omega_rad_s * f4_omega_rad_s * f4_omega_rad_s;
    float f4_gain_temp_distb;
    float f4_gain_temp_speed;
    float f4_gain_distb_est_si;
    float f4_gain_speed_est_si;

    p_st_extobs->f4_ctrl_period_s   = f4_ctrl_period_s;
    p_st_extobs->f4_natural_freq_hz = f4_natural_freq_hz;

    /* Calculate estimation gains (SI, design-time only -- same as ASR/ACR/spdobserver gain-calc pattern) */
    f4_gain_temp_distb   = (-1.0F) * f4_omega_cubic * p_st_extobs->f4_inertia_kgms2;
    f4_gain_temp_speed   = 3.0F * f4_omega_rad_s * f4_omega_rad_s;
    f4_gain_distb_est_si = f4_gain_temp_distb / f4_omega_mult_3;
    f4_gain_speed_est_si = f4_gain_temp_speed / f4_omega_mult_3;

    /* Fold the (fixed) control period into the gains once, at design time; see file header for the PU derivation. */
    p_st_extobs->gain_distb_est_dt =
        rm_motor_extobserver_ccal_fromfloat_gain_calc(f4_gain_distb_est_si * f4_ctrl_period_s,
                                                      p_st_extobs->pu_mech_frequency / p_st_extobs->pu_sf_torque,
                                                      MTR_Q_EXTOBS_GAIN_DISTB_DT);
    p_st_extobs->gain_speed_est_dt =
        FIX_fromfloat(f4_gain_speed_est_si * f4_ctrl_period_s, MTR_Q_EXTOBS_GAIN_SPD_DT);

    /* Refresh the inertia-reciprocal gain (also period-scaled) for the (possibly updated) period/inertia. */
    rm_motor_extobserver_inertia_set(p_st_extobs, p_st_extobs->f4_inertia_kgms2);

    rm_motor_filter_first_order_lpff_gain_calc(&p_st_extobs->st_lpf, f4_omega_mult_3, f4_ctrl_period_s);
}                                      /* End of function rm_motor_extobserver_natural_freq_set */

/***********************************************************************************************************************
 * @brief Sets the initial estimated mechanical speed for the extended observer.
 *
 * This function initializes the observer's estimated speed value with the provided mechanical speed in radians per second.
 * It should be called to synchronize the observer's internal speed estimate before invoking rm_motor_extobserver_start.
 *
 * @param[in] p_st_extobs    Pointer to the extended observer structure.
 * @param[in] speed_rad Initial mechanical speed, PU (MTR_Q_SPEED_MECH).
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_extobserver_init_speed_set (motor_extobserver_t * p_st_extobs, ccal_num_t speed_rad)
{
    p_st_extobs->estimated_speed = speed_rad;
}                                      /* End of function rm_motor_extobserver_init_speed_set */

/***********************************************************************************************************************
 * @brief Sets the motor inertia value for the extended observer.
 *
 * This function updates the inertia parameter of the observer structure with the specified value, and
 * refreshes the pre-scaled inertia-reciprocal gain used by rm_motor_extobserver_start(). Note: matching the
 * float baseline, this does NOT recompute gain_distb_est_dt/gain_speed_est_dt (those are only
 * refreshed by rm_motor_extobserver_natural_freq_set()).
 *
 * @param[in]  p_st_extobs      Pointer to the extended observer structure.
 * @param[in]  f4_inertia_kgms2 Motor inertia value [kg/m2] to set.
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_extobserver_inertia_set (motor_extobserver_t * p_st_extobs, float f4_inertia_kgms2)
{
    float f4_inv_inertia_dt_si;

    p_st_extobs->f4_inertia_kgms2 = f4_inertia_kgms2;

    f4_inv_inertia_dt_si        = (1.0F / f4_inertia_kgms2) * p_st_extobs->f4_ctrl_period_s;
    p_st_extobs->inv_inertia_dt =
        rm_motor_extobserver_ccal_fromfloat_gain_calc(f4_inv_inertia_dt_si,
                                                      p_st_extobs->pu_sf_torque / p_st_extobs->pu_mech_frequency,
                                                      MTR_Q_EXTOBS_INV_INERTIA_DT);
}                                      /* End of function rm_motor_extobserver_inertia_set */

/***********************************************************************************************************************
 * @brief Sets the nominal current limits for the extended observer.
 *
 * This function sets the nominal current and calculates the Q-axis rated current peak limit
 * for the extended observer structure. The peak limit is computed as nominal current multiplied
 * by the square root of 3, and both values are stored for use in current limiting logic.
 *
 * @param[in] p_st_extobs        Pointer to the extended observer structure.
 * @param[in] f4_nominal_current Nominal current value to set [A].
 *
 * @return None.
 ***********************************************************************************************************************/
void rm_motor_extobserver_current_limit_set (motor_extobserver_t * p_st_extobs, float f4_nominal_current)
{
    p_st_extobs->nominal_cur      = FIX_fromfloat(f4_nominal_current * p_st_extobs->pu_current, MTR_Q_CURRENT);
    p_st_extobs->nominal_cur_peak =
        FIX_fromfloat(f4_nominal_current * MOTOR_FUNDLIB_SQRT_3 * p_st_extobs->pu_current, MTR_Q_CURRENT);
}                                      /* End of function rm_motor_extobserver_current_limit_set */

/***********************************************************************************************************************
 * @brief Limits the disturbance current based on rotor speed and observer parameters.
 *
 * This function applies current limiting logic to the input disturbance current according to the rotor speed and
 * the extended observer's configuration. At low speed, the current is limited to the peak nominal value.
 * Between low and high speed thresholds, the limit is linearly reduced. Above the high speed threshold,
 * the limited current is set to zero. This is typically used to protect the motor and power electronics.
 *
 * @param[in]  p_st_extobs         Pointer to the extended observer structure.
 * @param[in]  speed_rad      Rotor speed, PU (MTR_Q_SPEED_MECH).
 * @param[in]  disturb_current Disturbance current, PU (MTR_Q_CURRENT), e.g., ASR feed forward.
 *
 * @retval     Limited disturbance current, PU (MTR_Q_CURRENT).
 ***********************************************************************************************************************/
ccal_num_t rm_motor_extobserver_disturbance_current_limit (motor_extobserver_t * p_st_extobs,
                                                           ccal_num_t            speed_rad,
                                                           ccal_num_t            disturb_current)
{
    ccal_num_t limited_disturb_cur = CCAL_ZERO;
    ccal_num_t abs_speed           = CCAL_ABS(speed_rad);

    if (abs_speed < p_st_extobs->outputlim_start_rad)
    {
        /* current limiter */
        limited_disturb_cur = rm_motor_fundlib_limitfabs(disturb_current, p_st_extobs->nominal_cur_peak);
    }
    else if ((abs_speed >= p_st_extobs->outputlim_start_rad) &&
             (abs_speed <= p_st_extobs->outputlim_end_rad))
    {
        ccal_num_t span  = p_st_extobs->outputlim_end_rad - p_st_extobs->outputlim_start_rad;
        ccal_num_t ratio = CCAL_DIV(abs_speed - p_st_extobs->outputlim_start_rad,
                                    span,
                                    MTR_Q_SPEED_MECH + MTR_Q_SPEED_MECH - MTR_Q_EXTOBS_RATIO);
        ccal_num_t nominal_cur_limit =
            CCAL_MUL(p_st_extobs->nominal_cur,
                     CCAL_1(MTR_Q_EXTOBS_RATIO) - ratio,
                     MTR_Q_CURRENT + MTR_Q_EXTOBS_RATIO - MTR_Q_CURRENT);

        /* current limiter */
        limited_disturb_cur = rm_motor_fundlib_limitfabs(disturb_current, nominal_cur_limit);
    }
    else
    {
        limited_disturb_cur = CCAL_ZERO;
    }

    return limited_disturb_cur;
}                                      /* end of rm_motor_extobserver_disturbance_current_limit */
