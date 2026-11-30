/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef RM_MOTOR_SHARED_CONSTANTS_H
#define RM_MOTOR_SHARED_CONSTANTS_H

#define MOTOR_FUNDLIB_FLAG_CLEAR       (0)                            /* Flag clear */
#define MOTOR_FUNDLIB_FLAG_SET         (1)                            /* Flag set */

#define MOTOR_FUNDLIB_MULTIPLE_HALF    (0.5F)                         /* Multiple of 0.5 */
#define MOTOR_FUNDLIB_MULTIPLE_2       (2.0F)                         /* Multiple of 2 */
#define MOTOR_FUNDLIB_MULTIPLE_3       (3.0F)                         /* Multiple of 3 */
#define MOTOR_FUNDLIB_MULTIPLE_4       (4.0F)                         /* Multiple of 4 */
#define MOTOR_FUNDLIB_MULTIPLE_5       (5.0F)                         /* Multiple of 5 */
#define MOTOR_FUNDLIB_MULTIPLE_8       (8.0F)                         /* Multiple of 8 */

#define MOTOR_FUNDLIB_TWOPI            (3.14159265358979F * 2.0F)     /* Two times pi */
#define MOTOR_FUNDLIB_RPM2RAD          (MOTOR_FUNDLIB_TWOPI / 60.0F)  /* Conversion from RPM to rad/s */
#define MOTOR_FUNDLIB_RAD2RPM          (60.0F / MOTOR_FUNDLIB_TWOPI)  /* Conversion from rad/s to RPM */
#define MOTOR_FUNDLIB_DEG2RAD          (MOTOR_FUNDLIB_TWOPI / 360.0F) /* Conversion from degrees to radians */
#define MOTOR_FUNDLIB_SQRT_2           (1.41421356F)                  /* Square root of 2 */
#define MOTOR_FUNDLIB_SQRT_3           (1.7320508F)                   /* Square root of 3 */
#define MOTOR_FUNDLIB_DIV_8BIT         (1.0F / 256.0F)                /* Division by 8-bit */

#define MOTOR_FUNDLIB_TWOPI_60         MOTOR_FUNDLIB_RPM2RAD          /* Two times pi divided by 60 */
#define MOTOR_FUNDLIB_RAD_TRANS        MOTOR_FUNDLIB_DEG2RAD          /* Conversion from degrees to radians */

#define MOTOR_CTRLMODE_DEFAULT         (0)                            /* Default control mode */
#define MOTOR_CTRLMODE_ID_UP_REF       (1)                            /* Control mode: ID up reference */
#define MOTOR_CTRLMODE_IDIQ_REF        (2)                            /* Control mode: ID/IQ reference */
#define MOTOR_CTRLMODE_VDVQ_INJ        (3)                            /* Control mode: VDVQ injection */
#define MOTOR_CTRLMODE_VDVQ_REF        (4)                            /* Control mode: VDVQ reference */
#define MOTOR_CTRLMODE_VUVW_REF        (5)                            /* Control mode: VUVW reference */

#endif                                                                /* RM_MOTOR_SHARED_CONSTANTS_H */
