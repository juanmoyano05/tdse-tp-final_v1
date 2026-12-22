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
#include <ctype.h>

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

static const char command_enter_setup[HM10_COMMAND_LEN_RX]  = "COM|SETU";
static const char command_reset[HM10_COMMAND_LEN_RX]        = "COM|RESE";
static const char command_setup_period[HM10_COMMAND_LEN_RX] = "COM|PERI";
static const char command_setup_var[HM10_COMMAND_LEN_RX]    = "COM|VARI";
static const char command_setup_umbral[HM10_COMMAND_LEN_RX] = "COM|UMBR";
static const char command_setup_exit[HM10_COMMAND_LEN_RX]   = "COM|EXIT";

/********************** external data declaration ****************************/
task_system_mode_t g_task_system_mode;
extern flash_storage_config_t g_flash_storage;
extern I2C_HandleTypeDef hi2c1;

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

	flash_user_load(&g_flash_storage);

	for (index = 0; SYSTEM_DTA_QTY > index; index++)
	{
		/* Update Task System Data Pointer */
		p_task_system_dta = &task_system_dta_list[index];

		/* Init & Print out: Task execution FSM */
		state = ST_SYS_IDLE;
		event.id = EV_SYS_IDLE; event.data = NULL;
		p_task_system_dta->event = event;
		p_task_system_dta->state = state;

		p_task_system_dta->temperatura 		  = 0;
		p_task_system_dta->humedad 			  = 0;
		p_task_system_dta->gas     			  = 0;
		p_task_system_dta->co2 				  = 0;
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
		/* COM:SETU */
		if (strncmp(dta->event.data, command_enter_setup, 8) == 0) {
			task_system_set_mode(SETUP);
		}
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
			p_task_system_dta->tick = g_flash_storage.period_actuator_tx;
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
				p_task_system_dta->tick = g_flash_storage.period_actuator_tx;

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

			if ( *(g_flash_storage.variable_control) >= g_flash_storage.umbral && !p_task_system_dta->umbral_superado) {
				put_event_task_actuator_led(EV_LED_ON, ID_LED_ROJO);
				put_event_task_actuator_led(EV_LED_ON, ID_BUZZER);
				p_task_system_dta->umbral_superado = true;
			}
			if ( p_task_system_dta->umbral_superado && *(g_flash_storage.variable_control) < g_flash_storage.umbral ) {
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

				if ( p_task_system_dta->event.id == EV_SYS_BLUETOOTH_CONNECT ) {
					p_task_system_dta->ble_connected = true;
					put_event_task_hm10(EV_ACT_HM10_CONNECTION_START, ID_ACT_HM10, NULL);
				}
				if ( p_task_system_dta->event.id == EV_SYS_BLUETOOTH_DISCONNECT ) {
					p_task_system_dta->ble_connected = false;
					put_event_task_hm10(EV_ACT_HM10_CONNECTION_END, ID_ACT_HM10, NULL);
				}

				if ( p_task_system_dta->event.id == EV_SYS_BLUETOOTH_RX) {
					if (strncmp(p_task_system_dta->event.data, command_reset, 8) == 0) {
						put_event_task_actuator_led(EV_LED_OFF, ID_LED_AMARILLO);
						task_system_set_mode(NORMAL);

						// resetea cola de eventos porque estaria llena de errores
						init_event_task_system();
						// resetea i2c
						HAL_I2C_DeInit(&hi2c1);
						HAL_I2C_Init(&hi2c1);

						// alternativemente, TODO: decidir si quedarme con esto o con lo anterior
						//NVIC_SystemReset();

						p_task_system_dta->state = ST_SYS_IDLE;
					}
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

uint32_t mi_atoi_8(const char *str) {
    uint32_t resultado = 0;
    for (int i = 0; i < 8; i++) {
        if (!isdigit((unsigned char)str[i])) {
            return UINT32_MAX;
        }
        resultado = resultado * 10u + (uint32_t)(str[i] - '0');
    }

    return resultado; // Guaranteed between 0 and 99999999
}

/**
 * Convierte un string de exactamente 8 caracteres con formato "XXXXXX.X"
 * ("000000.0" a "999999.9") a double.
 * Devuelve -1.0 si el formato no es válido.
 */
double mi_atof_1dec(const char *str) {
    // Validar que los primeros 6 caracteres sean dígitos
    long parte_entera = 0;
    for (int i = 0; i < 6; i++) {
        if (!isdigit((unsigned char)str[i])) {
            return -1.0;
        }
        parte_entera = parte_entera * 10 + (str[i] - '0');
    }

    // Validar el punto decimal en la posición 6
    if (str[6] != '.') {
        return -1.0;
    }

    // Validar el último carácter (decimal) en la posición 7
    if (!isdigit((unsigned char)str[7])) {
        return -1.0;
    }
    int parte_decimal = str[7] - '0';

    return parte_entera + (parte_decimal / 10.0); // Garantizado entre 0.0 y 999999.9
}


void parse_bluetooth_setup_event( const char *rx )
{
	if ( strncmp(rx, command_setup_period, 8) == 0) {
		g_flash_storage.period_actuator_tx = mi_atoi_8(rx+8);
	} else if ( strncmp(rx, command_setup_var, 8) == 0) {
		const char *ptr = rx+8;

		if ( strncmp(ptr, "gas", 3) == 0) {
			g_flash_storage.variable_control = &(task_system_dta_list[NORMAL].gas);
		} else if ( strncmp(ptr, "co2", 3) == 0) {
			g_flash_storage.variable_control = &(task_system_dta_list[NORMAL].co2);
		} else if ( strncmp(ptr, "tem", 3) == 0) {
			g_flash_storage.variable_control = &(task_system_dta_list[NORMAL].temperatura);
		} else if ( strncmp(ptr, "hum", 3) == 0) {
			g_flash_storage.variable_control = &(task_system_dta_list[NORMAL].humedad);
		} else {
			LOGGER_LOG("error rx bluetooth parse setup var\n");
		}
	} else if ( strncmp(rx, command_setup_umbral, 8) == 0 ) {
		g_flash_storage.umbral = mi_atof_1dec(rx+8);
	} else if (strncmp(rx, command_setup_exit, 8) == 0 ){
		task_system_set_mode(NORMAL);
		flash_user_save(&g_flash_storage);
	} else {
		LOGGER_LOG("error parse bluetooth rx\n");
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
			p_task_system_dta->state = ST_SYS_SETUP_WAIT_RX;
			break;

		case ST_SYS_SETUP_WAIT_RX:
			if ( p_task_system_dta->flag == true ) {
				p_task_system_dta->flag = false;

				if ( p_task_system_dta->event.id == EV_SYS_BLUETOOTH_CONNECT ) {
					p_task_system_dta->ble_connected = true;
					put_event_task_hm10(EV_ACT_HM10_CONNECTION_START, ID_ACT_HM10, NULL);
				}
				if ( p_task_system_dta->event.id == EV_SYS_BLUETOOTH_DISCONNECT ) {
					p_task_system_dta->ble_connected = false;
					put_event_task_hm10(EV_ACT_HM10_CONNECTION_END, ID_ACT_HM10, NULL);
				}

				if ( p_task_system_dta->event.id == EV_SYS_BLUETOOTH_RX ) {
					parse_bluetooth_setup_event( p_task_system_dta->event.data );
				}
			}

		default:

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
