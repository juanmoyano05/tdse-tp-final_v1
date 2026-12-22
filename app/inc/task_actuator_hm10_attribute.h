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

#ifndef TASK_ACTUATOR_HM10_ATTRIBUTE_H_
#define TASK_ACTUATOR_HM10_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include "hm10.h"

/********************** macros ***********************************************/
#define HM10_USART_TIMEOUT 2000
#define HM10_RETRY_MAX 3

/********************** typedef **********************************************/
/* Events to excite Task Actuator */
typedef enum task_actuator_hm10_ev { EV_ACT_HM10_IDLE,
									 EV_ACT_HM10_SEND_DATA,
									 EV_ACT_HM10_CONNECTION_START,
									 EV_ACT_HM10_CONNECTION_END} task_actuator_hm10_ev_t;

/* States of Task Actuator */
typedef enum task_actuator_hm10_st {ST_ACT_HM10_IDLE,
							   	    ST_ACT_HM10_WAITING,
									ST_ACT_HM10_TRANSMITTING,
									ST_ACT_HM10_WAITING_CONNECTION } task_actuator_hm10_st_t;

/* Identifier of Task Actuator */
typedef enum task_actuator_hm10_id { ID_ACT_HM10 } task_actuator_hm10_id_t;

typedef struct
{
	task_actuator_hm10_id_t	identifier;
	HM10_handle_t*		handle;
} task_actuator_hm10_cfg_t;

typedef struct
{
	uint32_t				tick;
	task_actuator_hm10_st_t	state;
	task_actuator_hm10_ev_t	event;
	char 					*data_tx;
	uint8_t					error_retry_count;
	bool					flag;
} task_actuator_hm10_dta_t;

/********************** external data declaration ****************************/
extern task_actuator_hm10_dta_t task_actuator_hm10_dta_list[];

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_ACTUATOR_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
