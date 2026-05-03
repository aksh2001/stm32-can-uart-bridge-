/*
 * sd_card_update.c
 *
 *  Created on: Oct 25, 2022
 *      Author: Admin
 */

#include "bms_config.h"
#include <stdio.h>

#if (MICRO_SD_CARD_FEATURE_STATUS == FEATURE_ENABLE)

#include "sd_card_update.h"
#include "wec_std_library.h"
#include "ff.h"
#include "task_update.h"
#include "uart_command_update.h"

static FRESULT SD_Card_OpenFiles(void);

static FATFS fs;	/*File system*/

/*Capacity related variables*/
static FATFS *pfs;
static DWORD fre_clust;
uint32_t total_space, free_space;

static FRESULT fresult;

/*uint8_t BMS_RestartStatus = POWER_RESTART;*/

/*Written by @SD_Card_DataUpdate, @SD_Card_OpenConfigFile, @SD_Card_DataBackup, @start_BMS, @task_Handler,
 * and read by @SD_Card_DataUpdate, @SD_Card_OpenConfigFile, @SD_Card_DataBackup, &sendRuntimeDataToSerialMonitor*/
volatile Struct_Config_File config_File = {
		.eraseDataFileStatus = FILE_ERASE,
		.presentFileNumber = 0,
		.fileOpenStatus = 0,
		.fileUpdateStatus = 0,
		.SD_CardStatus = 0
};

volatile Struct_Data_File binary_File;


/*******Extern data section start*******/
extern SPI_HandleTypeDef hspi2;

extern volatile uint32_t uSD_CardRetryAccumulator;

extern char USERPath[4];
extern Diskio_drvTypeDef  USER_Driver;

extern volatile Enum_APP_Commands AppCommands;
/*******Extern data section end*******/


volatile FRESULT uSD_CardMountStatus = FR_DISK_ERR;

FRESULT uSD_CardMount()
{
	if(uSD_CardMountStatus != FR_OK)
	{
		if(USERPath[0] != 0)
		{
			FATFS_UnLinkDriver(USERPath);
		}

		FATFS_LinkDriver(&USER_Driver, USERPath);

		/*Force mount logical drive*/
		uSD_CardMountStatus = f_mount(&fs, "", 1);
		HAL_Delay(1000);
	}

	if(uSD_CardMountStatus == FR_OK)
	{
		printf("uSD Card Detected..\r\n ");
		f_getfree("", &fre_clust, &pfs);
		total_space = (uint32_t)((pfs->n_fatent - 2) * pfs->csize * 0.5);

		free_space = (uint32_t)(fre_clust * pfs->csize * 0.5);

		printf("Total Space: %u Byte, Available Space: %u Byte\r\n", (unsigned int)total_space, (unsigned int)free_space);

		if(AppCommands == APP_CMD_FIRMWARE_UPDATE)
		{
			fresult = SD_Card_OpenFiles();
		}
	}
	else
	{
		printf("uSD Card Detection failed\r\n ");
	}

	return uSD_CardMountStatus;
}


FRESULT SD_Card_Initialize(void)
{
	fresult = uSD_CardMount();

	return fresult;
}

static FRESULT SD_Card_OpenFiles(void)
{
	printf("Fetching uSD Card and binary file..\r\n");

	/* Open file to write/ create a file if it doesn't exist */
	fresult = f_open((FIL *)&binary_File.fil, (const TCHAR*)"binaryFile.bin", FA_OPEN_EXISTING | FA_READ);

	if(fresult == FR_OK)
	{
		binary_File.fileOpenStatus = 1;

		binary_File.totalfileSize = f_size((FIL *)&binary_File.fil);

		printf("Binary File Size: %u\r\n", (unsigned int)binary_File.totalfileSize);
	}
	else
	{
		printf("File open failed\r\n");

		binary_File.fileOpenStatus = 0;
	}

	return fresult;
}

#endif /*MICRO_SD_CARD_FEATURE_STATUS*/
