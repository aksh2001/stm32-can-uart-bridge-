/*
 * sd_card_data_retrieve_update.h
 *
 *  Created on: 15-Apr-2023
 *      Author: Admin
 */



#ifndef INC_APPLICATION_HEADERS_UPDATES_SD_CARD_DATA_RETRIEVE_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_SD_CARD_DATA_RETRIEVE_UPDATE_H_

#include "ff.h"

#define SD_CARD_MASTER_STATUS_ID				0x18000310U
#define SD_CARD_MASTER_DATA_ID					0x18000311U
#define SD_CARD_MASTER_CRC_ID					0x18000312U

#define SD_CARD_SLAVE_STATUS_ID					0x18000210U
#define SD_CARD_SLAVE_DATA_ID					0x18000211U
#define SD_CARD_SLAVE_CRC_ID					0x18000212U

#define SD_CARD_DATA_BLOCK_SIZE					512	/*Byte*/
#define OTA_CRC_BLOCK_NUMBER					256

#define SD_CARD_TIMEOUT							20000

typedef enum
{
	SD_CARD_IDLE	= 0,
	SD_CARD_START,
	SD_CARD_END,
	SD_CARD_RUNNING,
	SD_CARD_ERROR
} Enum_uSD_Card_Connection_Status;

typedef enum
{
	SD_CARD_ACK_IDLE	= 0,
	SD_CARD_ACK,
	SD_CARD_NACK
} Enum_uSD_Card_ACK_Status;

typedef struct
{
	uint8_t connectionStatus;
	uint8_t frameAckStatus;
	uint8_t dataStatus;
	uint8_t days;
	uint32_t totalFileSize;
	uint32_t transferedFileSize;
}Struct_uSD_Card_Status;

typedef struct
{
	uint8_t data[SD_CARD_DATA_BLOCK_SIZE];
	uint32_t dataIndex;
	uint32_t data_CRC;
	uint16_t byteReceiveCount;
}Struct_uSD_Card_data_Block;

typedef struct
{
	FIL 	fil;
	uint32_t totalfileSize;
	uint32_t transmitfileSize;
	uint8_t fileOpenStatus;
	FRESULT SD_CardStatus;
}Struct_uSD_Card_Data_File;

void uSD_CardDataTaskOpoeration(void);
void readNumberOfDaysAvailable(void);
void readSingleDayDataFromSlave(uint8_t days);
void readDaysDataFromSlave(uint8_t days);
#endif /* INC_APPLICATION_HEADERS_UPDATES_SD_CARD_DATA_RETRIEVE_UPDATE_H_ */
