/*
 * m95p32_eeprom_update.c
 *
 *  Created on: 29-Nov-2023
 *      Author: Admin
 */
#include <stdio.h>
#include "main.h"

#include "wec_std_library.h"
#include "bms_config.h"

#include "m95p32_eeprom_update.h"
#include "bms_serial_can_communication_update.h"

Struct_M95P32_EEPROM_Status M95P32_EEPROM_Status;

/*Written by @analyzeAndUpdateDataTo_M95P32_EEPROM, @M95P32_EEPROM_Initial_Setup, @M95P32_EEPROM_Erase_All_Pages and
 * read by @analyzeAndUpdateDataTo_M95P32_EEPROM, @M95P32_EEPROM_Initial_Setup, @EEPROM_DataRequestHandle*/
volatile Struct_M95P32_EEPROM_MetaData M95P32_EEPROM_MetaData;
Struct_M95P32_EEPROM_Config M95P32_EEPROM_Config;
Struct_M95P32_EEPROM_Data_Backup M95P32_EEPROM_DataBackup;

//Struct_M95P32_EEPROM_Data_Backup M95P32_EEPROM_DataBackupRead;

int32_t M95P32_EEPROM_DataUpdateAccumulator = -1;

/**********extern symbol section start**********/
extern SPI_HandleTypeDef hspi2;
static uint8_t buffer[500];

extern volatile uint32_t RTC_TimeAccumulator;

extern volatile uint8_t M95P32_EEPROM_EraseStatus;

Struct_M95P32_EEPROM_Data_Backup M95P32_EEPROM_DataBackup_Read;

/**********extern symbol section end**********/

static void initializeDataFrame()
{
	WEC_STD_Library_memset((void *)&M95P32_EEPROM_DataBackup, 0, sizeof(M95P32_EEPROM_DataBackup));

	M95P32_EEPROM_DataBackup.BAT_Volt 				= 5600;
	M95P32_EEPROM_DataBackup.Pack_Volt 				= 5700;
	M95P32_EEPROM_DataBackup.BAT_Current 			= -1000;
	M95P32_EEPROM_DataBackup.SOC 					= 34;
}

static void analyzeDataFrom_BMS()
{
	if(M95P32_EEPROM_DataUpdateAccumulator == 0)
	{
		initializeDataFrame();
	}

	M95P32_EEPROM_DataBackup.nodeTrackStatus 	= 1;
	M95P32_EEPROM_DataBackup.BMS_upTime 		= RTC_TimeAccumulator;

	M95P32_EEPROM_DataBackup.BAT_Volt 			= 5600;
	M95P32_EEPROM_DataBackup.Pack_Volt 			= 5700;
	M95P32_EEPROM_DataBackup.BAT_Current 		= -1000;
	M95P32_EEPROM_DataBackup.SOC 				= 34;

	M95P32_EEPROM_DataBackup.CRC_VerificationValue = CRC8((uint8_t *)&M95P32_EEPROM_DataBackup, sizeof(M95P32_EEPROM_DataBackup) - 4);

}

static void verify_M9532_EEPROM_Communication(int32_t loopSpeed)
{
	extern volatile Struct_M95P32_EEPROM_Data_Backup M95P32_EEPROM_DataBackupRead;

	WEC_STD_Library_memset((void *)buffer, 0, M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE + 4);

	buffer[0] = M95P32_EEPROM_CMD_READ;
	buffer[1] = (M95P32_EEPROM_MetaData.writeAddress >> 16) & 0xFF;
	buffer[2] = (M95P32_EEPROM_MetaData.writeAddress >> 8) & 0xFF;
	buffer[3] = (M95P32_EEPROM_MetaData.writeAddress >> 0) & 0xFF;
	M95P32_EEPROM_ReadCommandWithData(buffer, 4, (uint8_t *)&buffer[5], M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE);
#if 0 /*No need to check all the data*/
	HAL_Delay(5);

	buffer[0] = M95P32_EEPROM_CMD_READ;
	buffer[1] = ((M95P32_EEPROM_MetaData.writeAddress + M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE) >> 16) & 0xFF;
	buffer[2] = ((M95P32_EEPROM_MetaData.writeAddress + M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE) >> 8) & 0xFF;
	buffer[3] = ((M95P32_EEPROM_MetaData.writeAddress + M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE) >> 0) & 0xFF;
	M95P32_EEPROM_ReadCommandWithData(buffer, 4, (uint8_t *)&buffer[5 + M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE], M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE);
	HAL_Delay(5);

	buffer[0] = M95P32_EEPROM_CMD_READ;
	buffer[1] = ((M95P32_EEPROM_MetaData.writeAddress + (2 * M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE)) >> 16) & 0xFF;
	buffer[2] = ((M95P32_EEPROM_MetaData.writeAddress + (2 * M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE)) >> 8) & 0xFF;
	buffer[3] = ((M95P32_EEPROM_MetaData.writeAddress + (2 * M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE)) >> 0) & 0xFF;
	M95P32_EEPROM_ReadCommandWithData(buffer, 4, (uint8_t *)&buffer[5 + (2 * M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE)], sizeof(Struct_M95P32_EEPROM_Data_Backup) - (M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE * 2));
	HAL_Delay(5);
#endif

	WEC_STD_Library_memcpy((void *)&M95P32_EEPROM_DataBackupRead, (void *)&buffer[5], M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE);

	if(M95P32_EEPROM_DataBackupRead.BMS_upTime >= RTC_TimeAccumulator - (M95P32_EEPROM_DATA_UPDATE_INTERVAL / 1000))
	{
		M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus = 1;
	}
	else
	{
		M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus = 0;

		M95P32_EEPROM_PinInitialization();

		/*Dummy read to avoid 0xFF read on every byte*/
		buffer[0] = M95P32_EEPROM_CMD_READ;
		buffer[1] = 0;
		buffer[2] = 0;
		buffer[3] = 0;
		M95P32_EEPROM_ReadCommandWithData(buffer, 4, (uint8_t *)&buffer[4], 1);
		HAL_Delay(5);
	}

	WEC_STD_Library_memset((void *)&M95P32_EEPROM_DataBackupRead, 0, M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE);
}

void analyzeAndUpdateDataTo_M95P32_EEPROM(int32_t loopSpeed)
{

#if (CAN_TOOL_HW_TEST_FEATURE == FEATURE_ENABLE)
	/*EEPROM test reading section*/
	buffer[0] = M95P32_EEPROM_CMD_READ;
	buffer[1] = (M95P32_EEPROM_MetaData.writeAddress >> 16) & 0xFF;
	buffer[2] = (M95P32_EEPROM_MetaData.writeAddress >> 8) & 0xFF;
	buffer[3] = (M95P32_EEPROM_MetaData.writeAddress >> 0) & 0xFF;
	M95P32_EEPROM_ReadCommandWithData(buffer, 4, (uint8_t *)&M95P32_EEPROM_DataBackup_Read, sizeof(M95P32_EEPROM_DataBackup));

	/*EEPROM test write section*/
	/*Write sub page section start*/
	if(M95P32_EEPROM_DataBackup_Read.BAT_Volt == 0xFFFF)
	{
		/*Analyze and update data section start*/
		analyzeDataFrom_BMS();
		/*Analyze and update data section end*/

		M95P32_EEPROM_PageErase(M95P32_EEPROM_MetaData.writeAddress);

		M95P32_EEPROM_MetaData.writeAddress = ((uint32_t)0 * M95P32_EEPROM_SUB_PAGE_SIZE);
		buffer[0] = (M95P32_EEPROM_MetaData.writeAddress >> 16) & 0xFF;
		buffer[1] = (M95P32_EEPROM_MetaData.writeAddress >> 8) & 0xFF;
		buffer[2] = (M95P32_EEPROM_MetaData.writeAddress >> 0) & 0xFF;

		WEC_STD_Library_memcpy((void *)&buffer[3], (void *)&M95P32_EEPROM_DataBackup, sizeof(M95P32_EEPROM_DataBackup));
		M95P32_EEPROM_WriteCommandWithData(M95P32_EEPROM_CMD_PGWR, buffer, (sizeof(M95P32_EEPROM_DataBackup) + 3));
		HAL_Delay(5);
	}

	printf("EEPROM Data: %d V\r\n", M95P32_EEPROM_DataBackup_Read.BAT_Volt / 100);

	return;
#endif	/*CAN_TOOL_HW_TEST_FEATURE*/

	if(M95P32_EEPROM_EraseStatus == 1)
	{
		M95P32_EEPROM_Erase_All_Pages();

		HAL_Delay(50);

		M95P32_EEPROM_DataUpdateAccumulator = -1;

		M95P32_EEPROM_EraseStatus = 0;
	}

	/*Analyze and update data section start*/
	analyzeDataFrom_BMS();
	/*Analyze and update data section end*/

	/*data update section start*/
	M95P32_EEPROM_DataUpdateAccumulator += (M95P32_EEPROM_DataUpdateAccumulator == -1) ? 1 : loopSpeed;

	if(M95P32_EEPROM_DataUpdateAccumulator >= (int32_t)M95P32_EEPROM_DATA_UPDATE_INTERVAL)
	{
		M95P32_EEPROM_DataUpdateAccumulator = 0;

//		verify_M9532_EEPROM_Communication(loopSpeed);

//		if(M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus == 1)
		{
			/*Write sub page section start*/
			M95P32_EEPROM_MetaData.writeAddress = ((uint32_t)M95P32_EEPROM_MetaData.presentDataPageNumber * M95P32_EEPROM_PAGE_SIZE) +
					((uint32_t)M95P32_EEPROM_MetaData.presentDataSubPageNumber * M95P32_EEPROM_SUB_PAGE_SIZE);
			buffer[0] = (M95P32_EEPROM_MetaData.writeAddress >> 16) & 0xFF;
			buffer[1] = (M95P32_EEPROM_MetaData.writeAddress >> 8) & 0xFF;
			buffer[2] = (M95P32_EEPROM_MetaData.writeAddress >> 0) & 0xFF;
	#if 0
			WEC_STD_Library_memcpy((void *)&buffer[3], (void *)&M95P32_EEPROM_DataBackup, sizeof(Struct_M95P32_EEPROM_Data_Backup));

			if(M95P32_EEPROM_MetaData.presentDataSubPageNumber == 0)
			{
				M95P32_EEPROM_WriteCommandWithData(M95P32_EEPROM_CMD_PGWR, buffer, (sizeof(Struct_M95P32_EEPROM_Data_Backup) + 3));
			}
			else
			{
				M95P32_EEPROM_WriteCommandWithData(M95P32_EEPROM_CMD_PGPR, buffer, (sizeof(Struct_M95P32_EEPROM_Data_Backup) + 3));
			}
	#endif

			if(M95P32_EEPROM_MetaData.presentDataSubPageNumber == 0)
			{
 				M95P32_EEPROM_PageErase(M95P32_EEPROM_MetaData.writeAddress);
				HAL_Delay(10);
			}

			WEC_STD_Library_memcpy((void *)&buffer[3], (void *)&M95P32_EEPROM_DataBackup, sizeof(M95P32_EEPROM_DataBackup));
			M95P32_EEPROM_WriteCommandWithData(M95P32_EEPROM_CMD_PGWR, buffer, (sizeof(M95P32_EEPROM_DataBackup) + 3));
			HAL_Delay(5);
			/*Write sub page section end*/

			verify_M9532_EEPROM_Communication(loopSpeed);

			/*If in the middle of the page the data is not updated properly, then page should not get stuck, as in the middle of page, we do not erase it.
			 * So, the corrupted data should not stop the operation.*/
			if((M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus == 1) || (M95P32_EEPROM_MetaData.presentDataSubPageNumber != 0))
			{
				M95P32_EEPROM_MetaData.presentDataSubPageNumber++;
			}

			if(((uint32_t)M95P32_EEPROM_MetaData.presentDataSubPageNumber * M95P32_EEPROM_SUB_PAGE_SIZE) >= (uint32_t)M95P32_EEPROM_PAGE_SIZE)
			{
				/*page & sub-page update section start*/
				M95P32_EEPROM_MetaData.presentDataPageNumber++;
				M95P32_EEPROM_MetaData.presentDataSubPageNumber = 0;

				if(((uint32_t)(M95P32_EEPROM_MetaData.presentDataPageNumber/* + 1*/) * M95P32_EEPROM_PAGE_SIZE) >= (uint32_t)M95P32_EEPROM_DATA_END_SECTION)//TODO: remove +1
				{
					M95P32_EEPROM_MetaData.presentDataPageNumber = 0;
				}
				/*page & sub-page update section end*/

				/*total page & initial page update section start*/
				if((M95P32_EEPROM_MetaData.presentDataPageNumber > M95P32_EEPROM_MetaData.pageStartNumber)
						&& (M95P32_EEPROM_MetaData.totalDataPageWritten < ((M95P32_EEPROM_DATA_END_SECTION / M95P32_EEPROM_PAGE_SIZE) - 1/*As one page is currently written*/)))
				{
					M95P32_EEPROM_MetaData.totalDataPageWritten++;
				}
				else if(M95P32_EEPROM_MetaData.totalDataPageWritten <= ((M95P32_EEPROM_DATA_END_SECTION / M95P32_EEPROM_PAGE_SIZE) - 1/*As one page is currently written*/))
				{
					if(M95P32_EEPROM_MetaData.pageStartNumber >= ((M95P32_EEPROM_DATA_END_SECTION / M95P32_EEPROM_PAGE_SIZE) - 1/*As one page is currently written*/))
					{
						M95P32_EEPROM_MetaData.pageStartNumber = 0;
					}
					else
					{
						M95P32_EEPROM_MetaData.pageStartNumber++;
					}
				}
				/*total page & initial page update section start*/
			}

			/*Config update section start*/
			if((M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus == 1) || (M95P32_EEPROM_MetaData.presentDataSubPageNumber != 0))
			{
				M95P32_EEPROM_MetaData.unUpdatedSubPagesCount++;
			}

			if(M95P32_EEPROM_MetaData.unUpdatedSubPagesCount >= M95P32_EEPROM_CONFIG_UPDATE_INTERVAL)
			{
				M95P32_EEPROM_MetaData.writeAddress = M95P32_EEPROM_CONFIG_START;
				M95P32_EEPROM_PageErase(M95P32_EEPROM_MetaData.writeAddress);
				HAL_Delay(10);

				buffer[0] = (M95P32_EEPROM_MetaData.writeAddress >> 16) & 0xFF;
				buffer[1] = (M95P32_EEPROM_MetaData.writeAddress >> 8) & 0xFF;
				buffer[2] = (M95P32_EEPROM_MetaData.writeAddress >> 0) & 0xFF;

				M95P32_EEPROM_Config.lastBackupPageNumber 		= M95P32_EEPROM_MetaData.presentDataPageNumber;
				M95P32_EEPROM_Config.lastBackupPageNumber_CRC	= CRC8((uint8_t *)&M95P32_EEPROM_Config.lastBackupPageNumber, 2);
				M95P32_EEPROM_Config.lastBackupPageStatus		= 1;

				WEC_STD_Library_memcpy((void *)&buffer[3], (void *)&M95P32_EEPROM_Config, sizeof(Struct_M95P32_EEPROM_Config));

				M95P32_EEPROM_WriteCommandWithData(M95P32_EEPROM_CMD_PGWR, buffer, (sizeof(Struct_M95P32_EEPROM_Config) + 3));
				HAL_Delay(5);

				M95P32_EEPROM_MetaData.unUpdatedSubPagesCount = 0;
			}
			/*Config update section end*/
		}
	}
	/*data update section end*/

}

void M95P32_EEPROM_Initial_Setup()
{
	M95P32_EEPROM_PinInitialization();

	/*Dummy read to avoid 0xFF read on every byte*/
	buffer[0] = M95P32_EEPROM_CMD_READ;
	buffer[1] = 0;
	buffer[2] = 0;
	buffer[3] = 0;
	M95P32_EEPROM_ReadCommandWithData(buffer, 4, (uint8_t *)&buffer[4], 1);
	HAL_Delay(5);

	/*Config section data read back start*/
	buffer[0] = M95P32_EEPROM_CMD_READ;
	buffer[1] = ((uint32_t)M95P32_EEPROM_CONFIG_START >> 16) & 0xFF;
	buffer[2] = ((uint32_t)M95P32_EEPROM_CONFIG_START >> 8) & 0xFF;
	buffer[3] = ((uint32_t)M95P32_EEPROM_CONFIG_START >> 0) & 0xFF;

	M95P32_EEPROM_ReadCommandWithData(buffer, 4, (uint8_t *)&M95P32_EEPROM_Config, sizeof(Struct_M95P32_EEPROM_Config));
	HAL_Delay(10);
	/*Config section data read back end*/

	/*Config verification section*/
	if((M95P32_EEPROM_Config.lastBackupPageStatus == 1) && (M95P32_EEPROM_Config.lastBackupPageNumber_CRC == CRC8((uint8_t *)&M95P32_EEPROM_Config.lastBackupPageNumber, 2)))
	{
		//M95P32_EEPROM_Config.lastBackupPageNumber = 4096;

		if((uint32_t)M95P32_EEPROM_Config.lastBackupPageNumber >= (uint32_t)(M95P32_EEPROM_TOTAL_PAGES - 1 /*As index start from zero*/ - (M95P32_EEPROM_CONFIG_SIZE / M95P32_EEPROM_PAGE_SIZE)))
		{
			M95P32_EEPROM_MetaData.traversePageInitialIndex = 0;
		}
		else
		{
			M95P32_EEPROM_MetaData.traversePageInitialIndex = M95P32_EEPROM_Config.lastBackupPageNumber/* + 1*/;//M95P32_EEPROM_Config.lastBackupPageNumber;
		}
	}
	else
	{
		M95P32_EEPROM_MetaData.traversePageInitialIndex = 0;
	}

	/*Traverse section start*/
	for(uint8_t counter = 0; counter < M95P32_EEPROM_TRAVERSE_SUB_PAGE_COUNT; counter++)
	{
		M95P32_EEPROM_MetaData.readAddress = ((M95P32_EEPROM_MetaData.traversePageInitialIndex * M95P32_EEPROM_PAGE_SIZE) + (counter * M95P32_EEPROM_SUB_PAGE_SIZE)) % M95P32_EEPROM_DATA_END_SECTION;
		buffer[0] = M95P32_EEPROM_CMD_READ;
		buffer[1] = (M95P32_EEPROM_MetaData.readAddress >> 16) & 0xFF;
		buffer[2] = (M95P32_EEPROM_MetaData.readAddress >> 8) & 0xFF;
		buffer[3] = (M95P32_EEPROM_MetaData.readAddress >> 0) & 0xFF;

		buffer[10] = 0;
		M95P32_EEPROM_ReadCommandWithData(buffer, 4, &buffer[10], 1);
		HAL_Delay(5);

		if((buffer[10] == 1/*@nodeTrackStatus*/) && (counter != (M95P32_EEPROM_TRAVERSE_SUB_PAGE_COUNT - 1)))
		{
			M95P32_EEPROM_MetaData.traversesubPageCount ++;
		}
		else
		{
			if((buffer[10] == 1/*@nodeTrackStatus*/) && (counter == (M95P32_EEPROM_TRAVERSE_SUB_PAGE_COUNT - 1)))
			{
				M95P32_EEPROM_MetaData.traversesubPageCount ++;
			}

			M95P32_EEPROM_MetaData.presentDataPageNumber += M95P32_EEPROM_MetaData.traversePageInitialIndex +
					(M95P32_EEPROM_MetaData.traversesubPageCount / (M95P32_EEPROM_PAGE_SIZE / M95P32_EEPROM_SUB_PAGE_SIZE));
			/*If the page exceeds the total data byte section*/
			M95P32_EEPROM_MetaData.presentDataPageNumber = M95P32_EEPROM_MetaData.presentDataPageNumber % (M95P32_EEPROM_TOTAL_PAGES - (M95P32_EEPROM_CONFIG_SIZE / M95P32_EEPROM_PAGE_SIZE));

			M95P32_EEPROM_MetaData.presentDataSubPageNumber += (M95P32_EEPROM_MetaData.traversesubPageCount % (M95P32_EEPROM_PAGE_SIZE / M95P32_EEPROM_SUB_PAGE_SIZE));

			M95P32_EEPROM_MetaData.unUpdatedSubPagesCount = M95P32_EEPROM_MetaData.traversesubPageCount;/*(M95P32_EEPROM_MetaData.presentDataPageNumber % M95P32_EEPROM_CONFIG_UPDATE_INTERVAL);*/
			break;
		}
	}
	/*Traverse section end*/

	/*Find starting page number section start*/
	if(((uint32_t)(M95P32_EEPROM_MetaData.presentDataPageNumber + 1/*Convert from index to address*/) * M95P32_EEPROM_PAGE_SIZE) >= (uint32_t)M95P32_EEPROM_DATA_END_SECTION)
	{
		M95P32_EEPROM_MetaData.pageStartNumber = 0;
	}
	else
	{
		M95P32_EEPROM_MetaData.readAddress = (uint32_t)(M95P32_EEPROM_MetaData.presentDataPageNumber + 1) * M95P32_EEPROM_PAGE_SIZE;

		buffer[0] = M95P32_EEPROM_CMD_READ;
		buffer[1] = (M95P32_EEPROM_MetaData.readAddress >> 16) & 0xFF;
		buffer[2] = (M95P32_EEPROM_MetaData.readAddress >> 8) & 0xFF;
		buffer[3] = (M95P32_EEPROM_MetaData.readAddress >> 0) & 0xFF;

		buffer[10] = 0;
		M95P32_EEPROM_ReadCommandWithData(buffer, 4, &buffer[10], 1);
		HAL_Delay(5);

		if(buffer[10] == 1)
		{
			/*lines are added as plug-in to control the bug of EEPROM is reading complete EEPROM even after 1 day log*/
			M95P32_EEPROM_MetaData.readAddress = (uint32_t)((M95P32_EEPROM_DATA_END_SECTION / M95P32_EEPROM_PAGE_SIZE) - 1) * M95P32_EEPROM_PAGE_SIZE; /*check last sub-page is written or not*/

			buffer[0] = M95P32_EEPROM_CMD_READ;
			buffer[1] = (M95P32_EEPROM_MetaData.readAddress >> 16) & 0xFF;
			buffer[2] = (M95P32_EEPROM_MetaData.readAddress >> 8) & 0xFF;
			buffer[3] = (M95P32_EEPROM_MetaData.readAddress >> 0) & 0xFF;

			buffer[10] = 0;
			M95P32_EEPROM_ReadCommandWithData(buffer, 4, &buffer[10], 1);
			HAL_Delay(5);
			/*end of plug-in*/
			if(buffer[10] == 1)
			{
				M95P32_EEPROM_MetaData.pageStartNumber = (M95P32_EEPROM_MetaData.presentDataPageNumber + 1);
			}
			else
			{
				M95P32_EEPROM_MetaData.pageStartNumber = 0;
			}
		}
		else
		{
			M95P32_EEPROM_MetaData.pageStartNumber = 0;
		}
	}
	/*Find starting page number section end*/

	/*Total data written section start*/
	if(M95P32_EEPROM_MetaData.pageStartNumber > M95P32_EEPROM_MetaData.presentDataPageNumber)
	{
		M95P32_EEPROM_MetaData.totalDataPageWritten = (M95P32_EEPROM_DATA_END_SECTION / M95P32_EEPROM_PAGE_SIZE) - 1/*As one page is currently written*/;
	}
	else
	{
		M95P32_EEPROM_MetaData.totalDataPageWritten = M95P32_EEPROM_MetaData.presentDataPageNumber - M95P32_EEPROM_MetaData.pageStartNumber;
	}
	/*Total data written section end*/

}

void M95P32_EEPROM_Erase_All_Pages(void)
{
	WEC_STD_Library_memset((void *)&M95P32_EEPROM_DataBackup, 0, sizeof(M95P32_EEPROM_DataBackup));
	WEC_STD_Library_memset((void *)&M95P32_EEPROM_MetaData, 0, sizeof(M95P32_EEPROM_MetaData));
	WEC_STD_Library_memset((void *)&M95P32_EEPROM_Config, 0, sizeof(M95P32_EEPROM_Config));

	M95P32_EEPROM_ChipErase();
	HAL_Delay(100);
}
