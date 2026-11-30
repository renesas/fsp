/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*******************************************************************************************************************
 * Includes
 *******************************************************************************************************************/
#include <math.h>
#include <stdint.h>

#include "rm_motor_ipd.h"

/***********************************************************************************************************************
 * Private type definitions
 **********************************************************************************************************************/
typedef struct st_motor_ipd_inj_param
{
    float   f4_vu;
    float   f4_vv;
    float   f4_vw;
    uint8_t u1_det_phase;
} motor_ipd_inj_param_t;

/***********************************************************************************************************************
 * Private constant tables
 **********************************************************************************************************************/
static const motor_ipd_inj_param_t s_ipd_inj_table[MOTOR_IPD_INDEX_NUM] =
{
    /* MOTOR_IPD_STATE_UV */
    {1.0F,  -1.0F,  0.0F,    MOTOR_IPD_IUV   },

    /* MOTOR_IPD_STATE_VU */
    {-1.0F, 1.0F,   0.0F,    MOTOR_IPD_IVU   },

    /* MOTOR_IPD_STATE_WV */
    {0.0F,  -1.0F,  1.0F,    MOTOR_IPD_IWV   },

    /* MOTOR_IPD_STATE_VW */
    {0.0F,  1.0F,   -1.0F,   MOTOR_IPD_IVW   },

    /* MOTOR_IPD_STATE_WU */
    {-1.0F, 0.0F,   1.0F,    MOTOR_IPD_IWU   },

    /* MOTOR_IPD_STATE_UW */
    {1.0F,  0.0F,   -1.0F,   MOTOR_IPD_IUW   },
};

/*******************************************************************************************************************
 * Prototype definitions
 *******************************************************************************************************************/
static void rm_motor_ipd_voltage_set(motor_ipd_ctrl_t * p_ipd, float f4_vu, float f4_vv, float f4_vw);
static void rm_motor_ipd_detect_max(float f4_i_val, float * p_f4_max_i);
static void rm_motor_ipd_voltage_inj(motor_ipd_ctrl_t * p_ipd, motor_ipd_cfg_t const * p_cfg, float f4_i_det);

/*******************************************************************************************************************//**
 * @brief  Initialize structures and parameters used in ipd algorithm.
 *
 * This function initializes structures and parameters used in ipd algorithm,
 * including duration of pulse injection, wait time for current falling, amplitude of pulse voltage.
 *
 * @param[in,out]  p_ipd          Pointer to IPD structure.
 *
 * @retval     None
 ***********************************************************************************************************************/
void rm_motor_ipd_init (motor_ipd_ctrl_t * p_ipd)
{
    rm_motor_ipd_reset(p_ipd);
}                                      /* End of function rm_motor_ipd_init */

/*******************************************************************************************************************//**
 * @brief  Reset the parameters used in IPD algorithm.
 *
 * This function resets variables used in IPD algorithm, including
 * internal counter, internal state, end flag, voltage reference,
 * array stored maximum current, difference of maximum current value,
 * maximum current difference, electric angle estimated by IPD.
 *
 * @param[in,out]  p_ipd          Pointer to IPD structure.
 *
 * @retval     None
 ***********************************************************************************************************************/
void rm_motor_ipd_reset (motor_ipd_ctrl_t * p_ipd)
{
    uint8_t i;

    p_ipd->u1_ipd_count       = 0U;
    p_ipd->u1_ipd_inj_status  = MOTOR_IPD_STATE_INIT;
    p_ipd->u1_ipd_wait_status = MOTOR_IPD_INJECT;
    p_ipd->u1_flag_ipd_end    = 0U;

    rm_motor_ipd_voltage_set(p_ipd, 0.0F, 0.0F, 0.0F);

    for (i = 0U; i < MOTOR_IPD_INDEX_NUM; i++)
    {
        p_ipd->f4_iuvw_max[i] = 0.0F;
    }

    p_ipd->f4_iuv_dif       = 0.0F;
    p_ipd->f4_iuw_dif       = 0.0F;
    p_ipd->f4_ivw_dif       = 0.0F;
    p_ipd->f4_idif_max      = 0.0F;
    p_ipd->f4_ipd_angle_rad = 0.0F;
}                                      /* End of function rm_motor_ipd_reset */

/*******************************************************************************************************************//**
 * @brief  Set voltage reference and detect maximum current.
 *
 * This function changes internal state, sets voltage reference and detects maximum current
 * based on both of the voltage injection status and the wait status.
 *
 * @param[in,out]  p_ipd          Pointer to IPD structure.
 * @param[in]  p_cfg          Pointer to configuration structure for IPD.
 * @param[in]  f4_iu_det      Detected current of U phase
 * @param[in]  f4_iv_det      Detected current of V phase
 * @param[in]  f4_iw_det      Detected current of W phase
 *
 * @retval     None
 ***********************************************************************************************************************/
void rm_motor_ipd_run (motor_ipd_ctrl_t      * p_ipd,
                       motor_ipd_cfg_t const * p_cfg,
                       float                   f4_iu_det,
                       float                   f4_iv_det,
                       float                   f4_iw_det)
{
    switch (p_ipd->u1_ipd_inj_status)
    {
        case MOTOR_IPD_STATE_INIT:
        {
            rm_motor_ipd_voltage_set(p_ipd, 0.0F, 0.0F, 0.0F);
            p_ipd->u1_ipd_inj_status = MOTOR_IPD_STATE_UV;
            break;
        }

        case MOTOR_IPD_STATE_UV:
        case MOTOR_IPD_STATE_WV:
        {
            rm_motor_ipd_voltage_inj(p_ipd, p_cfg, f4_iv_det);
            break;
        }

        case MOTOR_IPD_STATE_UW:
        case MOTOR_IPD_STATE_VW:
        {
            rm_motor_ipd_voltage_inj(p_ipd, p_cfg, f4_iw_det);
            break;
        }

        case MOTOR_IPD_STATE_VU:
        case MOTOR_IPD_STATE_WU:
        {
            rm_motor_ipd_voltage_inj(p_ipd, p_cfg, f4_iu_det);
            break;
        }

        case MOTOR_IPD_STATE_END:
        default:
        {
            p_ipd->u1_ipd_count = 0U;
            rm_motor_ipd_voltage_set(p_ipd, 0.0F, 0.0F, 0.0F);
            break;
        }
    }
}                                      /* End of function rm_motor_ipd_run */

/*******************************************************************************************************************//**
 * @brief  Estimate rotor angle using the current difference.
 *
 * This function estimates the rotor electrical angle by comparing with
 * the current difference. The unit of rotor angle is radian.
 * The end flag of IPD is set after angle estimation finished.
 *
 * @param[in,out]  p_ipd          Pointer to IPD structure.
 *
 * @retval     None
 ***********************************************************************************************************************/
void rm_motor_ipd_est_angle (motor_ipd_ctrl_t * p_ipd)
{
    /* Calculate current differences */
    p_ipd->f4_iuv_dif = fabsf(p_ipd->f4_iuvw_max[MOTOR_IPD_IUV] - p_ipd->f4_iuvw_max[MOTOR_IPD_IVU]);
    p_ipd->f4_iuw_dif = fabsf(p_ipd->f4_iuvw_max[MOTOR_IPD_IUW] - p_ipd->f4_iuvw_max[MOTOR_IPD_IWU]);
    p_ipd->f4_ivw_dif = fabsf(p_ipd->f4_iuvw_max[MOTOR_IPD_IVW] - p_ipd->f4_iuvw_max[MOTOR_IPD_IWV]);

    /* Angle estimation */
    if (p_ipd->f4_iuv_dif > p_ipd->f4_iuw_dif)
    {
        if (p_ipd->f4_iuw_dif > p_ipd->f4_ivw_dif)
        {
            if (p_ipd->f4_iuvw_max[MOTOR_IPD_IUV] > p_ipd->f4_iuvw_max[MOTOR_IPD_IVU])
            {
                p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_345_DEG * MOTOR_FUNDLIB_DEG2RAD;
            }
            else
            {
                p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_165_DEG * MOTOR_FUNDLIB_DEG2RAD;
            }

            p_ipd->f4_idif_max = p_ipd->f4_iuv_dif;
        }
        else
        {
            if (p_ipd->f4_iuv_dif > p_ipd->f4_ivw_dif)
            {
                if (p_ipd->f4_iuvw_max[MOTOR_IPD_IUV] > p_ipd->f4_iuvw_max[MOTOR_IPD_IVU])
                {
                    p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_315_DEG * MOTOR_FUNDLIB_DEG2RAD;
                }
                else
                {
                    p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_135_DEG * MOTOR_FUNDLIB_DEG2RAD;
                }

                p_ipd->f4_idif_max = p_ipd->f4_iuv_dif;
            }
            else
            {
                if (p_ipd->f4_iuvw_max[MOTOR_IPD_IVW] > p_ipd->f4_iuvw_max[MOTOR_IPD_IWV])
                {
                    p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_105_DEG * MOTOR_FUNDLIB_DEG2RAD;
                }
                else
                {
                    p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_285_DEG * MOTOR_FUNDLIB_DEG2RAD;
                }

                p_ipd->f4_idif_max = p_ipd->f4_ivw_dif;
            }
        }
    }
    else
    {
        if (p_ipd->f4_iuw_dif > p_ipd->f4_ivw_dif)
        {
            if (p_ipd->f4_iuv_dif > p_ipd->f4_ivw_dif)
            {
                if (p_ipd->f4_iuvw_max[MOTOR_IPD_IUW] > p_ipd->f4_iuvw_max[MOTOR_IPD_IWU])
                {
                    p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_15_DEG * MOTOR_FUNDLIB_DEG2RAD;
                }
                else
                {
                    p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_195_DEG * MOTOR_FUNDLIB_DEG2RAD;
                }

                p_ipd->f4_idif_max = p_ipd->f4_iuw_dif;
            }
            else
            {
                if (p_ipd->f4_iuvw_max[MOTOR_IPD_IUW] > p_ipd->f4_iuvw_max[MOTOR_IPD_IWU])
                {
                    p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_45_DEG * MOTOR_FUNDLIB_DEG2RAD;
                }
                else
                {
                    p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_225_DEG * MOTOR_FUNDLIB_DEG2RAD;
                }

                p_ipd->f4_idif_max = p_ipd->f4_iuw_dif;
            }
        }
        else
        {
            if (p_ipd->f4_iuvw_max[MOTOR_IPD_IVW] > p_ipd->f4_iuvw_max[MOTOR_IPD_IWV])
            {
                p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_75_DEG * MOTOR_FUNDLIB_DEG2RAD;
            }
            else
            {
                p_ipd->f4_ipd_angle_rad = MOTOR_IPD_ANGLE_255_DEG * MOTOR_FUNDLIB_DEG2RAD;
            }

            p_ipd->f4_idif_max = p_ipd->f4_ivw_dif;
        }
    }

    p_ipd->u1_flag_ipd_end = MOTOR_FUNDLIB_FLAG_SET;
}                                      /* End of function rm_motor_ipd_est_angle */

/*******************************************************************************************************************//**
 * @brief  Set voltage reference.
 *
 * This function sets voltage reference.
 *
 * @param[in,out]  p_ipd      Pointer to IPD structure.
 * @param[in]  f4_vu      U phase voltage reference set in IPD
 * @param[in]  f4_vv      V phase voltage reference set in IPD
 * @param[in]  f4_vw      W phase voltage reference set in IPD
 *
 * @retval     None
 ***********************************************************************************************************************/
static void rm_motor_ipd_voltage_set (motor_ipd_ctrl_t * p_ipd, float f4_vu, float f4_vv, float f4_vw)
{
    p_ipd->f4_vu_ref = f4_vu;
    p_ipd->f4_vv_ref = f4_vv;
    p_ipd->f4_vw_ref = f4_vw;
}                                      /* End of function rm_motor_ipd_voltage_set */

/*******************************************************************************************************************//**
 * @brief  Store maximum value.
 *
 * This function compares stored value with detected current,
 * if detected current is higher than stored value, stored value is renewed
 * to detected current.
 *
 * @param[in]  f4_i_val          Detected current.
 * @param[in,out]  p_f4_max_i        Pointer to the array stores maximum current.
 *
 * @retval     None
 ***********************************************************************************************************************/
static void rm_motor_ipd_detect_max (float f4_i_val, float * p_f4_max_i)
{
    float f4_i_temp = fabsf(f4_i_val);

    if (f4_i_temp > *p_f4_max_i)
    {
        *p_f4_max_i = f4_i_temp;
    }
}                                      /* End of function rm_motor_ipd_detect_max */

/*******************************************************************************************************************//**
 * @brief  Set voltage reference and detect maximum current.
 *
 * This function sets the voltage reference and compares the stored value with the detected current.
 * If the detected current is higher than the stored value, the stored value is updated to the detected current.
 *
 * @param[in,out]  p_ipd          Pointer to IPD structure.
 * @param[in]  p_cfg          Pointer to configuration structure for IPD.
 * @param[in]  f4_i_det      Detected current
 *
 * @retval     None
 ***********************************************************************************************************************/
static void rm_motor_ipd_voltage_inj (motor_ipd_ctrl_t * p_ipd, motor_ipd_cfg_t const * p_cfg, float f4_i_det)
{
    const motor_ipd_inj_param_t * p_inj =
        &s_ipd_inj_table[(p_ipd->u1_ipd_inj_status - 1U)];

    if (MOTOR_IPD_INJECT == p_ipd->u1_ipd_wait_status)
    {
        if (p_ipd->u1_ipd_count < p_cfg->u1_input_count)
        {
            rm_motor_ipd_voltage_set(p_ipd, (p_inj->f4_vu * p_cfg->f4_inj_voltage),
                                     (p_inj->f4_vv * p_cfg->f4_inj_voltage), (p_inj->f4_vw * p_cfg->f4_inj_voltage));

            /* Count up */
            p_ipd->u1_ipd_count++;
        }
        else
        {
            rm_motor_ipd_detect_max(f4_i_det, &p_ipd->f4_iuvw_max[p_inj->u1_det_phase]);
            rm_motor_ipd_voltage_set(p_ipd, 0.0F, 0.0F, 0.0F);
            p_ipd->u1_ipd_wait_status = MOTOR_IPD_MINUS;
            p_ipd->u1_ipd_count       = 0U;
        }
    }
    else if (MOTOR_IPD_MINUS == p_ipd->u1_ipd_wait_status)
    {
        if (p_ipd->u1_ipd_count < p_cfg->u1_input_count)
        {
            rm_motor_ipd_voltage_set(p_ipd, -(p_inj->f4_vu * p_cfg->f4_inj_voltage),
                                     -(p_inj->f4_vv * p_cfg->f4_inj_voltage), -(p_inj->f4_vw * p_cfg->f4_inj_voltage));

            /* Count up */
            p_ipd->u1_ipd_count++;
        }
        else
        {
            rm_motor_ipd_voltage_set(p_ipd, 0.0F, 0.0F, 0.0F);
            p_ipd->u1_ipd_wait_status = MOTOR_IPD_WAIT;
            p_ipd->u1_ipd_count       = 0U;
        }
    }
    else
    {
        if (p_ipd->u1_ipd_count < p_cfg->u1_wait_count)
        {
            rm_motor_ipd_voltage_set(p_ipd, 0.0F, 0.0F, 0.0F);

            /* Count up */
            p_ipd->u1_ipd_count++;
        }
        else
        {
            p_ipd->u1_ipd_inj_status++;
            p_ipd->u1_ipd_wait_status = MOTOR_IPD_INJECT;
            p_ipd->u1_ipd_count       = 0U;
        }
    }
}
