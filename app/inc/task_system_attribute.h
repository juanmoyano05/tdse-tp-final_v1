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

#ifndef TASK_SYSTEM_ATTRIBUTE_H_
#define TASK_SYSTEM_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include "hm10.h"
#include "sht30.h"
#include "mq.h"
#include "flash_storage.h"

/********************** macros ***********************************************/
#define SYSTEM_DEFAULT_PERIOD 2000
#define SYSTEM_DEFAULT_UMBRAL 5000
#define SYSTEM_DEFAULT_CONTROL_VAR gas
#define SYSTEM_TX_BUF_LEN HM10_BUFFER_LEN_TX

/********************** typedef **********************************************/
/* Modes to excite Task System */
typedef enum task_system_mode {NORMAL, SETUP, FALLA} task_system_mode_t;

#define SYSTEM_DTA_QTY	3
/* Events to excite Task System */
typedef enum task_system_ev_id {EV_SYS_IDLE,
							 EV_SYS_GAS_INFO,
							 EV_SYS_TEMP_HUM_INFO,
							 EV_SYS_CO2_INFO,
							 EV_SYS_SENSOR_ERROR,
							 EV_SYS_BLUETOOTH_CONNECT,
							 EV_SYS_BLUETOOTH_DISCONNECT,
							 EV_SYS_BLUETOOTH_RX
							 } task_system_ev_id_t;

typedef struct task_system_ev {
	task_system_ev_id_t id;
	void *data;
} task_system_ev_t;


/* State of Task System */
typedef enum task_system_st {ST_SYS_IDLE,
							 ST_SYS_SENSING,
							 ST_SYS_ERROR_WAIT_RX,
							 ST_SYS_SETUP_WAIT_RX
							} task_system_st_t;

typedef struct
{
	uint32_t			tick;
	task_system_st_t	state;
	task_system_ev_t	event;
	bool				flag;

	bool 				ble_connected;
	bool 				umbral_superado;

	float 				temperatura;
	float				humedad;
	float				gas;
	float	 			co2;

	flash_storage_config_t config;
	char 				   tx_buf[SYSTEM_TX_BUF_LEN];
} task_system_dta_t;

/********************** external data declaration ****************************/
extern task_system_dta_t task_system_dta_list[];

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
