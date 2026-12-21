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

#ifndef TASK_SENSOR_MQ_ATTRIBUTE_H_
#define TASK_SENSOR_MQ_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include "mq.h"

/********************** macros ***********************************************/
#define AVERAGE_COUNT 10
#define WAIT_HEAT 60*1000

/********************** typedef **********************************************/
/* Events to excite Task Sensor */
typedef enum task_sensor_mq_ev { EV_SENSOR_MQ_IDLE } task_sensor_mq_ev_t;

/* States of Task Sensor */
typedef enum task_sensor_mq_st {ST_SENSOR_MQ_IDLE,
								ST_SENSOR_MQ_WAIT_HEAT,
								ST_SENSOR_MQ_WAITING,
								ST_SENSOR_MQ_SENSING
	} task_sensor_mq_st_t;

/* Identifier of Task Sensor */
typedef enum task_sensor_mq_id {ID_SENSOR_MQ4,
							 ID_SENSOR_MQ135 } task_sensor_mq_id_t;


typedef struct
{
	task_sensor_mq_id_t	identifier;
	ADC_HandleTypeDef   *hadc;
	MQ_handle_t			*hmq;
	uint32_t			tick_max;
} task_sensor_mq_cfg_t;

typedef struct
{
	uint32_t			tick;
	task_sensor_mq_st_t	state;
	task_sensor_mq_ev_t	event;

	float				valor_leido;
	uint32_t			read_buf[AVERAGE_COUNT];
	uint8_t				read_idx;
} task_sensor_mq_dta_t;

/********************** external data declaration ****************************/
extern task_sensor_mq_dta_t task_sensor_dta_list[];

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SENSOR_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
