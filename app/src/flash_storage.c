#include "flash_storage.h"
#include "task_system_attribute.h"

flash_storage_config_t g_flash_storage;

HAL_StatusTypeDef flash_user_save(const flash_storage_config_t *cfg)
{
    HAL_StatusTypeDef status;
    uint32_t pageError = 0;

    HAL_FLASH_Unlock();

    // Configurar y borrar la pagina
    FLASH_EraseInitTypeDef eraseInit = {0};
    eraseInit.TypeErase   = FLASH_TYPEERASE_PAGES;
    eraseInit.PageAddress = FLASH_USER_START_ADDR;
    eraseInit.NbPages     = 1;

    status = HAL_FLASHEx_Erase(&eraseInit, &pageError);
    if (status != HAL_OK) {
        HAL_FLASH_Lock();
        return status;
    }

    // Escribir la estructura palabra por palabra de 32 bits
    const uint32_t *data = (const uint32_t *)cfg;
    uint32_t numWords = (sizeof(flash_storage_config_t) + 3) / 4;

    for (uint32_t i = 0; i < numWords; i++) {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
        						   FLASH_USER_START_ADDR + (i * 4),
                                   data[i]);
        if (status != HAL_OK) {
            break;
        }
    }
    HAL_FLASH_Lock();
    return status;
}

void flash_user_load_default( flash_storage_config_t *out )
{
	out->magic = FLASH_USER_MAGIC_NUMBER;
	out->period_actuator_tx = SYSTEM_DEFAULT_PERIOD;
	out->umbral = SYSTEM_DEFAULT_UMBRAL;
	out->variable_control = &(task_system_dta_list[NORMAL].SYSTEM_DEFAULT_CONTROL_VAR);
	flash_user_save(out);
}

void flash_user_load(flash_storage_config_t *out)
{
    memcpy(out, (void *)FLASH_USER_START_ADDR, sizeof(flash_storage_config_t));

    if (out->magic != FLASH_USER_MAGIC_NUMBER) {
    	flash_user_load_default(out);
    }
}
