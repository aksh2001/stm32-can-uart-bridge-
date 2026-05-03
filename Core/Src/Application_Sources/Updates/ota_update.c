/*
 * ota_update.c
 *
 *  Created on: Nov 19, 2022
 *      Author: Admin
 */

#include <stdint.h>
#include <stdio.h>
#include "main.h"
#include "bms_config.h"
#include "board_defines.h"
#include "peripherals.h"
#include "wec_std_library.h"

#include "bms_serial_can_communication_update.h"
#include "ota_update.h"
#include "sd_card_update.h"
#include "ws2812x_led_update.h"

static uint32_t CAN_StatusCheckCounter;
static uint32_t CAN_TransferStatus;

static uint8_t CAN_Tx_Data[CLIENT_DATA_LENGTH];

volatile Struct_OTA_Status OTA_MasterStatus;
volatile Struct_OTA_Status OTA_SlaveStatus;

volatile Struct_OTA_Bin_Block OTA_BinaryBlock;

volatile uint8_t masterConnectionStatus;
volatile uint8_t accpetDataBlockStatus;
volatile uint8_t startApplicationStatus;
static uint32_t dataBlock_CRC;
volatile uint32_t applicationCodeCRC;
volatile uint32_t totalBinaryFileSize;

volatile uint8_t fileUploadCompleteStatus;

volatile uint8_t slaveConnectionStatus;

volatile uint8_t slaveDataReceiveModeStatus;

static UINT byteReadRequest;
static UINT byteRead;

static FRESULT fresult;

volatile uint8_t readBuffer[OTA_DATA_BLOCK_SIZE];

/*Extern section start*/
extern FDCAN_HandleTypeDef * HAL_CAN;
extern volatile FDCAN_TxHeaderTypeDef TxHeader;

extern volatile int32_t OTA_CommunicationTimeoutAccumulator;

extern volatile uint8_t IWDG_RelodeStaus;

extern CRC_HandleTypeDef hcrc;
extern FDCAN_HandleTypeDef * HAL_CAN;

extern volatile Struct_Data_File binary_File;
extern volatile uint8_t toolStatus_LED[3];
/*Extern section end*/

/*wait for the transfer complete, using dirty delay*/
int16_t check_CAN_StatusUsingDirtydelay(uint32_t loopCounts, uint32_t waitCounts)
{
	/*check transfer status using dirty delay*/
	for(CAN_StatusCheckCounter = 0; CAN_StatusCheckCounter < loopCounts; CAN_StatusCheckCounter++)
	{
		CAN_TransferStatus =  HAL_FDCAN_IsTxBufferMessagePending(HAL_CAN, FDCAN_TX_BUFFER0);

		if(CAN_TransferStatus == 0 )
		{
			break;
		}

		for(volatile uint32_t delayCounter = 0; delayCounter < waitCounts; delayCounter++)
		{
			;
		}
	}

	return CAN_TransferStatus;
}

static void sendStatus(void)
{
	/*1st frame is sent i.e. indexNumber @0x01*/
	CAN_Tx_Data[0] = OTA_MasterStatus.connectionStatus;
	CAN_Tx_Data[1] = OTA_MasterStatus.frameAckStatus;
	CAN_Tx_Data[2] = OTA_MasterStatus.binaryDataStatus;
	CAN_Tx_Data[3] = OTA_MasterStatus.remoteNodeId;
	CAN_Tx_Data[4] = (binary_File.totalfileSize >> 0) & 0xFF;
	CAN_Tx_Data[5] = (binary_File.totalfileSize >> 8) & 0xFF;
	CAN_Tx_Data[6] = (binary_File.totalfileSize >> 16) & 0xFF;
	CAN_Tx_Data[7] = (binary_File.totalfileSize >> 24) & 0xFF;

	TxHeader.Identifier = OTA_SLAVE_STATUS_ID;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);
}

void controllerOnlyRestart(void)
{
	CAN_Tx_Data[0] = 10;
	CAN_Tx_Data[1] = 2;
	CAN_Tx_Data[2] = 0;
	CAN_Tx_Data[3] = 0;
	CAN_Tx_Data[4] = 0;
	CAN_Tx_Data[5] = 0;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0;

	TxHeader.Identifier = 0x18100002;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);
}

void transmitBroadcastSignal(void)
{
	if((OTA_SlaveStatus.connectionStatus == OTA_START) && (OTA_SlaveStatus.remoteNodeId == OTA_SLAVE_NODE))
	{
		printf("BMS is detected\r\n");

		slaveConnectionStatus = 1;
		WEC_STD_Library_memset((void *)&OTA_SlaveStatus, 0, sizeof(OTA_SlaveStatus));
	}
	else
	{
		OTA_MasterStatus.connectionStatus 	= OTA_START;
		OTA_MasterStatus.frameAckStatus	 	= OTA_ACK_IDLE;
		OTA_MasterStatus.binaryDataStatus 	= OTA_IDLE;
		OTA_MasterStatus.remoteNodeId	 	= OTA_MASTER_NODE;

		sendStatus();
	}
}

void transmitBinaryBlock(uint32_t transmitSize)
{
	uint32_t counter = 0;

	for(counter = 0; counter < transmitSize; counter += 8)
	{
		CAN_Tx_Data[0] = readBuffer[counter + 0];
		CAN_Tx_Data[1] = readBuffer[counter + 1];
		CAN_Tx_Data[2] = readBuffer[counter + 2];
		CAN_Tx_Data[3] = readBuffer[counter + 3];
		CAN_Tx_Data[4] = readBuffer[counter + 4];
		CAN_Tx_Data[5] = readBuffer[counter + 5];
		CAN_Tx_Data[6] = readBuffer[counter + 6];
		CAN_Tx_Data[7] = readBuffer[counter + 7];

		TxHeader.Identifier = OTA_SLAVE_DATA_ID;
		HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

		/*check for dirty delay to complete the CAN data transfer*/
		check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

		HAL_Delay(2);//delay(7000);//delay(10);//HAL_Delay(1);

		IWDG_RelodeStaus = 1;
	}

	//dataBlock_CRC = HAL_CRC_Calculate(&hcrc, (uint32_t *)readBuffer, (transmitSize / 4));
	dataBlock_CRC = HAL_CRC_Calculate(&hcrc, (uint32_t *)readBuffer, transmitSize);

	CAN_Tx_Data[0] = (dataBlock_CRC >> 0) & 0xFF;
	CAN_Tx_Data[1] = (dataBlock_CRC >> 8) & 0xFF;
	CAN_Tx_Data[2] = (dataBlock_CRC >> 16) & 0xFF;
	CAN_Tx_Data[3] = (dataBlock_CRC >> 24) & 0xFF;
	CAN_Tx_Data[4] = (transmitSize >> 0) & 0xFF;
	CAN_Tx_Data[5] = (transmitSize >> 8) & 0xFF;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0;

	TxHeader.Identifier = OTA_SLAVE_CRC_ID;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	//HAL_Delay(1);

}

void sendBinaryFile(void)
{
	uint8_t block_ACK_Status = 0;
	uint32_t LED_ControlAccumulator = 0;

	while(fileUploadCompleteStatus != 1)
	{
		slaveDataReceiveModeStatus = 0;
		while(slaveDataReceiveModeStatus != 1)
		{
			OTA_MasterStatus.connectionStatus 	= OTA_RUNNING;
			OTA_MasterStatus.frameAckStatus	 	= OTA_ACK_IDLE;
			OTA_MasterStatus.binaryDataStatus 	= OTA_START;
			OTA_MasterStatus.remoteNodeId	 	= OTA_MASTER_NODE;

			sendStatus();

			HAL_Delay(50);//5//50
			LED_ControlAccumulator += 50;

			if((OTA_SlaveStatus.connectionStatus == OTA_RUNNING) && (OTA_SlaveStatus.remoteNodeId == OTA_SLAVE_NODE)  &&
					(OTA_SlaveStatus.binaryDataStatus == OTA_START))
			{
				slaveDataReceiveModeStatus = 1;

				WEC_STD_Library_memset((void *)&OTA_SlaveStatus, 0, sizeof(OTA_SlaveStatus));
			}

			IWDG_RelodeStaus = 1;
		}

		if(binary_File.totalfileSize >= (binary_File.transmitfileSize + OTA_DATA_BLOCK_SIZE))
		{
			byteReadRequest = OTA_DATA_BLOCK_SIZE;
		}
		else
		{
			byteReadRequest = (binary_File.totalfileSize - binary_File.transmitfileSize);
		}

		if(block_ACK_Status == 0)
		{
			byteRead = 0;
			WEC_STD_Library_memset((void *)readBuffer, 0, sizeof(readBuffer));
			fresult = f_read((FIL *)&binary_File.fil, (void*)readBuffer, byteReadRequest, &byteRead);
		}


		block_ACK_Status = 0;
		if(byteReadRequest == byteRead)
		{
			while(block_ACK_Status == 0)
			{
				transmitBinaryBlock(byteRead);
				LED_ControlAccumulator += 128;

				while((OTA_SlaveStatus.binaryDataStatus != OTA_END) && (OTA_SlaveStatus.remoteNodeId != OTA_SLAVE_NODE))
				{
					OTA_MasterStatus.connectionStatus 	= OTA_RUNNING;
					OTA_MasterStatus.frameAckStatus	 	= OTA_ACK_IDLE;
					OTA_MasterStatus.binaryDataStatus 	= OTA_END;
					OTA_MasterStatus.remoteNodeId	 	= OTA_MASTER_NODE;

					sendStatus();

					HAL_Delay(50);//5//50
					LED_ControlAccumulator += 50;

					IWDG_RelodeStaus = 1;
				}

				if(OTA_SlaveStatus.frameAckStatus == OTA_ACK)
				{
					WEC_STD_Library_memset((void *)&OTA_SlaveStatus, 0, sizeof(OTA_SlaveStatus));

					binary_File.transmitfileSize += byteRead;

					block_ACK_Status = 1;

					printf("File Transmit :%ld KB :%ld%%\r\n", (binary_File.transmitfileSize / 1024),
							((10000 * binary_File.transmitfileSize) / binary_File.totalfileSize) / 100);
				}
				else
				{
					block_ACK_Status = 0;
					printf("File ReTransmit :%ld KB :%ld%%\r\n", (binary_File.transmitfileSize / 1024),
							((10000 * binary_File.transmitfileSize) / binary_File.totalfileSize) / 100);
				}
			}
			block_ACK_Status = 0;

		}
		else
		{
			printf("Binary File Read Failure RQ:%d, RD:%d\r\n", byteReadRequest, byteRead);
		}

		LED_ControlAccumulator += 50;
		if(LED_ControlAccumulator >= 1000)
		{
			LED_ControlAccumulator = 0;
			SF_LED_Toggle();
			toolStatus_LED[1] ^= 1;
		}
		WS2812x_LED_Indication(100, 1, 500);

		if(binary_File.totalfileSize <= binary_File.transmitfileSize)
		{
			OTA_MasterStatus.connectionStatus 	= OTA_END;
			OTA_MasterStatus.frameAckStatus	 	= OTA_ACK_IDLE;
			OTA_MasterStatus.binaryDataStatus 	= OTA_IDLE;
			OTA_MasterStatus.remoteNodeId	 	= OTA_MASTER_NODE;

			sendStatus();
			HAL_Delay(2);
			sendStatus();
			HAL_Delay(2);
			sendStatus();
			HAL_Delay(2);
			sendStatus();
			HAL_Delay(2);
			sendStatus();

			while((OTA_SlaveStatus.connectionStatus != OTA_END) && (OTA_SlaveStatus.remoteNodeId == OTA_SLAVE_NODE))//TODO: fix the bug
			{
				IWDG_RelodeStaus = 1;
			}

			WEC_STD_Library_memset((void *)&OTA_SlaveStatus, 0, sizeof(OTA_SlaveStatus));
			printf("Hex File updated successfully...\r\n");

			fileUploadCompleteStatus = 1;

			break;
		}
	}
	//fileUploadCompleteStatus = 0;
}

