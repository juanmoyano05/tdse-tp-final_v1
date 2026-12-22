#ifndef INC_HM10_H_
#define INC_HM10_H_

#include "main.h"
#include <stdbool.h>

#define HM10_BUFFER_LEN_TX 64
#define HM10_BUFFER_LEN_RX 16
#define HM10_COMMAND_LEN_RX 16
#define HM10_STATE_PIN_PERIOD 2000

typedef enum {
	HM10_OK, HM10_ERROR
} HM10_response_t;

typedef struct {
	UART_HandleTypeDef  *huart;
	uint8_t 			rx_buf[HM10_BUFFER_LEN_RX];
	uint8_t 			tx_buf[HM10_BUFFER_LEN_TX];
	volatile bool 		transmit_complete;
	volatile bool 		receive_complete;
	volatile bool 		error;
	volatile uint8_t    rx_bytes_received;
	GPIO_TypeDef *		cs_gpio_port;
	uint16_t			cs_pin;
	GPIO_PinState		cs_signal_active;
} HM10_handle_t;

// Interface por interrupciones
void 			 HM10_Init(	HM10_handle_t 	    *handle,
							UART_HandleTypeDef  *huart,
							GPIO_TypeDef 		*cs_port,
							uint16_t 	         cs_pin,
							GPIO_PinState 		 cs_signal_active);
HM10_response_t  HM10_SendData(HM10_handle_t *handle, char *tx_buf);
HM10_response_t  HM10_Start_Receive(HM10_handle_t *handle);
void			 HM10_Abort(HM10_handle_t *handle);


// Callbacks para llamar desde las interrupciones de HAL
void HM10_TxCpltCallback(UART_HandleTypeDef *huart, HM10_handle_t *handle);
void HM10_RxCpltCallback(UART_HandleTypeDef *huart, HM10_handle_t *handle);
void HM10_ErrorCallback(UART_HandleTypeDef *huart, HM10_handle_t *handle);

#endif
