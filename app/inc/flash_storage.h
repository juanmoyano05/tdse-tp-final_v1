#ifndef FLASH_STORAGE_H
#define FLASH_STORAGE_H

#include <stdint.h>
#include <string.h>
#include "main.h"

#define FLASH_USER_START_ADDR   0x0801FC00U // ultima pagina (128KB Flash)
#define FLASH_USER_MAGIC_NUMBER 0xA5A51234U

typedef struct {
    uint32_t magic;
	uint32_t period_actuator_tx;
    float   *variable_control;
    float    umbral;
} flash_storage_config_t;

extern flash_storage_config_t g_flash_storage;


HAL_StatusTypeDef flash_user_save( const flash_storage_config_t *data );
void flash_user_load( flash_storage_config_t *out );
void flash_user_load_default( flash_storage_config_t *out );


#endif
