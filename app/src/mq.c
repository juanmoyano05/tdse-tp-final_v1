#include "mq.h"
#include "sht30.h"
#include "logger.h"
#include <stdint.h>
#include <math.h>

extern SHT30_handle_t hSHT30;

void MQ_Init(MQ_handle_t *handle, ADC_HandleTypeDef *hadc)
{
	handle->b_adc_done = false;
	handle->b_adc_error = false;
	handle->adc_val = MQ_INVALID_VAL;
	handle->hadc = hadc;

	HAL_ADCEx_Calibration_Start(hadc);
}

MQ_response_t MQ_StartMeasurement(MQ_handle_t *handle)
{
	handle->b_adc_done  = false;
	handle->b_adc_error = false;
	handle->adc_val     = MQ_INVALID_VAL;

	if ( HAL_ADC_Start_IT(handle->hadc) == HAL_OK ) {
		return MQ_OK;
	}
	return MQ_ERROR;
}

MQ_response_t MQ_GetData(MQ_handle_t *handle, float *out_data)
{
	*out_data = (float)handle->adc_val;
	if (handle->adc_val < MQ_DISCONNECT_THRESHOLD) {
		return MQ_ERROR; // disconnected 5V from MQ
	} else if ( handle->adc_val > MQ_SHORT_THRESHOLD ){
		return MQ_ERROR; // corto a 5V
	} else {
		return MQ_OK;
	}
}

float MQ_CorrectData_MQ4(float data) {
	const float T  = hSHT30.valor.temperatura;
	const float H  = hSHT30.valor.humedad_relativa;
	const float cf = -0.00018*T*T- 0.0046*T + 1.158 - 0.0014*(H - 65);

	const float Vo = (data/4095)*3.3*1.5;
	float Rs = ((5-Vo)/Vo)*20;
	if (cf != 0 ) {
		Rs = Rs/cf;
	}
	const float arg = (log10(Rs/MQ4_RO)-1.31)/-0.36;
	float ret = pow(10,arg);

	// MQ4 cannot read reliably below 200 ppm,
	// so clamp to 0 when we detect something
	// less than 200
	if (ret < 200.0f ) {
		ret = 0;
	}

	return ret;
}

float MQ_CorrectData_MQ135(float data) {
	const float T  = hSHT30.valor.temperatura;
	const float H  = hSHT30.valor.humedad_relativa;
	const float cf = 0.00035*T*T - 0.02718*T + 1.39538 - 0.0018*(H - 33);

	const float Vo = (data/4095)*3.3*1.5;
	float Rs = (4.8-Vo)/Vo*20;
	if (cf != 0 ) {
		Rs = Rs/cf;
	}
	const float arg = (log10f(Rs/MQ135_RO) - 1.92f) / -0.42f;

	return pow(10,arg);
}


void MQ_Abort(MQ_handle_t *handle)
{
	HAL_ADC_Stop_IT(handle->hadc);
}

void MQ_ConvCpltCallback(MQ_handle_t *handle) {
	handle->b_adc_done = true;
	handle->adc_val = HAL_ADC_GetValue(handle->hadc);
}

void MQ_ErrorCallback(MQ_handle_t *handle) {
	handle->b_adc_error = true;
}



