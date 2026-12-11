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
#include "task_actuator_hm10_attribute.h"
#include "task_actuator_hm10_interface.h"
#include "task_system_interface.h"

/********************** macros and definitions *******************************/
#define ACTUATOR_HM10_CFG_QTY	(sizeof(task_actuator_hm10_cfg_list)/sizeof(task_actuator_hm10_cfg_t))
#define ACTUATOR_HM10_DTA_QTY	ACTUATOR_HM10_CFG_QTY

/********************** external data declaration ****************************/
extern HM10_handle_t g_hHM10;

/********************** internal data declaration ****************************/
const task_actuator_hm10_cfg_t task_actuator_hm10_cfg_list[] = {
	{ ID_ACT_HM10, &g_hHM10 }
};

task_actuator_hm10_dta_t task_actuator_hm10_dta_list[ACTUATOR_HM10_DTA_QTY];

/********************** internal functions declaration ***********************/
void task_actuator_hm10_statechart(uint32_t index);

/********************** internal data definition *****************************/
const char *p_task_actuator_hm10 		= "Task ACT HM10 (HM10 Statechart)";
const char *p_task_actuator_hm10_ 		= "Non-Blocking Code";
const char *p_task_actuator_hm10__ 		= "(Update by Time Code, period = 1mS)";


/********************** external functions definition ************************/
void task_actuator_hm10_init(void *parameters)
{
	uint32_t index;
	//const task_actuator_hm10_cfg_t *p_task_actuator_hm10_cfg;
	task_actuator_hm10_dta_t *p_task_actuator_hm10_dta;
	task_actuator_hm10_st_t state;
	task_actuator_hm10_ev_t event;
	bool b_event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_actuator_hm10_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator_hm10), p_task_actuator_hm10);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator_hm10), p_task_actuator_hm10_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator_hm10), p_task_actuator_hm10__);

	for (index = 0; ACTUATOR_HM10_DTA_QTY > index; index++)
	{
		/* Update Task Actuator Configuration & Data Pointer */
		//p_task_actuator_hm10_cfg = &task_actuator_hm10_cfg_list[index];
		p_task_actuator_hm10_dta = &task_actuator_hm10_dta_list[index];

		/* Init & Print out: Index & Task execution FSM */
		state = ST_ACT_HM10_IDLE;
		p_task_actuator_hm10_dta->state = state;

		event = EV_ACT_HM10_IDLE;
		p_task_actuator_hm10_dta->event = event;

		b_event = false;
		p_task_actuator_hm10_dta->flag = b_event;

		p_task_actuator_hm10_dta->tick = HM10_USART_TIMEOUT;
		p_task_actuator_hm10_dta->data_tx = NULL;

		p_task_actuator_hm10_dta->error_retry_count = 0;

		// inicializado en el sensor_hm10
		//HM10_Init(p_task_actuator_hm10_cfg->handle)

		LOGGER_INFO(" ");
		LOGGER_INFO("   %s = %lu   %s = %lu   %s = %lu   %s = %s",
					 GET_NAME(index), index,
					 GET_NAME(state), (uint32_t)state,
					 GET_NAME(event), (uint32_t)event,
					 GET_NAME(b_event), (b_event ? "true" : "false"));
	}
}

void task_actuator_hm10_update(void *parameters)
{
	uint32_t index;

	for (index = 0; ACTUATOR_HM10_DTA_QTY > index; index++)
	{
		/* Run Task Statechart */
		task_actuator_hm10_statechart(index);
	}
}

void task_actuator_hm10_statechart(uint32_t index)
{
	const task_actuator_hm10_cfg_t *p_task_actuator_hm10_cfg;
	task_actuator_hm10_dta_t *p_task_actuator_hm10_dta;

	/* Update Task Actuator Configuration & Data Pointer */
	p_task_actuator_hm10_cfg = &task_actuator_hm10_cfg_list[index];
	p_task_actuator_hm10_dta = &task_actuator_hm10_dta_list[index];

	switch (p_task_actuator_hm10_dta->state)
	{
		case ST_ACT_HM10_IDLE:
			p_task_actuator_hm10_dta->state = ST_ACT_HM10_WAITING_CONNECTION;
			p_task_actuator_hm10_dta->tick = HM10_USART_TIMEOUT;
			break;

		case ST_ACT_HM10_WAITING_CONNECTION:
			// wait for system connected event
			if ((true == p_task_actuator_hm10_dta->flag) && (EV_ACT_HM10_CONNECTION_START == p_task_actuator_hm10_dta->event))
			{
				p_task_actuator_hm10_dta->flag = false;
				p_task_actuator_hm10_dta->tick = HM10_USART_TIMEOUT;
				p_task_actuator_hm10_dta->state = ST_ACT_HM10_WAITING;
			}
			break;

		case ST_ACT_HM10_WAITING:
			// waits for event from system
			if ((true == p_task_actuator_hm10_dta->flag) && (EV_ACT_HM10_SEND_DATA == p_task_actuator_hm10_dta->event))
			{
				p_task_actuator_hm10_dta->flag = false;
				if ( HM10_SendData( p_task_actuator_hm10_cfg->handle, p_task_actuator_hm10_dta->data_tx ) == HM10_OK) {
					p_task_actuator_hm10_dta->tick = HM10_USART_TIMEOUT;
					p_task_actuator_hm10_dta->state = ST_ACT_HM10_TRANSMITTING;
				} else { // error
					put_event_task_system(EV_SYS_SENSOR_ERROR, NULL );
				}
				p_task_actuator_hm10_dta->state = ST_ACT_HM10_TRANSMITTING;
			} else if ((true == p_task_actuator_hm10_dta->flag) && (EV_ACT_HM10_CONNECTION_END == p_task_actuator_hm10_dta->event))
			{ // disconnect
				p_task_actuator_hm10_dta->flag = false;
				p_task_actuator_hm10_dta->state = ST_ACT_HM10_WAITING_CONNECTION;
			}
			break;

		case ST_ACT_HM10_TRANSMITTING:
			if ( p_task_actuator_hm10_cfg->handle->transmit_complete ) {
				p_task_actuator_hm10_cfg->handle->transmit_complete = false;
				p_task_actuator_hm10_dta->state = ST_ACT_HM10_WAITING;
				p_task_actuator_hm10_dta->error_retry_count = 0;
			} else if (p_task_actuator_hm10_cfg->handle->error ) { // error por IT
				p_task_actuator_hm10_cfg->handle->error = false;
				if ( p_task_actuator_hm10_dta->error_retry_count++ == HM10_RETRY_MAX ) {
					put_event_task_system(EV_SYS_SENSOR_ERROR, NULL );
				}// retry
				p_task_actuator_hm10_dta->tick = HM10_USART_TIMEOUT;
				p_task_actuator_hm10_dta->state = ST_ACT_HM10_WAITING;
			} else if ( --p_task_actuator_hm10_dta->tick == 0 ) { // timeout
				//HM10_Abort(p_task_actuator_hm10_cfg->handle);
				//if ( p_task_actuator_hm10_dta->error_retry_count++ == HM10_RETRY_MAX ) {
				//	put_event_task_system(EV_SYS_SENSOR_ERROR, NULL );
				//} // retry
				//p_task_actuator_hm10_dta->tick = HM10_USART_TIMEOUT;
				//p_task_actuator_hm10_dta->state = ST_ACT_HM10_WAITING;
			} else if ((true == p_task_actuator_hm10_dta->flag) && (EV_ACT_HM10_CONNECTION_END == p_task_actuator_hm10_dta->event))
			{ // disconnect
				p_task_actuator_hm10_dta->flag = false;
				HM10_Abort(p_task_actuator_hm10_cfg->handle);
				p_task_actuator_hm10_dta->state = ST_ACT_HM10_WAITING_CONNECTION;
			}

			break;

		default:

			p_task_actuator_hm10_dta->tick   = HM10_USART_TIMEOUT;
			p_task_actuator_hm10_dta->state  = ST_ACT_HM10_IDLE;
			p_task_actuator_hm10_dta->event  = EV_ACT_HM10_IDLE;
			p_task_actuator_hm10_dta->flag   = false;

			break;
	}
}

/********************** end of file ******************************************/
