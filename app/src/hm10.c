#include "main.h"
#include "hm10.h"
#include <string.h>

/* macros */

/* external variables */

/* internal variables */

/* internal functions */

/* interface */
void HM10_Init(HM10_handle_t *handle, UART_HandleTypeDef *huart, GPIO_TypeDef *cs_port, uint16_t cs_pin, GPIO_PinState cs_signal_active)
{
	handle->error = false;
	handle->huart = huart;
	handle->receive_complete = false;
	handle->transmit_complete = false;
	handle->cs_gpio_port = cs_port;
	handle->cs_pin = cs_pin;
	handle->rx_bytes_received = 0;
	handle->cs_signal_active = cs_signal_active;
}

HM10_response_t HM10_SendData(HM10_handle_t *handle, char *tx_buf)
{
	handle->transmit_complete = false;
	handle->error             = false;

	memcpy( handle->tx_buf, tx_buf, HM10_BUFFER_LEN_TX);
	if ( HAL_UART_Transmit_IT( handle->huart, (uint8_t*)(&(handle->tx_buf[0])), HM10_BUFFER_LEN_TX) != HAL_OK ) {
		return HM10_ERROR;
	}
	return HM10_OK;
}

HM10_response_t HM10_Start_Receive(HM10_handle_t *handle) {
	if ( handle->rx_bytes_received != 0 ) {
		return HM10_ERROR;
	}
	handle->rx_bytes_received = 0;
	if ( HAL_UART_Receive_IT( handle->huart, &(handle->rx_buf[0]), 1 ) != HAL_OK) {
		return HM10_ERROR;
	}
	return HM10_OK;
}

void HM10_Abort(HM10_handle_t *handle) {
	HAL_UART_Abort_IT(handle->huart);
}

/* Callbacks */
void HM10_TxCpltCallback(UART_HandleTypeDef *huart, HM10_handle_t *handle) {
	if ( huart == handle->huart) {
		handle->transmit_complete = true;
	}
}

static const uint8_t HM10_RX_HEADER[4] = { 'C', 'O', 'M', '|' };

void HM10_RxCpltCallback(UART_HandleTypeDef *huart, HM10_handle_t *handle) {
    if (huart == handle->huart) {
        uint8_t idx = handle->rx_bytes_received;
        uint8_t b   = handle->rx_buf[idx];

        if (idx < 4u) {
            if (b == HM10_RX_HEADER[idx]) {
                handle->rx_bytes_received = idx + 1u;
            } else if (b == HM10_RX_HEADER[0]) {
                /* Si llegÃ³ una 'C' suelta justo antes de "COM|" */
                handle->rx_buf[0] = b;
                handle->rx_bytes_received = 1u;
            } else {
                /* Descarta 0x00, espacios, \r, \n o basura del HM-10 */
                handle->rx_bytes_received = 0u;
            }
            HAL_UART_Receive_IT(handle->huart, &(handle->rx_buf[handle->rx_bytes_received]), 1);
            return;
        }

        handle->rx_bytes_received = idx + 1u;
        if (handle->rx_bytes_received >= HM10_COMMAND_LEN_RX) {
            handle->rx_bytes_received = 0u;
            handle->receive_complete = true;
        } else {
            HAL_UART_Receive_IT(handle->huart, &(handle->rx_buf[handle->rx_bytes_received]), 1);
        }
    }
}


void HM10_ErrorCallback(UART_HandleTypeDef *huart, HM10_handle_t *handle) {
	if ( huart == handle->huart ) {
		handle->error = true;
	}
}
