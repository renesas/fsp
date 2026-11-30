/***********************************************************************************************************************
 * Copyright [2023] Renesas Electronics Corporation and/or its affiliates.  All Rights Reserved.
 *
 * This software and documentation are supplied by Renesas Electronics Corporation and/or its affiliates and may only
 * be used with products of Renesas Electronics Corp. and its affiliates ("Renesas").  No other uses are authorized.
 * Renesas products are sold pursuant to Renesas terms and conditions of sale.  Purchasers are solely responsible for
 * the selection and use of Renesas products and Renesas assumes no liability.  No license, express or implied, to any
 * intellectual property right is granted by Renesas.  This software is protected under all applicable laws, including
 * copyright laws. Renesas reserves the right to change or discontinue this software and/or this documentation.
 * THE SOFTWARE AND DOCUMENTATION IS DELIVERED TO YOU "AS IS," AND RENESAS MAKES NO REPRESENTATIONS OR WARRANTIES, AND
 * TO THE FULLEST EXTENT PERMISSIBLE UNDER APPLICABLE LAW, DISCLAIMS ALL WARRANTIES, WHETHER EXPLICITLY OR IMPLICITLY,
 * INCLUDING WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT, WITH RESPECT TO THE
 * SOFTWARE OR DOCUMENTATION.  RENESAS SHALL HAVE NO LIABILITY ARISING OUT OF ANY SECURITY VULNERABILITY OR BREACH.
 * TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT WILL RENESAS BE LIABLE TO YOU IN CONNECTION WITH THE SOFTWARE OR
 * DOCUMENTATION (OR ANY PERSON OR ENTITY CLAIMING RIGHTS DERIVED FROM YOU) FOR ANY LOSS, DAMAGES, OR CLAIMS WHATSOEVER,
 * INCLUDING, WITHOUT LIMITATION, ANY DIRECT, CONSEQUENTIAL, SPECIAL, INDIRECT, PUNITIVE, OR INCIDENTAL DAMAGES; ANY
 * LOST PROFITS, OTHER ECONOMIC DAMAGE, PROPERTY DAMAGE, OR PERSONAL INJURY; AND EVEN IF RENESAS HAS BEEN ADVISED OF THE
 * POSSIBILITY OF SUCH LOSS, DAMAGES, CLAIMS OR COSTS.
 **********************************************************************************************************************/

/**********************************************************************************************************************
 * File Name    : hw_adapt.c
 * Version      : 0.01
 *********************************************************************************************************************/
/**********************************************************************************************************************
 * History : DD.MM.YYYY Version  Description
 *********************************************************************************************************************/

/**********************************************************************************************************************
 Includes   <System Includes> , "Project Includes"
 *********************************************************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "bmca.h"
#include "gptp_api.h"
#include "hw_adapt.h"
#include "ptp_clock_timer.h"
#include "semphr.h"
#include "sync_8021_as.h"
#include "utils.h"

#if defined(__GNUC__) || defined(__clang__) || defined(__ICCARM__) || defined(__ARMCC_VERSION) || defined(__ICCRX__)
    #define ATTR_PACKED __attribute__((packed))
#else
    #define ATTR_PACKED
#endif

/**********************************************************************************************************************
 Macro definitions
 *********************************************************************************************************************/
#define ONE_SECOND                           ((uint32_t)1000000000)
#define ONE_SECOND_UINT64                    ((uint64_t)1000000000)
#define CLK_CLOCK_200MHZ                     (0x28000000)

#define GPTP_RATE_THREDHOLD                  (15000)
#define GPTP_TIME_VALUE_GET_PROCESSING_TIME  (645)
#define GPTP_MAXIMUM_ETHERNET_FRAME_SIZE     (1514)

#if (4 == ETHSW_CLOCK_PERIOD)
#define ETHSW_CLOCK_RATE_CORRECTION          (5)
#endif

#define ETHERNET_FRAME_HEADER_LENGTH         (14)
#define ETHERNET_FRAME_TYPE_GPTP             (0x88f7)

/**********************************************************************************************************************
 Local Typedef definitions
 *********************************************************************************************************************/
/* gPTP Tx status */
typedef enum
{
    GPTP_TX_STATUE_IDLE    = 0,
    GPTP_TX_STATUE_WAIT_TS = 1,
    GPTP_TX_STATUE_END     = 2,
    GPTP_TX_STATUE_ERROR   = 3,
} gptp_tx_status_t;

typedef enum e_gptp_send_result
{
    GPTP_SEND_RESULT_SUCCESS                           = 0U,
    GPTP_SEND_RESULT_FAILURE                           = 1U,
    GPTP_SEND_RESULT_TRANSMIT_TIMESTAMP_GET_FAILURE    = 2U,
} gptp_send_result_t;

/**********************************************************************************************************************
 Exported global variables
 *********************************************************************************************************************/

/**********************************************************************************************************************
 Private (static) variables and functions
 *********************************************************************************************************************/
static st_timestamp_t                   s_working_clock_tx_timestamp[NUMBER_OF_ETHERNET_PORTS]  = {0};
static st_timestamp_t                   s_master_tx_timestamp[NUMBER_OF_ETHERNET_PORTS]         = {0};
static int32_t                          s_new_timestamp[NUMBER_OF_ETHERNET_PORTS]               = {0};
static uint16_t                         s_tx_timestamp_id[NUMBER_OF_ETHERNET_PORTS]             = {0};
static ether_instance_t const *         s_ether_instances[NUMBER_OF_ETHERNET_PORTS]             = {0};
static gptp_instance_t const *          s_gptp_instance                                         = NULL;
static SemaphoreHandle_t                x_tx_function_mutex;

uint8_t g_mac_address[6] = {0};

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1
uint8_t g_ipv = 0;
#endif

static void gptp_clock_pulser( e_gptp_pulse_period_t period );
static void gptp_recv_func(uint8_t *recv_buff,
                           uint16_t recv_size,
                           uint16_t recv_port,
                           rmac_timestamp_t * p_timestamp);
static gptp_send_result_t gptp_write(uint8_t *p_send_buff,
                                     uint16_t frame_length,
                                     uint8_t port_number,
                                     rmac_timestamp_t * p_timestamp);
static bool parse_gptp_frame(uint8_t * p_buff, uint32_t length);

/**********************************************************************************************************************
 * Function Name: initialize_ptp_hardware_functionality
 * Description  : Initialize the ptp functions from the hardware
 * Arguments    : None
 * Return Value : None
 *********************************************************************************************************************/
void initialize_ptp_hardware_functionality(void)
{
    uint8_t   clock_cnt = 0;
    fsp_err_t err;

    for (clock_cnt = 0; clock_cnt < NUMBER_OF_HW_CLOCKS; clock_cnt++)
    {
        gptp_timer_cfg_t timer_cfg =
        {
         .clock_period = ETHSW_CLOCK_PERIOD,
        };

        err = s_gptp_instance->p_api->timerCfg(s_gptp_instance->p_ctrl, clock_cnt, &timer_cfg);
        if(FSP_SUCCESS == err)
        {
            err = s_gptp_instance->p_api->start(s_gptp_instance->p_ctrl, clock_cnt);
        }
        else
        {
            err = s_gptp_instance->p_api->stop(s_gptp_instance->p_ctrl, clock_cnt);
        }
    }

    x_tx_function_mutex = xSemaphoreCreateMutex();

    gptp_clock_pulser(GPTP_OUTPUT_PULSE_PERIOD);
    return;
}
/**********************************************************************************************************************
 * End of function initialize_ptp_hardware_functionality
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: send_frame
 * Description  : send a ptp frame
 * Arguments    : port_number       - The number of the egress ethernet port
 *                frame_length      - The length of the egress ptp frame
 *                p_frame_buffer    - Pointer to the frame buffer of the egress ptp frame
 *                p_tx_timestamp    - Return parameter for the tx timestamp if a timestamp is generated
 *                master_timestamp  - True if the transmission time of the local clock is needed
 * Return Value : usr_err_t
 *********************************************************************************************************************/
void send_frame(uint16_t port_number, uint16_t frame_length, uint8_t *p_frame_buffer, st_timestamp_t * p_tx_timestamp,
                bool master_timestamp)
{
    static st_timestamp_t   s_transmit_timestamp;
    gptp_timer_value_t     current_time     = {0};
    gptp_timer_value_t     working_time     = {0};

    /*Cast to ensure correct behavoir when moving pointer in memory*/
    uint8_t         message_type        = (p_frame_buffer[MESSAGE_ID_OFFSET])&(MESSAGE_ID_MASK);

    uint32_t temp_nanoseconds   = 0;
    uint32_t egress_latency     = TX_PHY_DELAY;

    int32_t  capture_diff       = 0;
    rmac_timestamp_t trans_timestamp = {0};
    uint32_t result = GPTP_SEND_RESULT_FAILURE;

    if(xSemaphoreTake(x_tx_function_mutex,portMAX_DELAY)==pdTRUE)
    {
        memset(&s_transmit_timestamp, 0, sizeof(st_timestamp_t));

        s_new_timestamp[port_number] = GPTP_TX_STATUE_WAIT_TS;

        /*frame is an event frame and needs a timestamp*/
        if (((message_type == MESSAGE_ID_SYNC)||(message_type == MESSAGE_ID_PDELAY_REQUEST)||(message_type == MESSAGE_ID_PDELAY_RESPONSE)) && \
            (NULL != p_tx_timestamp))
        {
            result = gptp_write(p_frame_buffer, frame_length, (uint8_t)(port_number), &trans_timestamp);
        }
        else
        {
            result = gptp_write(p_frame_buffer, frame_length, (uint8_t)(port_number), NULL);
        }

        if(GPTP_SEND_RESULT_SUCCESS == result)
        {
            s_working_clock_tx_timestamp[port_number].seconds_msb = 0;
            s_working_clock_tx_timestamp[port_number].seconds_lsb = trans_timestamp.sec_lower;
            s_working_clock_tx_timestamp[port_number].nanoseconds = trans_timestamp.ns;
            s_new_timestamp[port_number] = GPTP_TX_STATUE_END;
        }
        else
        {
            s_new_timestamp[port_number] = GPTP_TX_STATUE_END;
            goto send_end;
        }
        if (((message_type == MESSAGE_ID_SYNC)||(message_type == MESSAGE_ID_PDELAY_REQUEST)||(message_type == MESSAGE_ID_PDELAY_RESPONSE)) && \
            (NULL != p_tx_timestamp))
        {
            if (GPTP_TX_STATUE_END == s_new_timestamp[port_number])
            {
                if (master_timestamp)
                {
                    __disable_irq();
                    s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, LOCAL_CLOCK_TIMER, &current_time);
                    s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, SYNCRHONIZED_CLOCK_TIMER, &working_time);
                    __enable_irq();

                    // timestamp correction for second gptp driver function processing time
                    if(GPTP_TIME_VALUE_GET_PROCESSING_TIME > s_working_clock_tx_timestamp[port_number].nanoseconds)
                    {
                        s_working_clock_tx_timestamp[port_number].seconds_lsb = s_working_clock_tx_timestamp[port_number].seconds_lsb - 1;
                        s_working_clock_tx_timestamp[port_number].nanoseconds = s_working_clock_tx_timestamp[port_number].nanoseconds + ONE_SECOND;
                    }
                    s_working_clock_tx_timestamp[port_number].nanoseconds = s_working_clock_tx_timestamp[port_number].nanoseconds - \
                            GPTP_TIME_VALUE_GET_PROCESSING_TIME;

                    if (current_time.time_nsec > s_working_clock_tx_timestamp[port_number].nanoseconds)
                    {
                        capture_diff = current_time.time_nsec - s_working_clock_tx_timestamp[port_number].nanoseconds;
                    }
                    else
                    {
                        capture_diff = (ONE_SECOND + current_time.time_nsec) - s_working_clock_tx_timestamp[port_number].\
                                nanoseconds;
                    }


                    s_master_tx_timestamp[port_number].seconds_msb = 0;

                    if ((int32_t)working_time.time_nsec < (int32_t)capture_diff)
                    {
                        s_master_tx_timestamp[port_number].seconds_lsb = working_time.time_sec_lower - 1;
                        s_master_tx_timestamp[port_number].nanoseconds = ONE_SECOND + \
                                working_time.time_nsec - (uint32_t)capture_diff;
                    }
                    else
                    {
                        s_master_tx_timestamp[port_number].seconds_lsb = working_time.time_sec_lower;
                        s_master_tx_timestamp[port_number].nanoseconds = working_time.time_nsec - (uint32_t)capture_diff;
                    }

                    s_transmit_timestamp.seconds_msb = s_master_tx_timestamp[port_number].seconds_msb;
                    s_transmit_timestamp.seconds_lsb = s_master_tx_timestamp[port_number].seconds_lsb;

                    s_transmit_timestamp.nanoseconds = s_master_tx_timestamp[port_number].nanoseconds + egress_latency;

                    if (ONE_SECOND <= s_transmit_timestamp.nanoseconds)
                    {
                        temp_nanoseconds = s_transmit_timestamp.nanoseconds - ONE_SECOND;
                        s_transmit_timestamp.seconds_lsb = s_transmit_timestamp.seconds_lsb + 1;
                        s_transmit_timestamp.nanoseconds = temp_nanoseconds;
                    }
                }
                else
                {
                    if(message_type == MESSAGE_ID_SYNC)
                    {
                        // timestamp correction for second gptp driver function processing time
                        if(GPTP_TIME_VALUE_GET_PROCESSING_TIME > s_working_clock_tx_timestamp[port_number].nanoseconds)
                        {
                            s_working_clock_tx_timestamp[port_number].seconds_lsb = s_working_clock_tx_timestamp[port_number].seconds_lsb - 1;
                            s_working_clock_tx_timestamp[port_number].nanoseconds = s_working_clock_tx_timestamp[port_number].nanoseconds + ONE_SECOND;
                        }
                        s_working_clock_tx_timestamp[port_number].nanoseconds = s_working_clock_tx_timestamp[port_number].nanoseconds - \
                                GPTP_TIME_VALUE_GET_PROCESSING_TIME;
                    }

                    s_transmit_timestamp.seconds_msb = s_working_clock_tx_timestamp[port_number].seconds_msb;
                    s_transmit_timestamp.seconds_lsb = s_working_clock_tx_timestamp[port_number].seconds_lsb;
                    s_transmit_timestamp.nanoseconds = s_working_clock_tx_timestamp[port_number].nanoseconds + \
                            egress_latency;

                    if (ONE_SECOND <= s_transmit_timestamp.nanoseconds)
                    {
                        temp_nanoseconds = s_transmit_timestamp.nanoseconds - ONE_SECOND;
                        s_transmit_timestamp.seconds_lsb = s_transmit_timestamp.seconds_lsb + 1;
                        s_transmit_timestamp.nanoseconds = temp_nanoseconds;
                    }

                }
                memcpy(p_tx_timestamp,&s_transmit_timestamp,sizeof(st_timestamp_t));
            }
            else
            {
                static uint32_t s_tx_id_error;
                static uint32_t s_tx_time_out;

                if (GPTP_TX_STATUE_ERROR == s_new_timestamp[port_number])
                {
                    s_tx_id_error++;
                }
                else
                {
                    s_tx_time_out++;
                }
            }
            s_tx_timestamp_id[port_number] = (s_tx_timestamp_id[port_number] + 1) & 0x007f;
        }

        send_end:
            s_new_timestamp[port_number] = GPTP_TX_STATUE_IDLE;
            xSemaphoreGive(x_tx_function_mutex);
    }
    return;
}

/**********************************************************************************************************************
 * End of function send_frame
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: set_clock_value
 * Description  : Set the clock to an new time value
 * Arguments    : clock_id      - The clock id of the clock that should be set
 *                p_time_to_set - The time that should be set
 * Return Value : None
 *********************************************************************************************************************/
void set_clock_value(uint8_t clock_id, st_timestamp_t * p_time_to_set)
{
    gptp_timer_value_t       current_time   = {0};

    s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, clock_id, &current_time);

    uint64_t timestamp_master = (uint64_t) p_time_to_set->seconds_lsb  * ONE_SECOND_UINT64 + \
            (uint64_t)p_time_to_set->nanoseconds;
    uint64_t timestamp_slave  = (uint64_t) current_time.time_sec_lower * ONE_SECOND_UINT64 + \
            (uint64_t)current_time.time_nsec;
    int64_t offset = (int64_t)(timestamp_master - timestamp_slave);

    s_gptp_instance->p_api->timerOffsetSet(s_gptp_instance->p_ctrl, clock_id, offset);

    gptp_clock_pulser(GPTP_OUTPUT_PULSE_PERIOD);
    return;
}
/**********************************************************************************************************************
 * End of function set_clock_value
 *********************************************************************************************************************/

void set_and_adjust(uint8_t clock_id, int64_t offset_from_master)
{
    if ((offset_from_master < GPTP_RATE_THREDHOLD) && (offset_from_master > -GPTP_RATE_THREDHOLD))
    {
        adjust_clock(clock_id, offset_from_master);
    }
    else
    {
        s_gptp_instance->p_api->timerOffsetSet(s_gptp_instance->p_ctrl, clock_id, offset_from_master);

/* If ETHSW Freq is 250MHz, cannot to sync only offsetSet,  */
#if (4 == ETHSW_CLOCK_PERIOD)
        adjust_clock(clock_id, (offset_from_master * (int64_t)ETHSW_CLOCK_RATE_CORRECTION));
#endif
    }
    return;
}

/**********************************************************************************************************************
 * Function Name: get_clock_value
 * Description  : Get the current time value in a timestamp format
 * Arguments    : clock_id              - The clock id of the clock that should be read
 *                p_current_clock_value - The current clock value
 * Return Value : None
 *********************************************************************************************************************/
void get_clock_value(uint8_t clock_id, st_timestamp_t * p_current_clock_value)
{
    gptp_timer_value_t get_time = {0};

    s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, clock_id, &get_time);

    p_current_clock_value->seconds_msb = 0;
    p_current_clock_value->seconds_lsb = get_time.time_sec_lower;
    p_current_clock_value->nanoseconds = get_time.time_nsec;

    return;
}
/**********************************************************************************************************************
 * End of function get_clock_value
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: get_clock_value_all
 * Description  : Get the current time value in a timestamp format
 * Arguments    : p_current_clock_value1   - Current clock value of timer 0
 *                p_current_clock_value2   - Current clock value of timer 1
 * Return Value : None
 *********************************************************************************************************************/
void get_clock_value_all(st_timestamp_t * p_current_clock_value1, st_timestamp_t * p_current_clock_value2)
{
    gptp_timer_value_t get_time1 = {0};
    gptp_timer_value_t get_time2 = {0};

    __disable_irq();
    s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, LOCAL_CLOCK_TIMER, &get_time1);
    s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, SYNCRHONIZED_CLOCK_TIMER, &get_time2);
    __enable_irq();

    p_current_clock_value1->seconds_msb = 0;
    p_current_clock_value1->seconds_lsb = get_time1.time_sec_lower;
    p_current_clock_value1->nanoseconds = get_time1.time_nsec;

    p_current_clock_value2->seconds_msb = 0;
    p_current_clock_value2->seconds_lsb = get_time2.time_sec_lower;
    p_current_clock_value2->nanoseconds = get_time2.time_nsec;

    return;
}
/**********************************************************************************************************************
 * End of function get_clock_value_all
 *********************************************************************************************************************/




/**********************************************************************************************************************
 * Function Name: adjust_clock
 * Description  : Adjust the clock
 * Arguments    : clock_id  - The clock id of the clock which should be adjusted
 *                offset    - The offset that should be adjusted
 * Return Value : None
 *********************************************************************************************************************/
void adjust_clock(uint8_t clock_id, int64_t offset)
{
    static uint32_t rate_value = CLK_CLOCK_200MHZ;
    static int64_t  offset_old          = 0;

    float offset_rate  = 0.0;

    if(abs((int32_t)offset_old) < abs((int32_t)offset))
    {
        if(0 < offset)
        {
            offset_rate = ((float)(offset) / (float)CLOCK_FREQ);
            rate_value  += (uint32_t)(offset_rate * (2 << 26));
        }
        else if(0 > offset)
        {
            offset_rate = ((float)(offset * (int64_t)-1 ) / (float)CLOCK_FREQ);
            rate_value  -= (uint32_t)(offset_rate * (2 << 26));
        }
        else
        {
            // rate value is not changed
        }

        s_gptp_instance->p_api->timerRateSet(s_gptp_instance->p_ctrl, clock_id, rate_value);
    }
    offset_old = offset;
    return;
}
/**********************************************************************************************************************
 * End of function adjust_clock
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: get_link_state
 * Description  : Get the link state for a port number
 * Arguments    : port_number   - The port number of the port where the link state should be checked
 *                p_state       - The link state
 * Return Value : None
 *********************************************************************************************************************/
void get_link_state(uint16_t port_number, uint8_t * p_state)
{
    for (uint8_t rmac_cnt = 0; rmac_cnt < NUMBER_OF_ETHERNET_PORTS; rmac_cnt++)
    {
        if (NULL == s_ether_instances[rmac_cnt])
        {
            continue;
        }

        s_ether_instances[rmac_cnt]->p_api->linkProcess(s_ether_instances[rmac_cnt]->p_ctrl);
        if (rmac_cnt == port_number)
        {
            *p_state = ((rmac_instance_ctrl_t *)(s_ether_instances[rmac_cnt]->p_ctrl))->link_establish_status;
        }
    }

    return;
}
/**********************************************************************************************************************
 * End of function get_link_state
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: get_src_mac_address
 * Description  : Get the source mac address of a port
 * Arguments    : None
 * Return Value : port_src_mac_addr - Pointer to the associated source mac address
 *********************************************************************************************************************/
uint8_t * get_src_mac_address(void)
{
    return g_mac_address;
}
/**********************************************************************************************************************
 * End of function get_src_mac_address
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: gptp_clock_pulser
 * Description  : Configure the PPS output
 * Arguments    : period - The PPS output period
 * Return Value : None
 *********************************************************************************************************************/
static void gptp_clock_pulser( e_gptp_pulse_period_t period )
{
    fsp_err_t                   ercd;
    gptp_timer_value_t          ts = {0};
    gptp_pulse_generator_t      pulse = {0};
    gptp_pulsed_output_cfg_t    pulse_cfgs[BSP_FEATURE_ESWM_GPTP_PULSE_GENERATOR_NUM] = {0};
    uint32_t    time_num = SYNCRHONIZED_CLOCK_TIMER;

    ercd = s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, (uint8_t) time_num, &ts);

    if ( FSP_SUCCESS != ercd )
    {
        USR_DEBUG_PRINT( "%s:failed to tsGet. ercd =[%d]\n",
                         __func__,
                         ercd );
        return;
    }

    for (uint8_t i = 0; i < BSP_FEATURE_ESWM_GPTP_PULSE_GENERATOR_NUM; i++)
    {
        pulse_cfgs[i].pulse_num        = 0;
        pulse_cfgs[i].start_sec_lower  = ts.time_sec_lower + 2;
        pulse_cfgs[i].start_sec_upper  = ts.time_sec_upper;
        pulse_cfgs[i].start_ns         = 0;
        pulse.p_pulsed_output_cfg_list[i] = &pulse_cfgs[i];
    }

    switch ( period )
    {
        case GPTP_PULSE_PERIOD_SEC:
            for (uint8_t i = 0; i < BSP_FEATURE_ESWM_GPTP_PULSE_GENERATOR_NUM; i++)
            {
                pulse_cfgs[i].wide             = 62500;       // wide: 62500 * 8 = 500,000ns = 500us
                pulse_cfgs[i].period_sec_lower = 1;           // period: 1s
                pulse_cfgs[i].period_sec_upper = 0;           // period: 1s
                pulse_cfgs[i].period_ns        = 0;
                pulse.p_pulsed_output_cfg_list[i] = &pulse_cfgs[i];
            }
            break;
        case GPTP_PULSE_PERIOD_MSEC:
            for (uint8_t i = 0; i < BSP_FEATURE_ESWM_GPTP_PULSE_GENERATOR_NUM; i++)
            {
                pulse_cfgs[i].wide             = 62500;       // wide: 625 * 8 = 5,000ns = 5us
                pulse_cfgs[i].period_sec_lower = 0;           // period: 1ms
                pulse_cfgs[i].period_sec_upper = 0;           // period: 1ms
                pulse_cfgs[i].period_ns        = 1000*1000;
                pulse.p_pulsed_output_cfg_list[i] = &pulse_cfgs[i];
            }
            break;
        default:
            return;
    }

    ercd = R_GPTP_PulseGeneratorSet (s_gptp_instance->p_ctrl, (uint8_t)time_num, &pulse);

    if ( FSP_SUCCESS != ercd )
    {
        USR_DEBUG_PRINT( "%s:failed to pulseGeneratorSet. ercd =[%d]\n",
                         __func__,
                         ercd );
        return;
    }

}
/**********************************************************************************************************************
 * End of function gptp_clock_pulser
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: gptp_recv_func
 * Description  : Process a received gPTP frame and convert the RMAC timestamp to a gPTP timestamp
 * Arguments    : p_recv_buff   - Pointer to the received frame buffer
 *                recv_size   - Length of the received frame
 *                recv_port   - Port number where the frame was received
 *                p_timestamp - Receive timestamp provided by the RMAC driver
 * Return Value : None
 *********************************************************************************************************************/
static void gptp_recv_func(uint8_t *recv_buff,
                    uint16_t recv_size,
                    uint16_t recv_port,
                    rmac_timestamp_t * p_timestamp)
{
    static st_timestamp_t   s_receive_timestamp = {0};
    static st_timestamp_t   s_working_time      = {0};
    gptp_timer_value_t      current_time        = {0};
    gptp_timer_value_t      working_time        = {0};

    static uint8_t          s_rx_frame[512]     = {0};
    uint16_t                cnt                 = 0;
    int32_t                 capture_diff        = 0;
    uint8_t                 ptp_message_id      = 0;
    uint32_t ingress_latency                    = RX_PHY_DELAY;

    ptp_message_id = (recv_buff[RX_FRAME_MESSAGE_ID_OFFSET])&MESSAGE_ID_MASK;

    st_timestamp_t recv_timestamp = {0};
    recv_timestamp.seconds_lsb = p_timestamp->sec_lower;
    recv_timestamp.nanoseconds = p_timestamp->ns;

    memset(&s_rx_frame, 0, 512);
    memset(&s_receive_timestamp, 0, sizeof(st_timestamp_t));

    /*extract and correct rx timestamp*/
    if ((ptp_message_id == MESSAGE_ID_SYNC)||(ptp_message_id == MESSAGE_ID_PDELAY_REQUEST)||(ptp_message_id == MESSAGE_ID_PDELAY_RESPONSE))
    {
        if (ptp_message_id == MESSAGE_ID_SYNC) // if the frame contains a sync message
        {
            __disable_irq();
            s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, LOCAL_CLOCK_TIMER, &current_time);
            s_gptp_instance->p_api->timerValueGet(s_gptp_instance->p_ctrl, SYNCRHONIZED_CLOCK_TIMER, &working_time);
            __enable_irq();

            s_receive_timestamp.seconds_msb = 0;
            s_receive_timestamp.seconds_lsb = recv_timestamp.seconds_lsb;
            s_receive_timestamp.nanoseconds = recv_timestamp.nanoseconds;

            // timestamp correction for second gptp driver function processing time
            if(GPTP_TIME_VALUE_GET_PROCESSING_TIME > s_receive_timestamp.nanoseconds)
            {
                s_receive_timestamp.seconds_lsb = s_receive_timestamp.seconds_lsb - 1;
                s_receive_timestamp.nanoseconds = s_receive_timestamp.nanoseconds + ONE_SECOND;
            }

            s_receive_timestamp.nanoseconds = s_receive_timestamp.nanoseconds - \
                    GPTP_TIME_VALUE_GET_PROCESSING_TIME;

            // calculate reception delay
            if (s_receive_timestamp.nanoseconds < ingress_latency)
            {
                s_receive_timestamp.seconds_lsb = s_receive_timestamp.seconds_lsb - 1;
                s_receive_timestamp.nanoseconds = s_receive_timestamp.nanoseconds + ONE_SECOND;
            }

            s_receive_timestamp.nanoseconds = s_receive_timestamp.nanoseconds - ingress_latency;

            if(current_time.time_nsec > s_receive_timestamp.nanoseconds)
            {
                capture_diff = (int32_t)current_time.time_nsec - (int32_t)s_receive_timestamp.nanoseconds;
            }
            else
            {
                capture_diff = (int32_t)current_time.time_nsec - (int32_t)s_receive_timestamp.nanoseconds + \
                        (int32_t)ONE_SECOND;
            }

            s_working_time.seconds_msb = 0;
            if (0 > ((int32_t)working_time.time_nsec - (int32_t)capture_diff))
            {
                s_working_time.seconds_lsb = working_time.time_sec_lower - 1;
                s_working_time.nanoseconds = ONE_SECOND + working_time.time_nsec - (uint32_t)capture_diff;
            }
            else
            {
                s_working_time.seconds_lsb = working_time.time_sec_lower;
                s_working_time.nanoseconds = working_time.time_nsec - (uint32_t)capture_diff;
            }
        }
        else
        {
            s_receive_timestamp.seconds_msb = 0;
            s_receive_timestamp.seconds_lsb = recv_timestamp.seconds_lsb;
            s_receive_timestamp.nanoseconds = recv_timestamp.nanoseconds;

            // calculate reception delay
            if (s_receive_timestamp.nanoseconds < ingress_latency)
            {
                s_receive_timestamp.seconds_lsb = s_receive_timestamp.seconds_lsb - 1;
                s_receive_timestamp.nanoseconds = s_receive_timestamp.nanoseconds + ONE_SECOND;
            }

            s_receive_timestamp.nanoseconds = s_receive_timestamp.nanoseconds - ingress_latency;
        }
    }
    for (cnt = 0; cnt < recv_size; cnt++)
    {
        s_rx_frame[cnt] = recv_buff[cnt];
    }

    /*Cast from uint8 to uint8_t* */
    receive_8021_as_frame(recv_port, (uint8_t *)s_rx_frame, &s_working_time, &s_receive_timestamp);
}
/**********************************************************************************************************************
 * End of function gptp_recv_func
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: gptp_initialize
 * Description  : Initialize the gPTP hardware adaptation layer
 * Arguments    : p_ctrl - Pointer to the gPTP ESWM control block
 * Return Value : FSP_SUCCESS - Initialization completed successfully
 *                Other error codes returned by the lower layer
 *********************************************************************************************************************/
fsp_err_t gptp_initialize (gptp_eswm_instance_ctrl_t * const p_ctrl)
{
    fsp_err_t err = FSP_SUCCESS;
    rmac_extended_cfg_t * p_ether_extend;
    layer3_switch_extended_cfg_t * p_switch_extend;

    for (uint8_t i = 0; i < NUMBER_OF_ETHERNET_PORTS; i++)
    {
        if (NULL != p_ctrl->p_cfg->p_ether_instances[i])
        {
            s_ether_instances[p_ctrl->p_cfg->p_ether_instances[i]->p_cfg->channel] = p_ctrl->p_cfg->p_ether_instances[i];

            /* Get the gptp instance. */
            p_ether_extend = (rmac_extended_cfg_t *)p_ctrl->p_cfg->p_ether_instances[i]->p_cfg->p_extend;
            p_switch_extend = (layer3_switch_extended_cfg_t *)p_ether_extend->p_ether_switch->p_cfg->p_extend;
                if (NULL != p_switch_extend->p_gptp_instance)
            {
                s_gptp_instance = p_switch_extend->p_gptp_instance;
            }
        }
    }

    memcpy(&g_mac_address[0], p_ctrl->p_mac_address, 6);

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1
    g_ipv = p_ctrl->ipv;
#endif

    initialize8021AS();

    return err;
}
/**********************************************************************************************************************
 * End of function gptp_initialize
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: gptp_link_process
 * Description  : Update the link status of all configured RMAC ports
 * Arguments    : None
 * Return Value : FSP_SUCCESS - Link processing completed successfully
 *                Other error codes returned by the RMAC driver
 *********************************************************************************************************************/
fsp_err_t gptp_link_process(void)
{
    fsp_err_t err = FSP_SUCCESS;
    for(uint8_t rmac_cnt = 0; rmac_cnt < NUMBER_OF_ETHERNET_PORTS; rmac_cnt++)
    {
       if(NULL == s_ether_instances[rmac_cnt])
       {
           continue;
       }

       err = s_ether_instances[rmac_cnt]->p_api->linkProcess(s_ether_instances[rmac_cnt]->p_ctrl);
    }
    return err;
}
/**********************************************************************************************************************
 * End of function gptp_link_process
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: gptp_read
 * Description  : Read and process received frames from all configured RMAC ports
 * Arguments    : p_ctrl - Pointer to the gPTP ESWM control block
 * Return Value : None
 *********************************************************************************************************************/
void gptp_read(gptp_sys_freertos_instance_ctrl_t * p_ctrl)
{
    rmac_timestamp_t timestamp = {0};

    uint8_t  recv_buffer[GPTP_MAXIMUM_ETHERNET_FRAME_SIZE] = {0};
    uint8_t* p_recv_buff_address = NULL;
    uint32_t recv_length = 0;

    for(uint8_t rmac_cnt = 0; rmac_cnt < NUMBER_OF_ETHERNET_PORTS; rmac_cnt++)
    {
       if(NULL == s_ether_instances[rmac_cnt])
       {
           continue;
       }

       fsp_err_t err = FSP_SUCCESS;

       ether_zerocopy_t zero_copy_mode = s_ether_instances[rmac_cnt]->p_cfg->zerocopy;

       while(FSP_SUCCESS == err)
       {
           R_RMAC_GetRxTimestamp(s_ether_instances[rmac_cnt]->p_ctrl, &timestamp);
           if(ETHER_ZEROCOPY_ENABLE == zero_copy_mode)
           {
               err = s_ether_instances[rmac_cnt]->p_api->read(s_ether_instances[rmac_cnt]->p_ctrl, (void *)&p_recv_buff_address, &recv_length);
           }
           else
           {
               err = s_ether_instances[rmac_cnt]->p_api->read(s_ether_instances[rmac_cnt]->p_ctrl, (void *) recv_buffer, &recv_length);
               p_recv_buff_address = recv_buffer;
           }

           if(FSP_SUCCESS == err)
           {
               /* Analyze the received frame. */
               if(parse_gptp_frame(p_recv_buff_address, recv_length))
               {
                   /* If the analysis indicates that it is a gPTP frame, process it within the stack. */
                   gptp_recv_func(p_recv_buff_address, (uint16_t)recv_length, s_ether_instances[rmac_cnt]->p_cfg->channel, &timestamp);
               }
               else
               {
                   /* If the analysis indicates that it is not a gPTP frame, notify via a callback function. */
                   if(NULL != p_ctrl->p_cfg->p_callback)
                   {
                       gptp_sys_port_callback_args_t callback_args =
                       {
                        .p_recv_buffer    = p_recv_buff_address,
                        .recv_buffer_size = recv_length,
                       };

                       p_ctrl->p_cfg->p_callback(&callback_args);
                   }
               }
           }

           if(ETHER_ZEROCOPY_ENABLE == zero_copy_mode)
           {
               err = s_ether_instances[rmac_cnt]->p_api->bufferRelease(s_ether_instances[rmac_cnt]->p_ctrl);
           }
       }
    }

    return;
}
/**********************************************************************************************************************
 * End of function gptp_read
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: gptp_write
 * Description  : Send a frame through the specified RMAC port and optionally obtain a transmit timestamp
 * Arguments    : p_send_buff  - Pointer to the frame buffer to transmit
 *                frame_length - Length of the frame to transmit
 *                port_number  - Egress RMAC port number
 *                p_timestamp  - Pointer to the transmit timestamp storage area
 * Return Value : gptp_send_result_t
 *********************************************************************************************************************/
static gptp_send_result_t gptp_write(uint8_t *p_send_buff, uint16_t frame_length, uint8_t port_number, rmac_timestamp_t * p_timestamp)
{
    // invalid argument
    if(port_number >= NUMBER_OF_ETHERNET_PORTS)
    {
        return GPTP_SEND_RESULT_FAILURE;
    }

    // RMAC is not open
    if(NULL == s_ether_instances[port_number])
    {
        return GPTP_SEND_RESULT_FAILURE;
    }

    if(NULL != p_timestamp)
    {
        rmac_write_cfg_t write_cfg = {.tx_timestamp_enable = 1,};
        R_RMAC_SetWriteConfig(s_ether_instances[port_number]->p_ctrl, &write_cfg);
    }

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1
    uint8_t p_send_buffer[RMAC_SEND_BUFFER_SIZE_WITH_CTRL_TAG] = {0};

    rmac_send_ctrl_tag_t send_ctrl =
    {
     .ipv_enable = true,
     .ipv        = g_ipv,
    };

    memcpy(p_send_buffer, p_send_buff, frame_length);
    memcpy(&p_send_buffer[RMAC_SEND_CTRL_TAG_POS], &send_ctrl, RMAC_SEND_CTRL_TAG_SIZE);
#endif

#if RMAC_CFG_TAS_BASED_FRAME_TRANSMISSION == 1
    fsp_err_t err = s_ether_instances[port_number]->p_api->write(s_ether_instances[port_number]->p_ctrl, p_send_buffer, frame_length);
#else
    fsp_err_t err = s_ether_instances[port_number]->p_api->write(s_ether_instances[port_number]->p_ctrl, p_send_buff, frame_length);
#endif

    if(FSP_SUCCESS == err)
    {
        if(NULL != p_timestamp)
        {
            R_RMAC_GetTxTimestamp(s_ether_instances[port_number]->p_ctrl, p_timestamp);
        }
        return GPTP_SEND_RESULT_SUCCESS;
    }
    else if(FSP_ERR_NOT_FOUND == err)
    {
        return GPTP_SEND_RESULT_TRANSMIT_TIMESTAMP_GET_FAILURE;
    }
    return GPTP_SEND_RESULT_FAILURE;
}
/**********************************************************************************************************************
 * End of function gptp_write
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: gptp_tx_mutex_lock
 * Description  : Acquire the gPTP transmit mutex
 * Arguments    : None
 * Return Value : FSP_SUCCESS      - The mutex was successfully acquired
 *                FSP_ERR_ASSERTION - The mutex is not available or could not be acquired
 *********************************************************************************************************************/
fsp_err_t gptp_tx_mutex_lock(void)
{
    fsp_err_t err = FSP_ERR_ASSERTION;

    if(NULL != x_tx_function_mutex)
    {
        if(pdTRUE == xSemaphoreTake(x_tx_function_mutex, portMAX_DELAY))
        {
            err = FSP_SUCCESS;
        }
    }

    return err;
}
/**********************************************************************************************************************
 * End of function gptp_tx_mutex_lock
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: gptp_tx_mutex_unlock
 * Description  : Release the gPTP transmit mutex
 * Arguments    : None
 * Return Value : FSP_SUCCESS      - The mutex was successfully released
 *                FSP_ERR_ASSERTION - The mutex is not available or could not be released
 *********************************************************************************************************************/
fsp_err_t  gptp_tx_mutex_unlock(void)
{
    fsp_err_t err = FSP_ERR_ASSERTION;

    if(NULL != x_tx_function_mutex)
    {
        if(pdTRUE == xSemaphoreGive(x_tx_function_mutex))
        {
            err = FSP_SUCCESS;
         }
    }

    return err;
}
/**********************************************************************************************************************
 * End of function gptp_tx_mutex_unlock
 *********************************************************************************************************************/

/**********************************************************************************************************************
 * Function Name: parse_gptp_frame
 * Description  : Check whether the specified Ethernet frame is a gPTP frame
 * Arguments    : p_buff - Pointer to the received frame buffer
 *                length - Length of the received frame
 * Return Value : true  - gPTP frame
 *                false - Otherwise
 *********************************************************************************************************************/
static bool parse_gptp_frame(uint8_t * p_buff, uint32_t length)
{
    bool     result     = false;
    uint16_t frame_type = 0;

    /* If the Ethernet header cannot be read, it cannot be processed and is therefore skipped. */
    if(length <= ETHERNET_FRAME_HEADER_LENGTH)
    {
        result = false;
        return result;
    }

    frame_type = (p_buff[12] << 8) | p_buff[13];

    if(frame_type == ETHERNET_FRAME_TYPE_GPTP)
    {
        result = true;
    }
    else
    {
        result = false;
    }

    return result;
}
/**********************************************************************************************************************
 * End of function parse_gptp_frame
 *********************************************************************************************************************/
