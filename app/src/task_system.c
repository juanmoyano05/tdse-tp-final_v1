/*
 * Copyright (c) 2026 Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * @author : Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"
#include <stddef.h>

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"


#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_actuator_hm10_interface.h"
#include "task_actuator_led_interface.h"
#include "sht30.h"

/********************** macros and definitions *******************************/
#define DEL_SYS_MIN			0ul
#define DEL_SYS_MED			250ul
#define DEL_SYS_MAX			500ul

/* Modes to excite Task System */
typedef enum task_system_mode {NORMAL, SETUP, FALLA} task_system_mode_t;

#define SYSTEM_DTA_QTY	3

/********************** internal data declaration ****************************/
task_system_dta_t task_system_dta_list[SYSTEM_DTA_QTY];

/********************** internal functions declaration ***********************/
void task_system_normal_statechart(void);
void task_system_setup_statechart(void);
void task_system_falla_statechart(void);


void task_system_set_mode(task_system_mode_t);

/********************** internal data definition *****************************/
const char *p_task_system 		= "Task System (System Statechart)";
const char *p_task_system_ 		= "Non-Blocking Code";
const char *p_task_system__ 	= "(Update by Time Code, period = 1mS)";
static const char error_string[SYSTEM_TX_BUF_LEN] = "--- ERROR --- \r\n\0";

/********************** external data declaration ****************************/
task_system_mode_t g_task_system_mode;

/********************** private functions definition  ************************/

// Writes 9 bytes (no null terminator) into dst: L:XXXXX.X
static void write_val(char *dst, char label, float val) {
    // Catch negative values and NaN safely
    if (!(val >= 0.0f)) val = 0.0f;
    if (val > 99999.9f) val = 99999.9f;

    // Scale by 10 and round to the nearest tenth (0 to 999999)
    int32_t scaled = (long)(val * 10.0f + 0.5f);
    if (scaled > 999999L) scaled = 999999L;

    dst[0] = label;
    dst[1] = ':';
    dst[2] = '0' + (char)(scaled / 100000L);        // Ten-thousands
    dst[3] = '0' + (char)((scaled / 10000L) % 10);  // Thousands
    dst[4] = '0' + (char)((scaled / 1000L) % 10);   // Hundreds
    dst[5] = '0' + (char)((scaled / 100L) % 10);    // Tens
    dst[6] = '0' + (char)((scaled / 10L) % 10);     // Ones
    dst[7] = '.';
    dst[8] = '0' + (char)(scaled % 10);             // Tenths
}

void prepare_buffer(char *buf, int buf_len, float temp, float hum, float co2, float gas) {
    // Total output is 36 chars (4 * 9) + 1 null terminator = 37 bytes
    if (buf == NULL || buf_len < SYSTEM_TX_BUF_LEN) {
        if (buf != NULL && buf_len > 0) buf[0] = '\0';
        return;
    }

    write_val(buf + 0,  'T', temp);
    write_val(buf + 9,  'H', hum);
    write_val(buf + 18, 'C', co2);
    write_val(buf + 27, 'G', gas);
    buf[36] = '\0';
}


/********************** external functions definition ************************/
void task_system_init(void *parameters)
{
	uint32_t index;
	task_system_dta_t 	*p_task_system_dta;
	task_system_st_t	state;
	task_system_ev_t	event;
	bool b_event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_system_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_system), p_task_system);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_system), p_task_system_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_system), p_task_system__);

	init_event_task_system();

	task_system_set_mode(NORMAL);

	for (index = 0; SYSTEM_DTA_QTY > index; index++)
	{
		/* Update Task System Data Pointer */
		p_task_system_dta = &task_system_dta_list[index];

		/* Init & Print out: Task execution FSM */
		state = ST_SYS_IDLE;
		p_task_system_dta->state = state;

		event.id = EV_SYS_IDLE,
		event.data = NULL;
		p_task_system_dta->event = event;

		p_task_system_dta->period_actuator_tx = SYSTEM_DEFAULT_PERIOD;
		p_task_system_dta->temperatura 		  = 0;
		p_task_system_dta->humedad 			  = 0;
		p_task_system_dta->gas     			  = 0;
		p_task_system_dta->co2 				  = 0;
		p_task_system_dta->variable_control   = &(p_task_system_dta->SYSTEM_DEFAULT_CONTROL_VAR);
		p_task_system_dta->umbral   		  = SYSTEM_DEFAULT_UMBRAL;
		p_task_system_dta->umbral_superado 	  = false;
		p_task_system_dta->ble_connected 	  = false;


		b_event = false;
		p_task_system_dta->flag = b_event;

		LOGGER_INFO(" ");
		LOGGER_INFO("   %s = %lu   %s = %lu   %s = %s",
					GET_NAME(state), (uint32_t)state,
					GET_NAME(event), (uint32_t)event.id,
					GET_NAME(b_event), (b_event ? "true" : "false"));
	}

	task_system_set_mode(NORMAL);
}

void task_system_update(void *parameters)
{
	/* Run Task Statechart */
	switch (g_task_system_mode)
	{
		case NORMAL:

			task_system_normal_statechart();

			break;

		case SETUP:

			task_system_setup_statechart();

			break;

		case FALLA:

			task_system_falla_statechart();

			break;

		default:

			task_system_set_mode(NORMAL);

			break;
		}
}

static void handle_event( task_system_dta_t *dta )
{
	switch(dta->event.id) {
	case EV_SYS_TEMP_HUM_INFO:
		SHT30_data_t* data = (SHT30_data_t*)(dta->event.data);
		dta->temperatura = data->temperatura;
		dta->humedad = data->humedad_relativa;
		break;
	case EV_SYS_CO2_INFO:
		dta->co2 = *((float*)dta->event.data);
		break;
	case EV_SYS_GAS_INFO:
		dta->gas = *((float*)dta->event.data);
		break;
	case EV_SYS_BLUETOOTH_CONNECT:
		dta->ble_connected = true;
		put_event_task_hm10(EV_ACT_HM10_CONNECTION_START, ID_ACT_HM10, NULL);
		break;
	case EV_SYS_BLUETOOTH_DISCONNECT:
		dta->ble_connected = false;
		put_event_task_hm10(EV_ACT_HM10_CONNECTION_END, ID_ACT_HM10, NULL);
		break;
	case EV_SYS_BLUETOOTH_RX:
		/* TODO: parse, send to config mode */
		break;
	case EV_SYS_SENSOR_ERROR:
		/* goes to default */
	default:
		dta->state = ST_SYS_IDLE;
		put_event_task_actuator_led(EV_LED_OFF, ID_LED_VERDE);
		task_system_set_mode(FALLA);
		break;
	}
}

void task_system_normal_statechart(void)
{
	task_system_dta_t *p_task_system_dta;

	/* Update Task System Data Pointer */
	p_task_system_dta = &task_system_dta_list[NORMAL];

	if (true == any_event_task_system())
	{
		p_task_system_dta->flag = true;
		p_task_system_dta->event = get_event_task_system();
	}

	switch (p_task_system_dta->state)
	{
		case ST_SYS_IDLE:
			p_task_system_dta->state = ST_SYS_SENSING;
			p_task_system_dta->tick = p_task_system_dta->period_actuator_tx;
			put_event_task_actuator_led(EV_LED_ON, ID_LED_VERDE);
			break;

		case ST_SYS_SENSING:
			if ( true == p_task_system_dta->flag )
			{
				p_task_system_dta->flag = false;
				handle_event(p_task_system_dta);
			}

			if ( p_task_system_dta->tick-- == 0 )
			{
				p_task_system_dta->tick = p_task_system_dta->period_actuator_tx;

				if ( p_task_system_dta->ble_connected )
				{

					prepare_buffer( &(p_task_system_dta->tx_buf[0]), sizeof(p_task_system_dta->tx_buf),
									p_task_system_dta->temperatura,
									p_task_system_dta->humedad,
									p_task_system_dta->co2,
									p_task_system_dta->gas);

					put_event_task_hm10(EV_ACT_HM10_SEND_DATA, ID_ACT_HM10, &(p_task_system_dta->tx_buf[0]));
				}

			}

			if ( *(p_task_system_dta->variable_control) >= p_task_system_dta->umbral && !p_task_system_dta->umbral_superado) {
				put_event_task_actuator_led(EV_LED_ON, ID_LED_ROJO);
				put_event_task_actuator_led(EV_LED_ON, ID_BUZZER);
				p_task_system_dta->umbral_superado = true;
			}
			if ( p_task_system_dta->umbral_superado && *(p_task_system_dta->variable_control) < p_task_system_dta->umbral ) {
				p_task_system_dta->umbral_superado = false;
				put_event_task_actuator_led(EV_LED_OFF, ID_LED_ROJO);
				put_event_task_actuator_led(EV_LED_OFF, ID_BUZZER);
			}


			break;
		default:
			p_task_system_dta->state = ST_SYS_IDLE;
			p_task_system_dta->event.id = EV_SYS_IDLE;

			break;
	}
}


void task_system_falla_statechart(void)
{
	task_system_dta_t *p_task_system_dta;

	/* Update Task System Data Pointer */
	p_task_system_dta = &task_system_dta_list[FALLA];

	if (true == any_event_task_system())
	{
		p_task_system_dta->flag = true;
		p_task_system_dta->event = get_event_task_system();
	}

	switch (p_task_system_dta->state)
	{
		case ST_SYS_IDLE:
			memcpy(&(p_task_system_dta->tx_buf[0]), error_string, sizeof(error_string));
			put_event_task_hm10(EV_ACT_HM10_SEND_DATA, ID_ACT_HM10, &(p_task_system_dta->tx_buf[0]));
			put_event_task_actuator_led(EV_LED_ON, ID_LED_AMARILLO);
			p_task_system_dta->state = ST_SYS_ERROR_WAIT_RX;
			break;

		case ST_SYS_ERROR_WAIT_RX:
			if ( p_task_system_dta->flag == true ) {
				p_task_system_dta->flag = false;

				if ( p_task_system_dta->event.id == EV_SYS_BLUETOOTH_RX) {
					// TODO PARSE the command to see if it is a reset
					put_event_task_actuator_led(EV_LED_OFF, ID_LED_AMARILLO);
					task_system_set_mode(NORMAL);
				}
			}
			break;

		default:

			p_task_system_dta->tick  = DEL_SYS_MIN;
			p_task_system_dta->state = ST_SYS_IDLE;
			p_task_system_dta->event.id = EV_SYS_IDLE;
			p_task_system_dta->flag = false;

			break;
	}
}


void task_system_setup_statechart(void)
{
	task_system_dta_t *p_task_system_dta;

	/* Update Task System Data Pointer */
	p_task_system_dta = &task_system_dta_list[SETUP];

	if (true == any_event_task_system())
	{
		p_task_system_dta->flag = true;
		p_task_system_dta->event = get_event_task_system();
	}

	switch (p_task_system_dta->state)
	{
		case ST_SYS_IDLE:
			break;
		default:

			p_task_system_dta->tick  = DEL_SYS_MIN;
			p_task_system_dta->state = ST_SYS_IDLE;
			p_task_system_dta->event.id = EV_SYS_IDLE;
			p_task_system_dta->flag = false;

			break;
	}
}

void task_system_set_mode(task_system_mode_t task_system_mode)
{
	g_task_system_mode = task_system_mode;
}

/********************** end of file ******************************************/
