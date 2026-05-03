/*
 * m95p32_eeprom_update.h
 *
 *  Created on: 29-Nov-2023
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_M95P32_EEPROM_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_M95P32_EEPROM_UPDATE_H_
#include "m95p32_eeprom.h"

typedef struct
{
	uint8_t nodeTrackStatus;		/*1: Node contains data, 0xFF No node is available*/

	uint8_t SOC;				/*In %*/
	uint32_t BMS_upTime;			/*In Seconds*/
	uint16_t BAT_Volt;			/*In "100 * V" factor*/
	uint16_t Pack_Volt;			/*In "100 * V" factor*/
	int16_t BAT_Current;		/*In "100 * A" factor*/

	uint32_t CRC_VerificationValue;

}Struct_M95P32_EEPROM_Data_Backup;

typedef struct
{
	uint16_t presentDataPageNumber;
	uint8_t presentDataSubPageNumber;
	uint16_t totalDataPageWritten;
	uint16_t pageStartNumber;
	uint16_t unUpdatedSubPagesCount;
	uint8_t EEPROM_ConnectionStatus;
	uint32_t writeAddress;
	uint32_t readAddress;

	uint16_t traversePageInitialIndex;
	uint16_t traversesubPageCount;

}Struct_M95P32_EEPROM_MetaData;

typedef struct
{
	uint16_t lastBackupPageNumber;
	uint8_t lastBackupPageNumber_CRC;
	uint8_t lastBackupPageStatus;
}Struct_M95P32_EEPROM_Config;

uint8_t checkSum(const uint8_t * ptr, uint8_t len);
uint8_t CRC8(uint8_t *ptr, uint8_t len);

void analyzeAndUpdateDataTo_M95P32_EEPROM(int32_t loopSpeed);
void M95P32_EEPROM_Initial_Setup();
void M95P32_EEPROM_Erase_All_Pages(void);

#endif /* INC_APPLICATION_HEADERS_UPDATES_M95P32_EEPROM_UPDATE_H_ */
