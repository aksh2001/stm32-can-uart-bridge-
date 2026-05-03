/*
 * ota_update.h
 *
 *  Created on: Nov 19, 2022
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_OTA_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_OTA_UPDATE_H_

#include "bms_serial_can_communication_update.h"

#define FLASH_APP_ADDR					0x08006000

#define NEW_FIRMWARE_WAIT_DELAY	      	3000	/*In mSec*/
#define OTA_COMMUNICATION_TIMEOUT		5000	/*In mSec*/

#define OTA_MASTER_NODE					0x0A
#define OTA_SLAVE_NODE					0x1A

#define OTA_DATA_BLOCK_SIZE				512		/*Byte*/
#define OTA_CRC_BLOCK_NUMBER			256

#define OTA_UART_FRAME_SOF_BYTE_0		'<'
#define OTA_UART_FRAME_SOF_BYTE_1		'+'
#define OTA_UART_FRAME_EOF_BYTE_14		'\r'
#define OTA_UART_FRAME_EOF_BYTE_15		'\n'
#define OTA_UART_FRAME_TOTAL_BYTE		16

typedef enum
{
	OTA_IDLE	= 0,
	OTA_START,
	OTA_END,
	OTA_RUNNING
} Enum_OTA_Frame_Status;

typedef enum
{
	OTA_ACK_IDLE	= 0,
	OTA_ACK,
	OTA_NACK
} Enum_OTA_ACK_Status;

typedef struct
{
	uint8_t connectionStatus;
	uint8_t frameAckStatus;
	uint8_t binaryDataStatus;
	uint8_t remoteNodeId;
}Struct_OTA_Status;

typedef struct
{
	uint8_t binData[OTA_DATA_BLOCK_SIZE];
	uint32_t binDataIndex;
	uint32_t binData_CRC;
	uint16_t binByteReceiveCount;
}Struct_OTA_Bin_Block;

typedef struct
{
	uint8_t applicationFirmwareStatus;
	uint32_t flashWriteCounter;
	uint32_t flashReadCounter;
	uint8_t flashUpdateStatus;
}Struct_Flash_Parameters;

void transmitBroadcastSignal(void);

void sendBinaryFile(void);

void readBinaryFileAndUpdateToFlash(void);

void transmit_RTC_TimeAndDate_To_BMS(Struct_RTC_Data_From_SerialPort RTC_DataFromSerialPort);

#endif /* INC_APPLICATION_HEADERS_UPDATES_OTA_UPDATE_H_ */
