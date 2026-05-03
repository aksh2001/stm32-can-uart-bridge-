///*
// * m95p32_eeprom_data_retrieve_update.c
// *
// *  Created on: Dec 7, 2023
// *      Author: Admin
// */
//
//#include "bms_config.h"
//
//#if (M95P32_EEPROM_FEATURE_STATUS == FEATURE_ENABLE)
//#include "main.h"
//#include "board_defines.h"
//
//#include "wec_std_library.h"
//#include "EEPROM_update.h"
//#include "m95p32_eeprom.h"
//#include "sd_card_update.h"
//
//#include "bms_serial_can_communication_update.h"
//#include "m95p32_eeprom_update.h"
//#include "m95p32_eeprom_data_retrieve_update.h"
//
///*CAN driver related section start*/
//static uint8_t CAN_Tx_Data[CLIENT_DATA_LENGTH];
//
//extern FDCAN_HandleTypeDef * HAL_CAN;
//extern volatile FDCAN_TxHeaderTypeDef TxHeader;
//
//extern CRC_HandleTypeDef hcrc;
//
//int16_t check_CAN_StatusUsingDirtydelay(uint32_t loopCounts, uint32_t waitCounts);
///*CAN driver related section end*/
//
//extern volatile uint8_t IWDG_RelodeStaus;
//extern volatile uint8_t userExitConfigUpdateModeRequest;
//
//extern volatile Struct_M95P32_EEPROM_MetaData M95P32_EEPROM_MetaData;
//static volatile Struct_M95P32_EEPROM_MetaData M95P32_EEPROM_DataRetrieve_MetaData;
//
///*Written by @HAL_FDCAN_RxFifo0Callback*/
//volatile Struct_EEPROM_Status EEPROM_MasterStatus;
//volatile Struct_EEPROM_Status EEPROM_SlaveStatus;
//
//volatile Struct_EEPROM_data_Block EEPROM_DataBlock;
//
///*Written by @HAL_TIM_PeriodElapsedCallback, @HAL_FDCAN_RxFifo0Callback*/
//volatile uint8_t EEPROM_DataRetrievRequestStatus;
//volatile int32_t EEPROM_DataRetrieveTimeoutAccumulator;
//
//uint8_t newPathName[20];
//static FRESULT returnStatus;
//
//volatile Struct_EEPROM_Data_File dataFile;
//
//volatile uint8_t totalAvailableDays;
//
//volatile uint8_t slaveActualFileNumber;
//
//static UINT byteReadRequest;
//static UINT byteRead;
//
//uint32_t dataBlock_CRC;
//
//extern volatile uint8_t buffer[];
//volatile uint8_t *readBuffer = buffer;
//
//volatile Struct_M95P32_EEPROM_Data_Backup M95P32_EEPROM_DataBackupRead;
//
//static uint32_t ASCII_TotalDataByteTransferCount;
//static uint8_t ASCII_DataTransferRunningStatus;
//
//volatile uint8_t M95P32_ASCII_Buffer[800];
//volatile uint16_t ASCII_BufferDataByteCount;
//
//int16_t sendStatusToMasterThrough_CAN()
//{
//	int16_t returnStatus = 0;
//
//	/*6th frame is sent i.e. indexNumber @0x06*/
//	CAN_Tx_Data[0] = EEPROM_SlaveStatus.connectionStatus;
//	CAN_Tx_Data[1] = EEPROM_SlaveStatus.frameAckStatus;
//	CAN_Tx_Data[2] = EEPROM_SlaveStatus.dataStatus;
//
//	CAN_Tx_Data[3] = EEPROM_SlaveStatus.days;
//	CAN_Tx_Data[4] = ((EEPROM_SlaveStatus.totalFileSize >> 0) & 0xFF);
//	CAN_Tx_Data[5] = ((EEPROM_SlaveStatus.totalFileSize >> 8) & 0xFF);
//	CAN_Tx_Data[6] = ((EEPROM_SlaveStatus.transferedFileSize >> 0) & 0xFF);
//	CAN_Tx_Data[7] = ((EEPROM_SlaveStatus.transferedFileSize >> 8) & 0xFF);
//
//	TxHeader.Identifier = EEPROM_MASTER_STATUS_ID;
//	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);
//
//	/*check for dirty delay to complete the CAN data transfer*/
//	returnStatus = check_CAN_StatusUsingDirtydelay(50000, 1);
//
//	return returnStatus;
//}
//
//static void checkAvailableDaysOfDdata(void)
//{
//	if(M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus == 1)
//	{
//		totalAvailableDays = 1;
//	}
//	else
//	{
//		totalAvailableDays = 0;
//	}
//}
//
//static void checkPresentTransmittedFileNumber(void)
//{
//	if(M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus == 1)
//	{
//		slaveActualFileNumber = 1;
//	}
//	else
//	{
//		slaveActualFileNumber = 0;
//	}
//}
//
//static FRESULT EEPROM_OpenFiles(void)
//{
//	if(M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus == 1)
//	{
//		dataFile.fileOpenStatus = 1;
//		dataFile.totalfileSize = ((uint32_t)M95P32_EEPROM_MetaData.totalDataPageWritten * M95P32_EEPROM_PAGE_SIZE);
//
//		returnStatus = 0;
//	}
//	else
//	{
//		returnStatus = 1;
//	}
//
//	return returnStatus;
//}
//
//void transmitBinaryBlock_EEPROM(uint32_t transmitSize)
//{
//	uint32_t counter = 0;
//
//	for(counter = 0; counter < transmitSize; counter += 8)
//	{
//		CAN_Tx_Data[0] = M95P32_ASCII_Buffer[counter + 0];
//		CAN_Tx_Data[1] = M95P32_ASCII_Buffer[counter + 1];
//		CAN_Tx_Data[2] = M95P32_ASCII_Buffer[counter + 2];
//		CAN_Tx_Data[3] = M95P32_ASCII_Buffer[counter + 3];
//		CAN_Tx_Data[4] = M95P32_ASCII_Buffer[counter + 4];
//		CAN_Tx_Data[5] = M95P32_ASCII_Buffer[counter + 5];
//		CAN_Tx_Data[6] = M95P32_ASCII_Buffer[counter + 6];
//		CAN_Tx_Data[7] = M95P32_ASCII_Buffer[counter + 7];
//
//		TxHeader.Identifier = EEPROM_MASTER_DATA_ID;
//		HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);
//
//		/*check for dirty delay to complete the CAN data transfer*/
//		check_CAN_StatusUsingDirtydelay(50000, 1);
//
//		IWDG_RelodeStaus = 1;
////		HAL_Delay(1);
//	}
//
//	dataBlock_CRC = HAL_CRC_Calculate(&hcrc, (uint32_t *)M95P32_ASCII_Buffer, transmitSize);
//
//	CAN_Tx_Data[0] = (dataBlock_CRC >> 0) & 0xFF;
//	CAN_Tx_Data[1] = (dataBlock_CRC >> 8) & 0xFF;
//	CAN_Tx_Data[2] = (dataBlock_CRC >> 16) & 0xFF;
//	CAN_Tx_Data[3] = (dataBlock_CRC >> 24) & 0xFF;
//	CAN_Tx_Data[4] = (transmitSize >> 0) & 0xFF;
//	CAN_Tx_Data[5] = (transmitSize >> 8) & 0xFF;
//	CAN_Tx_Data[6] = 0;
//	CAN_Tx_Data[7] = 0;
//
//	TxHeader.Identifier = EEPROM_MASTER_CRC_ID;
//	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);
//
//	/*check for dirty delay to complete the CAN data transfer*/
//	check_CAN_StatusUsingDirtydelay(50000, 1);
//}
//
//uint32_t fetchedTotalDataBytes = 0;
//
//static uint8_t tempBuffer[5];
//uint8_t headingFrameTransferCount;
//
//void convert_EEPROM_DataTo_ASCII(void)
//{
//	WEC_STD_Library_memset((void *)M95P32_ASCII_Buffer, 0, WEC_STD_Library_strlen((const char *)M95P32_ASCII_Buffer));
//
//	if(headingFrameTransferCount < 1)
//	{
//		if(headingFrameTransferCount == 0)
//		{
//			WEC_STD_Library_sprintf((char *)M95P32_ASCII_Buffer, "Uptime, SOC, SOC, BAT_V, Pack_V, Current\r\n");
//		}
//
//		ASCII_BufferDataByteCount = WEC_STD_Library_strlen((const char *)M95P32_ASCII_Buffer);
//
//		ASCII_DataTransferRunningStatus = 1;
//
//		headingFrameTransferCount++;
//	}
//	else
//	{
//		WEC_STD_Library_memcpy((void *)&M95P32_EEPROM_DataBackupRead, (void *)&readBuffer[ASCII_TotalDataByteTransferCount], M95P32_EEPROM_TRAVERSE_SUB_PAGE_COUNT);
//		WEC_STD_Library_sprintf((char *)M95P32_ASCII_Buffer, "%d,%d,%d,%d,%d\r\n",
//				M95P32_EEPROM_DataBackupRead.BMS_upTime, M95P32_EEPROM_DataBackupRead.SOC, (M95P32_EEPROM_DataBackupRead.BAT_Volt * 10), (M95P32_EEPROM_DataBackupRead.Pack_Volt * 10),
//				(M95P32_EEPROM_DataBackupRead.BAT_Current * 10));
//
//		ASCII_BufferDataByteCount = WEC_STD_Library_strlen((const char *)M95P32_ASCII_Buffer);
//
//		ASCII_TotalDataByteTransferCount += M95P32_EEPROM_TRAVERSE_SUB_PAGE_COUNT;
//
//		if(ASCII_TotalDataByteTransferCount < byteReadRequest)
//		{
//			ASCII_DataTransferRunningStatus = 1;
//		}
//		else
//		{
//			ASCII_DataTransferRunningStatus = 0;
//			ASCII_TotalDataByteTransferCount = 0;
//		}
//	}
//}
//
//void read_EEPROM_Data(void)
//{
//	for(uint32_t counter = 0; counter < byteReadRequest; counter += M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE)
//	{
//		M95P32_EEPROM_DataRetrieve_MetaData.readAddress = ((M95P32_EEPROM_DataRetrieve_MetaData.pageStartNumber * M95P32_EEPROM_PAGE_SIZE) + fetchedTotalDataBytes) % M95P32_EEPROM_DATA_END_SECTION;
//
//		tempBuffer[0] = M95P32_EEPROM_CMD_READ;
//		tempBuffer[1] = (M95P32_EEPROM_DataRetrieve_MetaData.readAddress >> 16) & 0xFF;
//		tempBuffer[2] = (M95P32_EEPROM_DataRetrieve_MetaData.readAddress >> 8) & 0xFF;
//		tempBuffer[3] = (M95P32_EEPROM_DataRetrieve_MetaData.readAddress >> 0) & 0xFF;
//		M95P32_EEPROM_ReadCommandWithData(tempBuffer, 4, (uint8_t *)&readBuffer[counter], M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE);
//
//		fetchedTotalDataBytes += ((byteReadRequest - counter) >= M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE) ? M95P32_EEPROM_MAX_DATA_TRANSFER_BYTE : (byteReadRequest - counter);
//	}
//
//	byteRead = byteReadRequest;
//}
//
//void transferDataFile(void)
//{
//	if(M95P32_EEPROM_MetaData.EEPROM_ConnectionStatus == 1)
//	{
//		returnStatus = EEPROM_OpenFiles();
//
//		while((dataFile.totalfileSize > dataFile.transmitfileSize) && (EEPROM_DataRetrieveTimeoutAccumulator < (int32_t)EEPROM_TIMEOUT))
//		{
//			WEC_STD_Library_memset((void *)&EEPROM_MasterStatus, 0, sizeof(EEPROM_MasterStatus));
//
//			if(EEPROM_DataRetrieveTimeoutAccumulator < (int32_t)EEPROM_TIMEOUT)
//			{
//				while((EEPROM_MasterStatus.connectionStatus != EEPROM_RUNNING) && (EEPROM_MasterStatus.frameAckStatus != EEPROM_ACK)
//						&& (EEPROM_DataRetrieveTimeoutAccumulator < (int32_t)EEPROM_TIMEOUT))
//				{
//					EEPROM_SlaveStatus.connectionStatus 	= EEPROM_RUNNING;
//					EEPROM_SlaveStatus.frameAckStatus		= EEPROM_ACK_IDLE;
//					EEPROM_SlaveStatus.dataStatus			= (returnStatus == FR_OK) ? EEPROM_START : EEPROM_ERROR;
//					EEPROM_SlaveStatus.days					= slaveActualFileNumber;
//					EEPROM_SlaveStatus.totalFileSize		= dataFile.totalfileSize / 1024;
//					EEPROM_SlaveStatus.transferedFileSize 	= dataFile.transmitfileSize / 1024;
//
//					sendStatusToMasterThrough_CAN();
//
//					HAL_Delay(100);
//				}
//
//				WEC_STD_Library_memset((void *)&EEPROM_MasterStatus, 0, sizeof(EEPROM_MasterStatus));
//			}
//
//			if(EEPROM_DataRetrieveTimeoutAccumulator < (int32_t)EEPROM_TIMEOUT)
//			{
//				if(ASCII_DataTransferRunningStatus == 0)
//				{
//					/*Data Byte Read section*/
//					if(dataFile.totalfileSize >= (dataFile.transmitfileSize + EEPROM_DATA_BLOCK_SIZE))
//					{
//						byteReadRequest = EEPROM_DATA_BLOCK_SIZE;
//					}
//					else
//					{
//						byteReadRequest = (dataFile.totalfileSize - dataFile.transmitfileSize);
//					}
//
//					byteRead = 0;
//					WEC_STD_Library_memset((void *)readBuffer, 0, byteReadRequest);
//					read_EEPROM_Data();
//				}
//
//				convert_EEPROM_DataTo_ASCII();
//
//				if(byteReadRequest == byteRead)
//				{
//					if(ASCII_DataTransferRunningStatus == 0)
//					{
//						dataFile.transmitfileSize  += byteRead;
//					}
//
//					transmitBinaryBlock_EEPROM(ASCII_BufferDataByteCount);
//
//					if((dataFile.transmitfileSize % (1024 * 50)) == 0)
//					{
////						exit_CONFIG_UPDATE_Mode();
////						enter_CONFIG_UPDATE_Mode();
//					}
//				}
//			}
//
//			if(EEPROM_DataRetrieveTimeoutAccumulator < (int32_t)EEPROM_TIMEOUT)
//			{
//				WEC_STD_Library_memset((void *)&EEPROM_MasterStatus, 0, sizeof(EEPROM_MasterStatus));
//
//				EEPROM_SlaveStatus.connectionStatus 	= EEPROM_RUNNING;
//				EEPROM_SlaveStatus.frameAckStatus		= EEPROM_ACK_IDLE;
//				EEPROM_SlaveStatus.dataStatus			= EEPROM_END;
//				EEPROM_SlaveStatus.days				= slaveActualFileNumber;
//
//				sendStatusToMasterThrough_CAN();
//
//				while((EEPROM_MasterStatus.connectionStatus != EEPROM_RUNNING) && (EEPROM_MasterStatus.frameAckStatus != EEPROM_ACK)
//						&& (EEPROM_DataRetrieveTimeoutAccumulator < (int32_t)EEPROM_TIMEOUT))
//				{
//					EEPROM_SlaveStatus.connectionStatus 	= EEPROM_RUNNING;
//					EEPROM_SlaveStatus.frameAckStatus		= EEPROM_ACK_IDLE;
//					EEPROM_SlaveStatus.dataStatus			= EEPROM_END;
//					EEPROM_SlaveStatus.days				= slaveActualFileNumber;
//
//					sendStatusToMasterThrough_CAN();
//
//					HAL_Delay(100);
//				}
//
//				WEC_STD_Library_memset((void *)&EEPROM_MasterStatus, 0, sizeof(EEPROM_MasterStatus));
//			}
//
//			IWDG_RelodeStaus = 1;
//		}
//
//		if(EEPROM_DataRetrieveTimeoutAccumulator < (int32_t)EEPROM_TIMEOUT)
//		{
//			while((EEPROM_MasterStatus.connectionStatus != EEPROM_END) && (EEPROM_DataRetrieveTimeoutAccumulator < (int32_t)EEPROM_TIMEOUT))
//			{
//				EEPROM_SlaveStatus.connectionStatus 	= EEPROM_END;
//				EEPROM_SlaveStatus.frameAckStatus		= EEPROM_ACK_IDLE;
//				EEPROM_SlaveStatus.dataStatus			= EEPROM_IDLE;
//				EEPROM_SlaveStatus.days				= slaveActualFileNumber;
//
//				sendStatusToMasterThrough_CAN();
//
//				HAL_Delay(100);
//			}
//
//			WEC_STD_Library_memset((void *)&EEPROM_MasterStatus, 0, sizeof(EEPROM_MasterStatus));
//		}
//
//		WEC_STD_Library_memset((void *)&dataFile, 0, sizeof(dataFile));
//		WEC_STD_Library_memset((void *)&M95P32_EEPROM_DataRetrieve_MetaData, 0, sizeof(M95P32_EEPROM_DataRetrieve_MetaData));
//		fetchedTotalDataBytes = 0;
//
//		ASCII_DataTransferRunningStatus = 0;
//		ASCII_TotalDataByteTransferCount = 0;
//		headingFrameTransferCount = 0;
//	}
//}
//
//
//void EEPROM_DataRequestHandle(void)
//{
//	//uint8_t temp_Status;
//
//	/*BMS is requested to give number of days of data stored*/
//	if((EEPROM_MasterStatus.connectionStatus == EEPROM_START) && (EEPROM_MasterStatus.days == 0/*Inquiry*/))
//	{
//		checkAvailableDaysOfDdata();
//
//		WEC_STD_Library_memset((void *)&EEPROM_MasterStatus, 0, sizeof(EEPROM_MasterStatus));
//
//		EEPROM_SlaveStatus.connectionStatus 	= EEPROM_START;
//		EEPROM_SlaveStatus.frameAckStatus		= EEPROM_ACK_IDLE;
//		EEPROM_SlaveStatus.dataStatus			= (totalAvailableDays > 0) ? EEPROM_IDLE : EEPROM_ERROR;
//		EEPROM_SlaveStatus.days					= totalAvailableDays;
//		EEPROM_SlaveStatus.totalFileSize		= 0;
//		EEPROM_SlaveStatus.transferedFileSize	= 0;
//
//		sendStatusToMasterThrough_CAN();
//	}
//
//	/*BMS is requested to give data of particular day*/
//	if((EEPROM_MasterStatus.connectionStatus == EEPROM_RUNNING) && (EEPROM_MasterStatus.dataStatus == EEPROM_START))
//	{
//		checkPresentTransmittedFileNumber();
//
//		if(slaveActualFileNumber > 0)
//		{
//			WEC_STD_Library_memcpy((void *)&M95P32_EEPROM_DataRetrieve_MetaData, (const void *)&M95P32_EEPROM_MetaData, sizeof(Struct_M95P32_EEPROM_MetaData));
//
//			transferDataFile();
//		}
//	}
//
//	if(EEPROM_DataRetrieveTimeoutAccumulator >= 20000)
//	{
//		if(dataFile.fileOpenStatus == 1)
//		{
//			WEC_STD_Library_memset((void *)&dataFile, 0, sizeof(dataFile));
//		}
//
//		WEC_STD_Library_memset((void *)&EEPROM_SlaveStatus, 0, sizeof(EEPROM_SlaveStatus));
//		WEC_STD_Library_memset((void *)&EEPROM_MasterStatus, 0, sizeof(EEPROM_MasterStatus));
//
//		totalAvailableDays = 0;
//		slaveActualFileNumber = 0;
//
//		EEPROM_DataRetrievRequestStatus = 0;
//		EEPROM_DataRetrieveTimeoutAccumulator = 0;
//
//		fetchedTotalDataBytes = 0;
//		headingFrameTransferCount = 0;
//	}
//}
//
//#endif /*M95P32_EEPROM_FEATURE_STATUS*/
//
