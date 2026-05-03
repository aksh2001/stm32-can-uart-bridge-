/*
 * eeprom_update.c
 *
 *  Created on: Jan 31, 2022
 *      Author: Admin
 */

#include "main.h"
#include "wec_std_library.h"

#include "board_defines.h"
#include "eeprom_update.h"
#include "generic_can_tool_update.h"

static uint64_t eepromReadBuffer[32];

/*written by @BMS_SOC_Update, @runtimeParamterUpdate and read by @runtimeParamterUpdate, @userCommandProcess */
volatile Struct_EEPROM_Runtime_Parameter_Data EEPROM_RuntimeParameter;

static Struct_EEPROM_Runtime_Parameter_Metadata EEPROM_RuntimeParameterMetadata;

FLASH_EraseInitTypeDef flashEraseStruct =
{
		.Banks 		= FLASH_BANK_1,
		.NbPages 	= 1,
		.TypeErase 	= FLASH_TYPEERASE_PAGES
};
uint32_t PageError;

volatile uint8_t CAN_BaudrateSetting;

uint8_t CRC8(uint8_t *ptr, uint8_t len)
{
	uint8_t i;
	uint8_t crc = 0;
	while(len-- != 0)
	{
		for(i = 0x80; i != 0; i /= 2)
		{
			if((crc & 0x80) != 0)
			{
				crc *= 2;
				crc ^= 0x107;
			}
			else
				crc *= 2;

			if((*ptr & i)!= 0)
				crc ^= 0x107;
		}
		ptr++;
	}
	return(crc);
}

static void updateRuntimeParameterFrom_EEPROM(Struct_EEPROM_Runtime_Parameter_Data *EEPROM_RuntimeParameter)
{
    HAL_FLASH_Unlock();
    FLASH_WaitForLastOperation(HAL_MAX_DELAY);

    /*Read @Struct_EEPROM_Runtime_Parameter_Data structure data from Emulated EEPROM*/
	for(int counter = 0; counter <= (sizeof(Struct_EEPROM_Runtime_Parameter_Data) / EEEPROM_READ_SIZE); counter  ++)
	{
		eepromReadBuffer[counter] = *(uint64_t *)(EEEPROM_RUNTIME_PARAM_UPDATE_SECTION_START + (EEEPROM_READ_SIZE * counter));
		FLASH_WaitForLastOperation(HAL_MAX_DELAY);
	}

	WEC_STD_Library_memcpy((uint8_t *)EEPROM_RuntimeParameter,  (uint8_t *)eepromReadBuffer, sizeof(Struct_EEPROM_Runtime_Parameter_Data));
	WEC_STD_Library_memset(eepromReadBuffer, 0, sizeof(Struct_EEPROM_Runtime_Parameter_Data));

	HAL_FLASH_Lock();
}

static void updateRuntimeParameterMetaDataFrom_EEPROM(Struct_EEPROM_Runtime_Parameter_Metadata *EEPROM_RuntimeParameterMetadata)
{
    HAL_FLASH_Unlock();
    FLASH_WaitForLastOperation(HAL_MAX_DELAY);

    /*Read @Struct_EEPROM_Runtime_Parameter_Metadata structure data from Emulated EEPROM*/
	for(int counter = 0; counter <= (sizeof(Struct_EEPROM_Runtime_Parameter_Metadata) / EEEPROM_READ_SIZE); counter  ++)
	{
		eepromReadBuffer[counter] = *(uint64_t *)(EEEPROM_RUNTIME_PARAM_META_DATA_SECTION_START + (EEEPROM_READ_SIZE * counter));
		FLASH_WaitForLastOperation(HAL_MAX_DELAY);
	}

	WEC_STD_Library_memcpy((uint8_t *)EEPROM_RuntimeParameterMetadata,  (uint8_t *)eepromReadBuffer, sizeof(Struct_EEPROM_Runtime_Parameter_Metadata));
	WEC_STD_Library_memset(eepromReadBuffer, 0, sizeof(Struct_EEPROM_Runtime_Parameter_Metadata));

	HAL_FLASH_Lock();
}

static void updateRuntimeParameterTo_EEPROM(Struct_EEPROM_Runtime_Parameter_Data *EEPROM_RuntimeParameter)
{
    HAL_FLASH_Unlock();
    FLASH_WaitForLastOperation(HAL_MAX_DELAY);

    /*write @Struct_EEPROM_Runtime_Parameter_Data structure data to Emulated EEPROM*/
	for(uint8_t counter = 0; counter <= sizeof(Struct_EEPROM_Runtime_Parameter_Data); counter += EEEPROM_WRITE_SIZE)
	{
	  HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, (uint32_t)(EEEPROM_RUNTIME_PARAM_UPDATE_SECTION_START + counter), *(uint64_t *)((uint8_t *)EEPROM_RuntimeParameter + counter));
	  FLASH_WaitForLastOperation(HAL_MAX_DELAY);
	}

	HAL_FLASH_Lock();
}

static void updateRuntimeParameterMetaDataTo_EEPROM(Struct_EEPROM_Runtime_Parameter_Metadata *EEPROM_RuntimeParameterMetadata)
{
    HAL_FLASH_Unlock();
    FLASH_WaitForLastOperation(HAL_MAX_DELAY);

    /*write @Struct_EEPROM_Runtime_Parameter_Metadata structure data to Emulated EEPROM*/
	for(uint8_t counter = 0; counter <= sizeof(Struct_EEPROM_Runtime_Parameter_Metadata); counter += EEEPROM_WRITE_SIZE)
	{
	  HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, (uint32_t)(EEEPROM_RUNTIME_PARAM_META_DATA_SECTION_START + counter), *(uint64_t *)((uint8_t *)EEPROM_RuntimeParameterMetadata + counter));
	  FLASH_WaitForLastOperation(HAL_MAX_DELAY);
	}

	HAL_FLASH_Lock();
}

static void erase_EEPROM_Page(uint8_t pageNumber)
{
	if((pageNumber != EEEPROM_SEC_1) && (pageNumber != EEEPROM_SEC_2))
	{
		return;
	}

	flashEraseStruct.Page = (uint32_t)(FLASH_PAGE_NB - pageNumber);	/*Select which page to Erase*/

    HAL_FLASH_Unlock();
    FLASH_WaitForLastOperation(HAL_MAX_DELAY);

    HAL_FLASHEx_Erase(&flashEraseStruct, &PageError);
    FLASH_WaitForLastOperation(HAL_MAX_DELAY);

    HAL_FLASH_Lock();
}

int16_t powerRestartParameterUpdate(Struct_EEPROM_Runtime_Parameter_Data *EEPROM_RuntimeParameter)
{
	uint8_t temp_CRC8 = 0;

	updateRuntimeParameterFrom_EEPROM(EEPROM_RuntimeParameter);
	updateRuntimeParameterMetaDataFrom_EEPROM(&EEPROM_RuntimeParameterMetadata);

	/*Calculate CRC of @EEPROM_RuntimeParameter*/
	temp_CRC8 = CRC8((uint8_t *)EEPROM_RuntimeParameter, sizeof(Struct_EEPROM_Runtime_Parameter_Data));

	/*If Data integrity matched with EEPROM data update all related global symbols*/
	if(temp_CRC8 == EEPROM_RuntimeParameterMetadata.runtimeParameter_CRC8)
	{
		CAN_BaudrateSetting = (EEPROM_RuntimeParameter->CAN_BaudRate == 500000) ? 1 : ((EEPROM_RuntimeParameter->CAN_BaudRate == 250000) ? 2 : 0);

		CAN_Speed_Task();

		CAN_BaudrateSetting = 0;
	}
	else
	{
		WEC_STD_Library_memset(EEPROM_RuntimeParameter, 0, sizeof(Struct_EEPROM_Runtime_Parameter_Data));

		EEPROM_RuntimeParameter->CAN_BaudRate = 500000;	//default
	}

	return 0;
}

int16_t runtimeParamterUpdate(Struct_EEPROM_Runtime_Parameter_Data *EEPROM_RuntimeParameter)
{
	uint8_t temp_CRC8 = 0;

	EEPROM_RuntimeParameter->CAN_BaudRate = (CAN_BaudrateSetting == 1) ? 500000: ((CAN_BaudrateSetting == 2) ? 250000 : 500000/*default*/);

	CAN_BaudrateSetting = 0;

	/*Update the CRC of @EEPROM_RuntimeParameter*/
	EEPROM_RuntimeParameterMetadata.runtimeParameter_CRC8 = CRC8((uint8_t *)EEPROM_RuntimeParameter, sizeof(Struct_EEPROM_Runtime_Parameter_Data));

	erase_EEPROM_Page(EEEPROM_SEC_2);

	updateRuntimeParameterTo_EEPROM(EEPROM_RuntimeParameter);
	updateRuntimeParameterMetaDataTo_EEPROM(&EEPROM_RuntimeParameterMetadata);

	WEC_STD_Library_memset((uint8_t *)EEPROM_RuntimeParameter, 0, sizeof(Struct_EEPROM_Runtime_Parameter_Data));
	WEC_STD_Library_memset((uint8_t *)&EEPROM_RuntimeParameterMetadata, 0, sizeof(Struct_EEPROM_Runtime_Parameter_Metadata));

	updateRuntimeParameterFrom_EEPROM(EEPROM_RuntimeParameter);
	updateRuntimeParameterMetaDataFrom_EEPROM(&EEPROM_RuntimeParameterMetadata);

	/*Calculate CRC of @EEPROM_RuntimeParameter*/
	temp_CRC8 = CRC8((uint8_t *)EEPROM_RuntimeParameter, sizeof(Struct_EEPROM_Runtime_Parameter_Data));

	/*If Data integrity matched with EEPROM data update all related global symbols*/
	if(temp_CRC8 == EEPROM_RuntimeParameterMetadata.runtimeParameter_CRC8)
	{
		return 0;
	}
	else
	{
		erase_EEPROM_Page(EEEPROM_SEC_2);
		return -1;
	}
}

