/*
 * m95p32_eeprom_data_retrieve_update.h
 *
 *  Created on: Dec 7, 2023
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_M95P32_EEPROM_DATA_RETRIEVE_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_M95P32_EEPROM_DATA_RETRIEVE_UPDATE_H_

#include "ff.h"

#define EEPROM_MASTER_STATUS_ID					0x18000310U
#define EEPROM_MASTER_DATA_ID					0x18000311U
#define EEPROM_MASTER_CRC_ID					0x18000312U

#define EEPROM_SLAVE_STATUS_ID					0x18000210U
#define EEPROM_SLAVE_DATA_ID					0x18000211U
#define EEPROM_SLAVE_CRC_ID						0x18000212U

#define EEPROM_DATA_BLOCK_SIZE					512	/*Byte*/
#define OTA_CRC_BLOCK_NUMBER					256

#define EEPROM_TIMEOUT							20000

typedef enum
{
	EEPROM_IDLE	= 0,
	EEPROM_START,
	EEPROM_END,
	EEPROM_RUNNING,
	EEPROM_ERROR
} Enum_EEPROM_Connection_Status;

typedef enum
{
	EEPROM_ACK_IDLE	= 0,
	EEPROM_ACK,
	EEPROM_NACK
} Enum_EEPROM_ACK_Status;

typedef struct
{
	uint8_t connectionStatus;
	uint8_t frameAckStatus;
	uint8_t dataStatus;
	uint8_t days;
	uint32_t totalFileSize;
	uint32_t transferedFileSize;
}Struct_EEPROM_Status;

typedef struct
{
	uint8_t data[EEPROM_DATA_BLOCK_SIZE];
	uint32_t dataIndex;
	uint32_t data_CRC;
	uint16_t byteReceiveCount;
}Struct_EEPROM_data_Block;

typedef struct
{
	FIL 	fil;
	uint32_t totalfileSize;
	uint32_t transmitfileSize;
	uint8_t fileOpenStatus;
	FRESULT EEPROM_Status;
}Struct_EEPROM_Data_File;

void EEPROM_DataRequestHandle(void);

#endif /* INC_APPLICATION_HEADERS_UPDATES_M95P32_EEPROM_DATA_RETRIEVE_UPDATE_H_ */
