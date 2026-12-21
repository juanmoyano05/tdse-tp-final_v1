#ifndef INC_MQ_H_
#define INC_MQ_H_

#include "main.h"
#include <stdbool.h>

#define MQ_DISCONNECT_THRESHOLD 25 /* ~0.02V on 12-bit ADC (3.3V ref) */
#define MQ_SHORT_THRESHOLD    4070 /* ~3.28V (shorted to 5V/3.3V rail) */
#define MQ_INVALID_VAL UINT32_MAX

/* Constantes para los MQs:
 * Rs: (5V - Vout)/Vout*Rl  -- Resistencia en aire limpio (Rl = 20k)
 * Ro: Rs/cte 		        -- Resistencia en aire limpio (ajustado)
 *
 * Para MQ4:   Ro=Rs/4.4  Rs ~= 666.4k | Ro ~= 151.4k
 * Para MQ135: Ro=Rs/3.6  Rs ~= 404.1k | Ro ~= 112.2k
 *
 * Con correccion de temperatura (31 *C 66% humedad)
 * CF_MQ4 (factor de correccion) = -0.00018T^2 - 0.0046T + 1.158 - 0.0014(H - 65)
 * CF_MQ4 = 0.84102
 *
 * CF_MQ135 (factor de correcion) = 0.00035T^2 - 0.02718T + 1.39538 - 0.0018(H - 33)
 * CF_MQ135 = 0.82975
 *
 * Aplicando las correcciones (Ro/CF)
 * MQ4: Ro ~= 180.1k
 * MQ135: Ro ~= 135.3k
 */
#define MQ4_RO 180
#define MQ135_RO 135

// structs
typedef enum {
	MQ_OK, MQ_ERROR
} MQ_response_t;

typedef struct {
	ADC_HandleTypeDef  *hadc;
	volatile uint32_t   adc_val;
	volatile bool 		b_adc_done;
	volatile bool 		b_adc_error;
} MQ_handle_t;

// Interface por interrupciones
void 		  MQ_Init(MQ_handle_t *handle, ADC_HandleTypeDef *hadc);
MQ_response_t MQ_StartMeasurement(MQ_handle_t *handle);
MQ_response_t MQ_GetData(MQ_handle_t *handle, float *out_data);
void 		  MQ_Abort(MQ_handle_t *handle);
float 		  MQ_CorrectData_MQ4(float data);
float   	  MQ_CorrectData_MQ135(float data);


// Callbacks para llamar desde las interrupciones de HAL
void MQ_ConvCpltCallback(MQ_handle_t *handle);
void MQ_ErrorCallback(MQ_handle_t *handle);

#endif
