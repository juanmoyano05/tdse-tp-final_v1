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

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "app_it.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_sensor_mq_attribute.h"

/********************** macros and definitions *******************************/
#define SENSOR_MQ_CFG_QTY		(sizeof(task_sensor_mq_cfg_list)/sizeof(task_sensor_mq_cfg_t))
#define SENSOR_MQ_DTA_QTY		SENSOR_MQ_CFG_QTY

#define TICK_MAX 1000
#define RAFAGA_COUNT 10
#define SENSOR_MQ_NOISE_LVL 10

/********************** external data declaration ****************************/
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
MQ_handle_t hmq4;
MQ_handle_t hmq135;

/********************** internal data declaration ****************************/
const task_sensor_mq_cfg_t task_sensor_mq_cfg_list[] = {
		{ ID_SENSOR_MQ4,   &hadc1, &hmq4,   TICK_MAX }, // MQ 4 (A0)
		{ ID_SENSOR_MQ135, &hadc2, &hmq135, TICK_MAX }  // MQ 135 (A1)
};

task_sensor_mq_dta_t task_sensor_mq_dta_list[SENSOR_MQ_DTA_QTY];

/********************** internal functions declaration ***********************/
void task_sensor_mq_statechart(uint32_t index);

/********************** internal data definition *****************************/
const char *p_task_sensor_mq 		= "Task Sensor MQ (Sensor MQ Statechart)";
const char *p_task_sensor_mq_ 		= "Non-Blocking Code";
const char *p_task_sensor_mq__ 		= "(Update by Time Code, period = 1mS)";


/* private functions */
static float get_average( uint32_t *arr, uint32_t size ) {
	float acum = 0;
	for ( uint32_t i = 0; i < size; i++ ) {
		acum += arr[i];
	}
	return acum / size;
}


/********************** external functions definition ************************/
void task_sensor_mq_init(void *parameters)
{
	uint32_t index;
	task_sensor_mq_dta_t *p_task_sensor_mq_dta;
	const task_sensor_mq_cfg_t *p_task_sensor_mq_cfg;
	task_sensor_mq_st_t state;
	task_sensor_mq_ev_t event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_sensor_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_sensor), p_task_sensor_mq);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_sensor), p_task_sensor_mq_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_sensor), p_task_sensor_mq__);

	for (index = 0; SENSOR_MQ_DTA_QTY > index; index++)
	{
		/* Update Task Sensor Data Pointer */
		p_task_sensor_mq_dta = &task_sensor_mq_dta_list[index];
		p_task_sensor_mq_cfg = &task_sensor_mq_cfg_list[index];

		/* Init & Print out: Index & Task execution FSM */
		state = ST_SENSOR_MQ_IDLE;
		event = EV_SENSOR_MQ_IDLE;

		MQ_Init(p_task_sensor_mq_cfg->hmq, p_task_sensor_mq_cfg->hadc);

		p_task_sensor_mq_dta->state 	  = state;
		p_task_sensor_mq_dta->event 	  = event;
		p_task_sensor_mq_dta->valor_leido = MQ_INVALID_VAL;
		p_task_sensor_mq_dta->read_idx    = 0;
		p_task_sensor_mq_dta->tick        = 0;


		LOGGER_INFO(" ");
		LOGGER_INFO("   %s = %lu   %s = %lu   %s = %lu",
				    GET_NAME(index), index,
					GET_NAME(state), (uint32_t)state,
					GET_NAME(event), (uint32_t)event);

	}
}

void task_sensor_mq_update(void *parameters)
{
	uint32_t index;

	for (index = 0; SENSOR_MQ_DTA_QTY > index; index++)
	{
		/* Run Task Statechart */
		task_sensor_mq_statechart(index);
	}
}

void task_sensor_mq_statechart(uint32_t index)
{
	const task_sensor_mq_cfg_t *p_task_sensor_mq_cfg;
	task_sensor_mq_dta_t *p_task_sensor_mq_dta;

	/* Update Task Sensor Configuration & Data Pointer */
	p_task_sensor_mq_cfg = &task_sensor_mq_cfg_list[index];
	p_task_sensor_mq_dta = &task_sensor_mq_dta_list[index];

	switch (p_task_sensor_mq_dta->state)
	{
		case ST_SENSOR_MQ_IDLE:
			p_task_sensor_mq_dta->state = ST_SENSOR_MQ_WAIT_HEAT;
			p_task_sensor_mq_dta->tick  = WAIT_HEAT;
			break;

		case ST_SENSOR_MQ_WAIT_HEAT:
			/* waits WAIT_HEAT until sensor is heated up */
			if ( p_task_sensor_mq_dta->tick-- == 0 ) {
				p_task_sensor_mq_dta->state = ST_SENSOR_MQ_WAITING;
				p_task_sensor_mq_dta->tick  = p_task_sensor_mq_cfg->tick_max;
			}
			break;

		case ST_SENSOR_MQ_WAITING:

			p_task_sensor_mq_dta->tick--;
			if (p_task_sensor_mq_dta->tick == 0)
			{
				p_task_sensor_mq_dta->state = ST_SENSOR_MQ_SENSING;
				MQ_StartMeasurement(p_task_sensor_mq_cfg->hmq);
				p_task_sensor_mq_dta->read_idx = 0;
			}

			break;

		case ST_SENSOR_MQ_SENSING:
			if ( p_task_sensor_mq_cfg->hmq->b_adc_error ) {
				p_task_sensor_mq_cfg->hmq->b_adc_error = false;
				MQ_Abort(p_task_sensor_mq_cfg->hmq);
				put_event_task_system(EV_SYS_SENSOR_ERROR, NULL);
				p_task_sensor_mq_dta->state = ST_SENSOR_MQ_WAITING;
				p_task_sensor_mq_dta->tick  = p_task_sensor_mq_cfg->tick_max;
				break;
			}

			if ( p_task_sensor_mq_cfg->hmq->b_adc_done ) {
				float raw_value;
				p_task_sensor_mq_cfg->hmq->b_adc_done = false;

				if ( MQ_GetData(p_task_sensor_mq_cfg->hmq, &raw_value) == MQ_ERROR ) {
					put_event_task_system(EV_SYS_SENSOR_ERROR, NULL);
					p_task_sensor_mq_dta->state = ST_SENSOR_MQ_WAITING;
					p_task_sensor_mq_dta->tick  = p_task_sensor_mq_cfg->tick_max;
				} else {
					p_task_sensor_mq_dta->read_buf[p_task_sensor_mq_dta->read_idx] = (uint32_t)raw_value;

					if (++p_task_sensor_mq_dta->read_idx == AVERAGE_COUNT) {
						float avg_raw = get_average(p_task_sensor_mq_dta->read_buf, AVERAGE_COUNT);

						if ( p_task_sensor_mq_cfg->identifier == ID_SENSOR_MQ4 ) {
							p_task_sensor_mq_dta->valor_leido = MQ_CorrectData_MQ4(avg_raw);
						} else if ( p_task_sensor_mq_cfg->identifier == ID_SENSOR_MQ135 ) {
							p_task_sensor_mq_dta->valor_leido = MQ_CorrectData_MQ135(avg_raw);
						}

						task_system_ev_id_t ev = (p_task_sensor_mq_cfg->identifier == ID_SENSOR_MQ4) ? EV_SYS_GAS_INFO : EV_SYS_CO2_INFO;
						put_event_task_system(ev, &(p_task_sensor_mq_dta->valor_leido));

						p_task_sensor_mq_dta->state = ST_SENSOR_MQ_WAITING;
						p_task_sensor_mq_dta->tick  = p_task_sensor_mq_cfg->tick_max;
					} else {
						MQ_StartMeasurement(p_task_sensor_mq_cfg->hmq);
					}
				}
			}
			break;

		default:
			p_task_sensor_mq_dta->tick  = p_task_sensor_mq_cfg->tick_max;
			p_task_sensor_mq_dta->state = ST_SENSOR_MQ_IDLE;
			p_task_sensor_mq_dta->event = EV_SENSOR_MQ_IDLE;

		break;
	}
}

/********************** end of file ******************************************/
