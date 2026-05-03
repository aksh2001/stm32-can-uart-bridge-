/*
 * sd_card_data_retrieve_update.c
 *
 *  Created on: 15-Apr-2023
 *      Author: Admin
 */

#include "task_update.h"

#include "sd_card_update.h"
#include "sd_card_data_retrieve_update.h"
#include "ws2812x_led_update.h"

int16_t check_CAN_StatusUsingDirtydelay(uint32_t loopCounts, uint32_t waitCounts);
/*CAN driver related section end*/

FRESULT uSD_CardMount();

/*CAN driver related section start*/
static uint8_t CAN_Tx_Data[CLIENT_DATA_LENGTH];

/*Written by @HAL_FDCAN_RxFifo0Callback*/
volatile Struct_uSD_Card_Status uSD_Card_MasterStatus;

volatile Struct_uSD_Card_Status uSD_Card_SlaveStatus;

volatile Struct_uSD_Card_data_Block uSD_Card_DataBlock;

/*Written by @HAL_TIM_PeriodElapsedCallback, @HAL_FDCAN_RxFifo0Callback*/
volatile uint8_t uSD_CardDataRetrievRequestStatus;
volatile int32_t uSD_CardDataRetrieveTimeoutAccumulator;

volatile uint8_t SD_CardDataRetrieveConfigUpdateModeStatus = 0;

static uint8_t newPathName[20];
volatile static FRESULT returnStatus;

volatile Struct_uSD_Card_Data_File dataFile;

volatile uint8_t totalAvailableDays;
volatile uint8_t presentFileNumber;
volatile uint8_t userRequestDaysNumber;

static uint32_t dataBlock_CRC;

static UINT byteWriteRequest;

/*Extern section start*/
extern CRC_HandleTypeDef hcrc;

extern FDCAN_HandleTypeDef * HAL_CAN;
extern volatile FDCAN_TxHeaderTypeDef TxHeader;

extern volatile uint8_t user_UART_InputStatus;
extern volatile int32_t user_UART_InputValue;

extern volatile FRESULT uSD_CardMountStatus;

extern volatile Struct_Config_File config_File;

extern volatile uint8_t IWDG_RelodeStaus;
extern volatile uint8_t toolStatus_LED[];
/*Extern section end*/

volatile static uint32_t frameRetransmitAccumulator;

int16_t sendStatusToSlaveThrough_CAN()
{
	int16_t returnStatus = 0;

	/*6th frame is sent i.e. indexNumber @0x06*/
	CAN_Tx_Data[0] = uSD_Card_MasterStatus.connectionStatus;
	CAN_Tx_Data[1] = uSD_Card_MasterStatus.frameAckStatus;
	CAN_Tx_Data[2] = uSD_Card_MasterStatus.dataStatus;

	CAN_Tx_Data[3] = uSD_Card_MasterStatus.days;
	CAN_Tx_Data[4] = 0;
	CAN_Tx_Data[5] = 0;
	CAN_Tx_Data[6] = (((uSD_Card_SlaveStatus.transferedFileSize / 1024) << 0) & 0xFF);
	CAN_Tx_Data[7] = (((uSD_Card_SlaveStatus.transferedFileSize / 1024) << 8) & 0xFF);

	TxHeader.Identifier = SD_CARD_SLAVE_STATUS_ID;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	returnStatus = check_CAN_StatusUsingDirtydelay(10000, 5);

	return returnStatus;
}

void readNumberOfDaysAvailable(void)
{
	/*wait for slave response*/
	while((uSD_Card_SlaveStatus.connectionStatus != 1) && (uSD_CardDataRetrieveTimeoutAccumulator < SD_CARD_TIMEOUT))
	{
		uSD_Card_MasterStatus.connectionStatus 		= 1;
		uSD_Card_MasterStatus.frameAckStatus 		= 0;
		uSD_Card_MasterStatus.dataStatus 			= 0;
		uSD_Card_MasterStatus.days 					= 0;
		uSD_Card_MasterStatus.transferedFileSize 	= 0;

		sendStatusToSlaveThrough_CAN();

		IWDG_RelodeStaus = 1;
		HAL_Delay(500);

	    if(uSD_CardDataRetrievRequestStatus == 0)
	    {
	    	uSD_CardDataRetrieveTimeoutAccumulator += 500;

	    	if(uSD_CardDataRetrieveTimeoutAccumulator >= SD_CARD_TIMEOUT)
	    	{
	    		uSD_CardDataRetrievRequestStatus = 0;
	    		uSD_CardDataRetrieveTimeoutAccumulator = 0;
	    		uSD_Card_SlaveStatus.connectionStatus = 0;
	    		printf("No response From BMS..\r\n");
	    		break;
	    	}
	    }
	}

	if(uSD_CardDataRetrieveTimeoutAccumulator < SD_CARD_TIMEOUT)
	{
		if(uSD_Card_SlaveStatus.dataStatus == 0)
		{
			printf("Total Available Days of data is: %d\r\n", uSD_Card_SlaveStatus.days);

			totalAvailableDays = uSD_Card_SlaveStatus.days;
		}
		else
		{
			printf("No SD Card Data is available..\r\n");
		}
	}
	else
	{
		printf("No response From BMS..\r\n");
	}

	WEC_STD_Library_memset((void *)&uSD_Card_SlaveStatus, 0, sizeof(uSD_Card_SlaveStatus));
}

void readDataFile(uint8_t requestDayNumber)
{
	uSD_CardMount();

	if(uSD_CardMountStatus == FR_OK)
	{
		WEC_STD_Library_sprintf((char *)newPathName, "%d.csv", requestDayNumber);//BMS_Data/
		/* Open file to write/ create a file if it doesn't exist */
		returnStatus = f_open((FIL *)&dataFile.fil, (const TCHAR*)newPathName, FA_WRITE | FA_OPEN_ALWAYS | FA_CREATE_ALWAYS);

		if((returnStatus == FR_OK))
		{
			dataFile.fileOpenStatus = 1;

			WEC_STD_Library_memset((void *)&uSD_Card_SlaveStatus, 0, sizeof(uSD_Card_SlaveStatus));

			uSD_Card_MasterStatus.connectionStatus 		= 3;
			uSD_Card_MasterStatus.frameAckStatus 		= 0;
			uSD_Card_MasterStatus.dataStatus 			= 1;
			uSD_Card_MasterStatus.days 					= requestDayNumber;
			uSD_Card_MasterStatus.transferedFileSize 	= 0;

			sendStatusToSlaveThrough_CAN();

			uSD_CardDataRetrievRequestStatus = 1;

			while((uSD_Card_SlaveStatus.connectionStatus != 2) && (uSD_CardDataRetrieveTimeoutAccumulator < SD_CARD_TIMEOUT))
			{
				/*wait for slave response*/
				frameRetransmitAccumulator = 100;
				while((uSD_Card_SlaveStatus.connectionStatus != 2) && (uSD_Card_SlaveStatus.connectionStatus != 3) && (uSD_CardDataRetrieveTimeoutAccumulator < SD_CARD_TIMEOUT))
				{
					if(frameRetransmitAccumulator >= 100)
					{
						uSD_Card_MasterStatus.connectionStatus 		= 3;
						uSD_Card_MasterStatus.frameAckStatus 		= 0;
						uSD_Card_MasterStatus.dataStatus 			= 1;
						uSD_Card_MasterStatus.days 					= requestDayNumber;
						uSD_Card_MasterStatus.transferedFileSize 	= 0;

						sendStatusToSlaveThrough_CAN();
						frameRetransmitAccumulator = 0;
					}

					HAL_Delay(50);//100
					frameRetransmitAccumulator += 50;

					IWDG_RelodeStaus = 1;
				}
				frameRetransmitAccumulator = 0;

				if(uSD_Card_SlaveStatus.connectionStatus == 2)
				{
					break;
				}

				WEC_STD_Library_memset((void *)&uSD_Card_SlaveStatus, 0, sizeof(uSD_Card_SlaveStatus));

				uSD_Card_MasterStatus.connectionStatus 		= 3;
				uSD_Card_MasterStatus.frameAckStatus 		= 1;
				uSD_Card_MasterStatus.dataStatus 			= 1;
				uSD_Card_MasterStatus.days 					= requestDayNumber;

				sendStatusToSlaveThrough_CAN();

				/*wait for slave response*/
				while(((uSD_Card_SlaveStatus.connectionStatus != 3) || (uSD_Card_SlaveStatus.dataStatus != 2)) &&
					(uSD_Card_SlaveStatus.connectionStatus != 2) && (uSD_CardDataRetrieveTimeoutAccumulator < SD_CARD_TIMEOUT))
				{
					IWDG_RelodeStaus = 1;
				}

				if((uSD_Card_SlaveStatus.connectionStatus == 3) && (uSD_Card_SlaveStatus.dataStatus == 2))
				{
					dataBlock_CRC = HAL_CRC_Calculate(&hcrc, (uint32_t *)uSD_Card_DataBlock.data, uSD_Card_DataBlock.byteReceiveCount);

					f_write((FIL *)&dataFile.fil, (const void*)uSD_Card_DataBlock.data, uSD_Card_DataBlock.byteReceiveCount, &byteWriteRequest);
					f_sync((FIL *)&dataFile.fil);

					if(dataBlock_CRC == uSD_Card_DataBlock.data_CRC)
					{
						uSD_Card_MasterStatus.frameAckStatus 		= 1;
					}
					else
					{
						uSD_Card_MasterStatus.frameAckStatus 		= 2;
					}

					uSD_Card_MasterStatus.connectionStatus 		= 3;
					uSD_Card_MasterStatus.dataStatus 			= 2;
					uSD_Card_MasterStatus.days 					= requestDayNumber;

					printf("Day: %d, Total size: %u KB, Received Size: %u KB\r\n", (int)requestDayNumber, (unsigned int)uSD_Card_SlaveStatus.totalFileSize, (unsigned int)uSD_Card_SlaveStatus.transferedFileSize);

					WEC_STD_Library_memset((void *)&uSD_Card_SlaveStatus, 0, sizeof(uSD_Card_SlaveStatus));
					WEC_STD_Library_memset((void *)&uSD_Card_DataBlock, 0, sizeof(uSD_Card_DataBlock));

					sendStatusToSlaveThrough_CAN();

					PF_LED_Toggle();

					toolStatus_LED[2] ^= 1;
					WS2812x_LED_Indication(100, 1, 500);
				}

				IWDG_RelodeStaus = 1;
			}

			if(uSD_Card_SlaveStatus.connectionStatus == 2)
			{
				printf("File Day: %d backup received completed..\r\n", requestDayNumber);

				WEC_STD_Library_memset((void *)&uSD_Card_SlaveStatus, 0, sizeof(uSD_Card_SlaveStatus));

				uSD_Card_MasterStatus.connectionStatus 		= 2;
				uSD_Card_MasterStatus.frameAckStatus 		= 1;
				uSD_Card_MasterStatus.dataStatus 			= 0;
				uSD_Card_MasterStatus.days 					= requestDayNumber;
				uSD_Card_MasterStatus.transferedFileSize 	= 0;

				sendStatusToSlaveThrough_CAN();

#if 0
				if(uSD_CardDataRetrieveTimeoutAccumulator < SD_CARD_TIMEOUT)
				{
					uSD_CardDataRetrieveTimeoutAccumulator = 0;
				}
#endif
			}

			/*If timeout is triggered*/
			if(uSD_CardDataRetrieveTimeoutAccumulator >= SD_CARD_TIMEOUT)
			{
				uSD_CardDataRetrieveTimeoutAccumulator = 0;
				WEC_STD_Library_memset((void *)&uSD_Card_SlaveStatus, 0, sizeof(uSD_Card_SlaveStatus));
			}

			f_close((FIL *)&dataFile.fil);

		}
		else
		{
			printf("File Creation is failed..\r\n");
		}
	}
	else
	{
		printf("uSD Card Mount Problem\r\n");
	}
}

void readSingleDayDataFromSlave(uint8_t days)
{
	userRequestDaysNumber = days;

	readNumberOfDaysAvailable();

	if(userRequestDaysNumber <= totalAvailableDays)
	{
		uSD_CardDataRetrievRequestStatus = 0;
		uSD_CardDataRetrieveTimeoutAccumulator = 0;

		printf("%d day, data is selected..\r\n", userRequestDaysNumber);

		presentFileNumber = userRequestDaysNumber;

		IWDG_RelodeStaus = 1;

		printf("Present Retrieved file number is: %d\r\n", presentFileNumber);
		HAL_Delay(1000);
		readDataFile(presentFileNumber);
		presentFileNumber++;
	}
	else
	{
		printf("Invalid Input ..\r\n");
	}

	userRequestDaysNumber = 0;
}

void readDaysDataFromSlave(uint8_t days)
{
	userRequestDaysNumber = days;

	readNumberOfDaysAvailable();

	if(userRequestDaysNumber <= totalAvailableDays)
	{
		uSD_CardDataRetrievRequestStatus = 0;
		uSD_CardDataRetrieveTimeoutAccumulator = 0;

		printf("Total: %d days of data is selected..\r\n", (int)userRequestDaysNumber);

		presentFileNumber = 1;
		while(presentFileNumber <= userRequestDaysNumber)
		{
			IWDG_RelodeStaus = 1;

			printf("Present Retrieved file number is: %d\r\n", presentFileNumber);
			HAL_Delay(1000);
			readDataFile(presentFileNumber);
			presentFileNumber++;

			IWDG_RelodeStaus = 1;
		}
	}
	else
	{
		printf("Invalid Input ..\r\n");
	}

	toolStatus_LED[2] = 0;

	userRequestDaysNumber = 0;
}
