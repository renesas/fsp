/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 ***********************************************************************************************************************/
#include <stddef.h>
#include "rm_motor_volt_error_comp.h"
#include "rm_motor_shared_data_foc.h"
#include "rm_motor_shared_ccal_macros.h"
#include "rm_motor_shared_qformat.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/
#ifdef CCAL_FLOAT
 #define MTR_VOLT_COMP_LIMIT          (20.0F * 2.0F / 1000.0F)
 #define MTR_VOLT_COMP_REF_VOLTAGE    (1.0F / 24.0F)
#elif defined(CCAL_QINT)
 #define MTR_VOLT_COMP_LIMIT          (20.0F * 2.0F / 1000.0F)

/* Note: MTR_VOLT_COMP_REF_VOLTAGE value is now calculated at runtime using pu_voltage from motor_volt_error_comp_t */

#endif

#define MTR_VOLT_ERR_COMP_ENABLE                  (1)
#define MOTOR_VOLT_COMP_MODULATION_METHOD_SPWM    (0U)
#define MOTOR_DRIVER_VDC_TO_VAMAX_MULT            (CCAL_fromfloat(0.6124F, 1.0F, MTR_Q_VOLTAGE))
#define MOTOR_DRIVER_SVPWM_MULT                   (CCAL_fromfloat(1.155F, 1.0F, MTR_Q_DUTY))

/***********************************************************************************************************************
 * Prototype definition
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * @brief Calculates compensation voltage from three-phase motor currents.
 *
 * This function computes the compensation voltage for each of the U, V, and W motor phases based on the input
 * current array and the provided voltage compensation structure. It calculates the absolute values and signs
 * of the phase currents, determines the appropriate compensation index using linear interpolation, applies
 * scaling by the DC bus voltage, and limits the compensation voltage as necessary.
 *
 * @param[in]  p_f4_i_array  Pointer to array of three-phase motor currents (U, V, W).
 * @param[in]  st_volt_comp  Pointer to the voltage error compensation structure.
 *
 * @return None
 ***********************************************************************************************************************/
static inline void rm_motor_volt_error_comp_calc (ccal_num_t * p_i_array, motor_volt_error_comp_t * st_volt_comp)
{
    ccal_num_t i_sign[3];
    ccal_num_t i_vec[3];
    ccal_num_t temp[3];
    uint8_t    index;

    /* Calculate absolute value and direction of the u phase current */
    if (p_i_array[0] >= 0)
    {
        i_sign[0] = 1;
        i_vec[0]  = p_i_array[0];
    }
    else
    {
        i_sign[0] = -1;
        i_vec[0]  = -p_i_array[0];
    }

    /* Calculate absolute value and direction of the v phase current */
    if (p_i_array[1] >= 0)
    {
        i_sign[1] = 1;
        i_vec[1]  = p_i_array[1];
    }
    else
    {
        i_sign[1] = -1;
        i_vec[1]  = -p_i_array[1];
    }

    /* Calculate absolute value and direction of the w phase current */
    if (p_i_array[2] >= 0)
    {
        i_sign[2] = 1;
        i_vec[2]  = p_i_array[2];
    }
    else
    {
        i_sign[2] = -1;
        i_vec[2]  = -p_i_array[2];
    }

    /*============================================*/
    /*  U phase compensation voltage calculation  */
    /*============================================*/
    if (i_vec[0] < st_volt_comp->comp_i[2])
    {
        if (i_vec[0] >= st_volt_comp->comp_i[1])
        {
            index = 2;
        }
        else if (i_vec[0] >= st_volt_comp->comp_i[0])
        {
            index = 1;
        }
        else
        {
            index = 0;
        }
    }
    else
    {
        if (i_vec[0] <= st_volt_comp->comp_i[3])
        {
            index = 3;
        }
        else if (i_vec[0] <= st_volt_comp->comp_i[4])
        {
            index = 4;
        }
        else
        {
            index = 5;
        }
    }

    temp[0]  = CCAL_MUL(i_vec[0], st_volt_comp->slope[index], MTR_Q_CURRENT + MTR_Q_RESISTANCE - MTR_Q_VOLTAGE);
    temp[0] += st_volt_comp->intcept[index];

    /* Scale the table by DC bus voltage  */
    temp[0] = CCAL_MUL(temp[0], st_volt_comp->vdc_ratio, MTR_Q_VOLTAGE + MTR_Q_VOLT_COMP_REF_VOLTAGE - MTR_Q_VOLTAGE);

    if (temp[0] > (st_volt_comp->volt_comp_limit))
    {
        temp[0] = st_volt_comp->volt_comp_limit;
    }

    st_volt_comp->volt_comp_array[0] = i_sign[0] * temp[0];

    /*============================================*/
    /*  V phase compensation voltage calculation  */
    /*============================================*/
    if (i_vec[1] < st_volt_comp->comp_i[2])
    {
        if (i_vec[1] >= st_volt_comp->comp_i[1])
        {
            index = 2;
        }
        else if (i_vec[1] >= st_volt_comp->comp_i[0])
        {
            index = 1;
        }
        else
        {
            index = 0;
        }
    }
    else
    {
        if (i_vec[1] <= st_volt_comp->comp_i[3])
        {
            index = 3;
        }
        else if (i_vec[1] <= st_volt_comp->comp_i[4])
        {
            index = 4;
        }
        else
        {
            index = 5;
        }
    }

    temp[1]  = CCAL_MUL(i_vec[1], st_volt_comp->slope[index], MTR_Q_CURRENT + MTR_Q_RESISTANCE - MTR_Q_VOLTAGE);
    temp[1] += st_volt_comp->intcept[index];

    /* Scale the table by DC bus voltage  */
    temp[1] = CCAL_MUL(temp[1], st_volt_comp->vdc_ratio, MTR_Q_VOLTAGE + MTR_Q_VOLT_COMP_REF_VOLTAGE - MTR_Q_VOLTAGE);

    if (temp[1] > (st_volt_comp->volt_comp_limit))
    {
        temp[1] = st_volt_comp->volt_comp_limit;
    }

    st_volt_comp->volt_comp_array[1] = i_sign[1] * temp[1];

    /*============================================*/
    /*  W phase compensation voltage calculation  */
    /*============================================*/
    if (i_vec[2] < st_volt_comp->comp_i[2])
    {
        if (i_vec[2] >= st_volt_comp->comp_i[1])
        {
            index = 2;
        }
        else if (i_vec[2] >= st_volt_comp->comp_i[0])
        {
            index = 1;
        }
        else
        {
            index = 0;
        }
    }
    else
    {
        if (i_vec[2] <= st_volt_comp->comp_i[3])
        {
            index = 3;
        }
        else if (i_vec[2] <= st_volt_comp->comp_i[4])
        {
            index = 4;
        }
        else
        {
            index = 5;
        }
    }

    temp[2]  = CCAL_MUL(i_vec[2], st_volt_comp->slope[index], MTR_Q_CURRENT + MTR_Q_RESISTANCE - MTR_Q_VOLTAGE);
    temp[2] += st_volt_comp->intcept[index];

    /*  Scale the table by DC bus voltage  */
    temp[2] = CCAL_MUL(temp[2], st_volt_comp->vdc_ratio, MTR_Q_VOLTAGE + MTR_Q_VOLT_COMP_REF_VOLTAGE - MTR_Q_VOLTAGE);

    if (temp[2] > (st_volt_comp->volt_comp_limit))
    {
        temp[2] = st_volt_comp->volt_comp_limit;
    }

    st_volt_comp->volt_comp_array[2] = i_sign[2] * temp[2];
}                                      /* End of function rm_motor_volt_comp_calc */

/***********************************************************************************************************************
 * @brief Initializes the voltage error compensation module.
 *
 * This function initializes the provided voltage compensation structure by resetting the compensation voltage array
 * to zero for all three phases. It also sets up the linear interpolation table for voltage compensation using the
 * current and voltage error reference tables. For each table entry, the slope and intercept are calculated to be
 * used in later compensation calculations. The function ensures the voltage compensation structure is properly
 * configured for subsequent compensation operations.
 *
 * @param[in,out] st_volt_comp Pointer to the voltage error compensation structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_volt_error_comp_init (motor_volt_error_comp_t * st_volt_comp)
{
    uint8_t i;
    float   f4_temp0;
    float   f4_temp1;
    float   f4_temp_slope;
    float   f4_volt_comp_ref_voltage;  /* Runtime calculation of reference voltage from pu_voltage */

    for (i = 0; i < 3; i++)
    {
        st_volt_comp->volt_comp_array[i] = CCAL_ZERO;
    }

    /* Convert SI current breakpoints to QINT PU for comparison in calc */
    for (i = 0; i < MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE; i++)
    {
        st_volt_comp->comp_i[i] = FIX_fromfloat(st_volt_comp->f_comp_i[i] * st_volt_comp->f_pu_current, MTR_Q_CURRENT);
    }

    /* Calculate reference voltage from pu_voltage: 1.0 / (1.0/pu_voltage * pu_voltage) = 1.0 */
    /* But to be PU-aware: ref_voltage = 1.0 * st_volt_comp->f_pu_voltage (i.e., the PU scale) */
    f4_volt_comp_ref_voltage   = st_volt_comp->f_pu_voltage;
    st_volt_comp->comp_vdc_ref = FIX_fromfloat(f4_volt_comp_ref_voltage, MTR_Q_VOLT_COMP_REF_VOLTAGE);

    /* set compensation limit factor */
    st_volt_comp->comp_limit_factor = FIX_fromfloat(MTR_VOLT_COMP_LIMIT, MTR_Q_VOLT_COMP_LIMIT);
    rm_motor_volt_error_comp_vdc_update(st_volt_comp, st_volt_comp->vdc);

    /* linear interpolation table */
    for (i = 0; i < (MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE + 1); i++)
    {
        if (0 == i)
        {
            f4_temp0                 = st_volt_comp->f_comp_v[i];
            f4_temp1                 = st_volt_comp->f_comp_i[i];
            st_volt_comp->slope[i]   = FIX_fromfloat(f4_temp0 / f4_temp1, MTR_Q_RESISTANCE);
            st_volt_comp->intcept[i] = CCAL_ZERO;
        }
        else if (MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE == i)
        {
            st_volt_comp->slope[i]   = CCAL_ZERO;
            st_volt_comp->intcept[i] =
                FIX_fromfloat(
                    st_volt_comp->f_comp_v[MOTOR_VOLT_ERR_COMP_TABLE_ARRAY_SIZE - 1] * st_volt_comp->f_pu_voltage,
                    MTR_Q_VOLTAGE);
        }
        else
        {
            f4_temp0                 = st_volt_comp->f_comp_v[i] - st_volt_comp->f_comp_v[i - 1];
            f4_temp1                 = st_volt_comp->f_comp_i[i] - st_volt_comp->f_comp_i[i - 1];
            f4_temp_slope            = f4_temp0 / f4_temp1;
            st_volt_comp->slope[i]   = FIX_fromfloat(f4_temp_slope, MTR_Q_RESISTANCE);
            f4_temp0                 = f4_temp_slope * st_volt_comp->f_comp_i[i];
            st_volt_comp->intcept[i] = FIX_fromfloat(
                (st_volt_comp->f_comp_v[i] - f4_temp0) * st_volt_comp->f_pu_voltage,
                MTR_Q_VOLTAGE);
        }
    }
}                                      /* End of function rm_motor_voltage_error_compensation_init */

/***********************************************************************************************************************
 * @brief Resets the compensation voltage error values to zero for all three phases.
 *
 * This function sets all elements of the compensation voltage array within the provided
 * voltage compensation structure to zero, effectively clearing any previously calculated
 * compensation voltages. It is typically used to initialize or reset the voltage error
 * compensation state before starting new calculations.
 *
 * @param[in,out] st_volt_comp Pointer to the voltage error compensation structure.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_volt_error_comp_reset (motor_volt_error_comp_t * st_volt_comp)
{
    uint8_t i;

    for (i = 0; i < 3; i++)
    {
        st_volt_comp->volt_comp_array[i] = CCAL_ZERO;
    }
}                                      /* End of function rm_motor_voltage_error_compensation_reset */

/***********************************************************************************************************************
 * @brief Updates the DC bus voltage and related compensation parameters.
 *
 * This function updates the internal VDC value within the voltage error compensation structure,
 * calculates the VDC ratio based on the reference voltage, and determines the compensation voltage limit.
 *
 * @param[in,out] st_volt_comp Pointer to the voltage error compensation structure.
 * @param[in]     vdc          Inverter bus voltage.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_volt_error_comp_vdc_update (motor_volt_error_comp_t * st_volt_comp, ccal_num_t vdc)
{
    st_volt_comp->vdc       = vdc;
    st_volt_comp->vdc_ratio = CCAL_MUL(st_volt_comp->vdc,
                                       st_volt_comp->comp_vdc_ref,
                                       MTR_Q_VOLTAGE + MTR_Q_VOLT_COMP_REF_VOLTAGE -
                                       MTR_Q_VOLT_COMP_REF_VOLTAGE);
    st_volt_comp->volt_comp_limit = CCAL_MUL(st_volt_comp->vdc,
                                             st_volt_comp->comp_limit_factor,
                                             MTR_Q_VOLTAGE + MTR_Q_VOLT_COMP_LIMIT - MTR_Q_VOLTAGE);
}

/***********************************************************************************************************************
 * @brief Main function for voltage error compensation.
 *
 * This function applies voltage error compensation to the three-phase motor voltage array
 * based on the provided current array and inverter bus voltage. If compensation is enabled,
 * it updates the internal VDC value, calculates the compensation voltage limit, computes
 * the compensation voltages for each phase, and adds the calculated compensation to the
 * corresponding elements in the voltage array. If compensation is not enabled, the
 * compensation voltage array is reset to zero.
 *
 * @param[in,out] st_volt_comp Pointer to the voltage error compensation structure.
 * @param[in,out] p_f4_v_array Pointer to the three-phase voltage array to be compensated.
 * @param[in]     p_f4_i_array Pointer to the three-phase current array.
 * @param[in]     f4_vdc       Inverter bus voltage.
 *
 * @return None
 ***********************************************************************************************************************/
void rm_motor_volt_error_comp_main (motor_volt_error_comp_t * st_volt_comp,
                                    ccal_num_t              * p_v_array,
                                    ccal_num_t              * p_i_array,
                                    ccal_num_t                vdc)
{
    (void) vdc;

    if (MTR_VOLT_ERR_COMP_ENABLE == st_volt_comp->u1_volt_err_comp_enable)
    {
        /*===============================================*/
        /*      Calculate compensation voltage           */
        /*===============================================*/
        rm_motor_volt_error_comp_calc(p_i_array, st_volt_comp);

        p_v_array[0] += st_volt_comp->volt_comp_array[0];
        p_v_array[1] += st_volt_comp->volt_comp_array[1];
        p_v_array[2] += st_volt_comp->volt_comp_array[2];
    }
    else
    {
        st_volt_comp->volt_comp_array[0] = CCAL_ZERO;
        st_volt_comp->volt_comp_array[1] = CCAL_ZERO;
        st_volt_comp->volt_comp_array[2] = CCAL_ZERO;
    }
}                                      /* End of function rm_motor_voltage_error_compensation_main */
