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

/* Demo includes */
#include "logger.h"
#include "dwt.h"
#include "hm10.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "app_it.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_sensor_hm10_attribute.h"

/********************** macros and definitions *******************************/
#define SENSOR_HM10_CFG_QTY		(sizeof(task_sensor_hm10_cfg_list)/sizeof(task_sensor_hm10_cfg_t))
#define SENSOR_HM10_DTA_QTY		SENSOR_HM10_CFG_QTY


/********************** external data declaration ****************************/
HM10_handle_t g_hHM10;
extern UART_HandleTypeDef huart1;

/********************** internal data declaration ****************************/
const task_sensor_hm10_cfg_t task_sensor_hm10_cfg_list[] = {
		{ ID_SENSOR_HM10, &g_hHM10, D4_GPIO_Port, D4_Pin, GPIO_PIN_SET } // HM10
};

task_sensor_hm10_dta_t task_sensor_hm10_dta_list[SENSOR_HM10_DTA_QTY];

/********************** internal functions declaration ***********************/
void task_sensor_hm10_statechart(uint32_t index);

/********************** internal data definition *****************************/
const char *p_task_sensor_hm10 			= "Task Sensor HM10 (Sensor HM10 Statechart)";
const char *p_task_sensor_hm10_ 		= "Non-Blocking Code";
const char *p_task_sensor_hm10__ 		= "(Update by Time Code, period = 1mS)";


/********************** external functions definition ************************/
void task_sensor_hm10_init(void *parameters)
{
	uint32_t index;
	task_sensor_hm10_dta_t *p_task_sensor_hm10_dta;
	const task_sensor_hm10_cfg_t *p_task_sensor_hm10_cfg;
	task_sensor_hm10_st_t state;
	task_sensor_hm10_ev_t event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_sensor_hm10_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_sensor_hm10), p_task_sensor_hm10);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_sensor_hm10), p_task_sensor_hm10_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_sensor_hm10), p_task_sensor_hm10__);

	for (index = 0; SENSOR_HM10_DTA_QTY > index; index++)
	{
		/* Update Task Sensor Data Pointer */
		p_task_sensor_hm10_dta = &task_sensor_hm10_dta_list[index];
		p_task_sensor_hm10_cfg = &task_sensor_hm10_cfg_list[index];

		/* Init & Print out: Index & Task execution FSM */
		state = ST_SENSOR_HM10_IDLE;
		event = EV_SENSOR_HM10_IDLE;

		p_task_sensor_hm10_dta->state = state;
		p_task_sensor_hm10_dta->event = event;
		p_task_sensor_hm10_dta->tick  = HM10_SENSOR_STATE_PIN_WAIT_CONNECT;

		HM10_Init( &g_hHM10, &huart1, p_task_sensor_hm10_cfg->cs_gpio_port, p_task_sensor_hm10_cfg->cs_pin, p_task_sensor_hm10_cfg->cs_signal_active);

		LOGGER_INFO(" ");
		LOGGER_INFO("   %s = %lu   %s = %lu   %s = %lu",
				    GET_NAME(index), index,
					GET_NAME(state), (uint32_t)state,
					GET_NAME(event), (uint32_t)event);

	}
}

void task_sensor_hm10_update(void *parameters)
{
	uint32_t index;

	for (index = 0; SENSOR_HM10_DTA_QTY > index; index++)
	{
		/* Run Task Statechart */
		task_sensor_hm10_statechart(index);
	}
}

void task_sensor_hm10_statechart(uint32_t index)
{
	const task_sensor_hm10_cfg_t *p_task_sensor_hm10_cfg;
	task_sensor_hm10_dta_t *p_task_sensor_hm10_dta;

	/* Update Task Sensor Configuration & Data Pointer */
	p_task_sensor_hm10_cfg = &task_sensor_hm10_cfg_list[index];
	p_task_sensor_hm10_dta = &task_sensor_hm10_dta_list[index];

	if (p_task_sensor_hm10_cfg->cs_signal_active
			== HAL_GPIO_ReadPin(p_task_sensor_hm10_cfg->cs_gpio_port, p_task_sensor_hm10_cfg->cs_pin) )
	{
		p_task_sensor_hm10_dta->event =	EV_SENSOR_HM10_STATE_ACTIVE;
	}
	else {
		p_task_sensor_hm10_dta->event =	EV_SENSOR_HM10_STATE_INACTIVE;
	}

	switch (p_task_sensor_hm10_dta->state)
	{
		case ST_SENSOR_HM10_IDLE:
			p_task_sensor_hm10_dta->state = ST_SENSOR_HM10_WAITING_CONNECTION;
			break;

		case ST_SENSOR_HM10_WAITING_CONNECTION:
			if (p_task_sensor_hm10_dta->event == EV_SENSOR_HM10_STATE_ACTIVE ) {
				p_task_sensor_hm10_dta->state = ST_SENSOR_HM10_VERIFY_CONNECTION;
				p_task_sensor_hm10_dta->tick = HM10_SENSOR_STATE_PIN_WAIT_CONNECT;
			}
			break;

		case ST_SENSOR_HM10_VERIFY_CONNECTION:

			if ( p_task_sensor_hm10_dta->tick-- == 0 ) {
				if (p_task_sensor_hm10_dta->event == EV_SENSOR_HM10_STATE_INACTIVE ) { // is disconnected
					p_task_sensor_hm10_dta->state = ST_SENSOR_HM10_WAITING_CONNECTION;
				} else if (p_task_sensor_hm10_dta->event == EV_SENSOR_HM10_STATE_ACTIVE) { // verified connected
					p_task_sensor_hm10_dta->state = ST_SENSOR_HM10_WAITING_DATA;
					HM10_Start_Receive(p_task_sensor_hm10_cfg->handle);
					put_event_task_system(EV_SYS_BLUETOOTH_CONNECT, NULL);
				}
			}
			break;
		case ST_SENSOR_HM10_VERIFY_DISCONNECT:

			if ( p_task_sensor_hm10_dta->tick-- == 0 ) {
				if (p_task_sensor_hm10_dta->event == EV_SENSOR_HM10_STATE_INACTIVE ) {
					p_task_sensor_hm10_dta->state = ST_SENSOR_HM10_WAITING_CONNECTION;
					put_event_task_system(EV_SYS_BLUETOOTH_DISCONNECT, NULL);
				} else if (p_task_sensor_hm10_dta->event == EV_SENSOR_HM10_STATE_ACTIVE) { // not disconnected
					p_task_sensor_hm10_dta->state = ST_SENSOR_HM10_WAITING_DATA;
				}
			}
			break;

		case ST_SENSOR_HM10_WAITING_DATA:
			// checks connection
			if (p_task_sensor_hm10_dta->event == EV_SENSOR_HM10_STATE_INACTIVE) {
				p_task_sensor_hm10_dta->state = ST_SENSOR_HM10_VERIFY_DISCONNECT;
				p_task_sensor_hm10_dta->tick  = HM10_SENSOR_STATE_PIN_WAIT_DISCCONECT;
			}

			if ( p_task_sensor_hm10_cfg->handle->receive_complete ) {
				LOGGER_LOG("Received some data from HM10 (from sensor)");
				put_event_task_system(EV_SYS_BLUETOOTH_RX, &(p_task_sensor_hm10_cfg->handle->rx_buf[0]) );
				p_task_sensor_hm10_cfg->handle->receive_complete = false;
				HM10_Start_Receive(p_task_sensor_hm10_cfg->handle);
			}
			break;

		default:
			p_task_sensor_hm10_dta->state = ST_SENSOR_HM10_IDLE;
			p_task_sensor_hm10_dta->event = EV_SENSOR_HM10_IDLE;

		break;
	}
}

/********************** end of file ******************************************/
