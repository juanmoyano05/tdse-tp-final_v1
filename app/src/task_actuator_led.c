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
#include "task_actuator_led_attribute.h"
#include "task_actuator_led_interface.h"

/********************** macros and definitions *******************************/
#define ACTUATOR_LED_CFG_QTY	(sizeof(task_actuator_led_cfg_list)/sizeof(task_actuator_led_cfg_t))
#define ACTUATOR_LED_DTA_QTY	ACTUATOR_LED_CFG_QTY

extern TIM_HandleTypeDef htim1;

/********************** internal data declaration ****************************/
const task_actuator_led_cfg_t task_actuator_led_cfg_list[] = {
   {ID_LED_VERDE,    LED_VERDE_GPIO_Port,    LED_VERDE_Pin,    NULL,   0 },
   {ID_LED_ROJO,     LED_ROJO_GPIO_Port,     LED_ROJO_Pin,     &htim1, TIM_CHANNEL_1 },
   {ID_LED_AMARILLO, LED_AMARILLO_GPIO_Port, LED_AMARILLO_Pin, NULL,   0 },
   {ID_BUZZER,       BUZZER_GPIO_Port,       BUZZER_Pin,       NULL,   0 }
};

/*
 * PWM timer settings:
 * f = f_TIM / ( (PSC +1)*(ARR+1) )
 *
 * f_TIM = 8 MHz
 * PSC = 800-1
 * ARR = 10000-1
 * Pulso = 5000 (50% duty cycle)
 *
 * f = 1 Hz, 50% duty cycle
 *
 */

task_actuator_led_dta_t task_actuator_led_dta_list[ACTUATOR_LED_DTA_QTY];

/********************** internal functions declaration ***********************/
void task_actuator_led_statechart(uint32_t index);

/********************** internal data definition *****************************/
const char *p_task_actuator_led 		= "Task Actuator LED (Actuator LED Statechart)";
const char *p_task_actuator_led_ 		= "Non-Blocking Code";
const char *p_task_actuator_led__ 		= "(Update by Time Code, period = 1mS)";

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
void task_actuator_led_init(void *parameters)
{
	uint32_t index;
	const task_actuator_led_cfg_t *p_task_actuator_cfg;
	task_actuator_led_dta_t *p_task_actuator_dta;
	task_actuator_led_st_t state;
	task_actuator_led_ev_t event;
	bool b_event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_actuator_led_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator_led), p_task_actuator_led);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator_led), p_task_actuator_led_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator_led), p_task_actuator_led__);

	for (index = 0; ACTUATOR_LED_DTA_QTY > index; index++)
	{
		/* Update Task Actuator Configuration & Data Pointer */
		p_task_actuator_cfg = &task_actuator_led_cfg_list[index];
		p_task_actuator_dta = &task_actuator_led_dta_list[index];

		/* Init & Print out: Index & Task execution FSM */
		state = ST_LED_IDLE;
		p_task_actuator_dta->state = state;

		event = EV_LED_IDLE;
		p_task_actuator_dta->event = event;

		b_event = false;
		p_task_actuator_dta->flag = b_event;

		LOGGER_INFO(" ");
		LOGGER_INFO("   %s = %lu   %s = %lu   %s = %lu   %s = %s",
					 GET_NAME(index), index,
					 GET_NAME(state), (uint32_t)state,
					 GET_NAME(event), (uint32_t)event,
					 GET_NAME(b_event), (b_event ? "true" : "false"));

		HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, GPIO_PIN_RESET);
	}
}

void task_actuator_led_update(void *parameters)
{
	uint32_t index;

	for (index = 0; ACTUATOR_LED_DTA_QTY > index; index++)
	{
		/* Run Task Statechart */
		task_actuator_led_statechart(index);
	}
}

void task_actuator_led_statechart(uint32_t index)
{
	const task_actuator_led_cfg_t *p_task_actuator_cfg;
	task_actuator_led_dta_t *p_task_actuator_dta;

	/* Update Task Actuator Configuration & Data Pointer */
	p_task_actuator_cfg = &task_actuator_led_cfg_list[index];
	p_task_actuator_dta = &task_actuator_led_dta_list[index];

	switch (p_task_actuator_dta->state)
	{
		case ST_LED_IDLE:
			p_task_actuator_dta->state = ST_LED_OFF;
			HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, GPIO_PIN_RESET);
			break;

		case ST_LED_OFF:
			if ( p_task_actuator_dta->flag == true )
			{
				if ( EV_LED_ON == p_task_actuator_dta->event ) {
					p_task_actuator_dta->flag = false;
					if ( p_task_actuator_cfg->hpwmtimer != NULL ) {
						HAL_TIM_PWM_Start(p_task_actuator_cfg->hpwmtimer, p_task_actuator_cfg->pwm_channel);
						p_task_actuator_dta->state = ST_LED_ON;
					} else {
						HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, GPIO_PIN_SET);
					}
					p_task_actuator_dta->state = ST_LED_ON;
				}

				if ( EV_LED_OFF == p_task_actuator_dta->event ) {
					p_task_actuator_dta->flag = false;
				}
			}
			break;

		case ST_LED_ON:
			if ( p_task_actuator_dta->flag == true )
			{
				if ( EV_LED_OFF == p_task_actuator_dta->event ) {
					p_task_actuator_dta->flag = false;
					if ( p_task_actuator_cfg->hpwmtimer != NULL ) {
						HAL_TIM_PWM_Stop(p_task_actuator_cfg->hpwmtimer, p_task_actuator_cfg->pwm_channel);
					} else {
						HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, GPIO_PIN_RESET);
					}
					p_task_actuator_dta->state = ST_LED_OFF;
				}

				if ( EV_LED_ON == p_task_actuator_dta->event ) {
					p_task_actuator_dta->flag = false;
				}
			}
			break;

		default:

			p_task_actuator_dta->state = ST_LED_IDLE;
			p_task_actuator_dta->event = EV_LED_IDLE;
			p_task_actuator_dta->flag = false;

			break;
	}
}

/********************** end of file ******************************************/
