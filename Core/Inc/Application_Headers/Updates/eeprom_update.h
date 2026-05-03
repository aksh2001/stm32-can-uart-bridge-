/*
 * eeprom_update.h
 *
 *  Created on: Jan 31, 2022
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_EEPROM_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_EEPROM_UPDATE_H_

#include <stdint.h>

/*EEEPROM: Emulated electronically erasable programmable read-only memory*/

#define EEEPROM_END_ADDRESS       					0x0801FFFFU
#define EEEPROM_START_ADDRESS     					0x0801F000U		//0x0801F800U
#define EEEPROM_TOTAL_SIZE        					4096U           /*BYTE*/

#define EEEPROM_PAGE_SIZE         					2048U           /*BYTE*/
#define EEEPROM_NUMBER_OF_PAGES						2U				/*NUMBER*/
#define EEEPROM_WRITE_SIZE							8				/*BYTE*/
#define EEEPROM_READ_SIZE							8				/*BYTE*/

#define EEEPROM_SOFTWARE_SUB_PAGE_SIZE				64				/*BYTE*/	/*To make compatible with ATSAML1x(0/1) controller*/

/*EEPROM
 * Section 1(Page 1) : It holds User Configuration, Configuration status and CRC.
 * Section 2(Page 2) : It holds Runtime BMS parameter updates, runtime parameter status and CRC
 */

#define EEEPROM_SEC_1								1
#define EEEPROM_SEC_2								2

/*EEPROM Section 1 start*/
#define EEEPROM_SEC_1_END							(EEEPROM_END_ADDRESS)
#define EEEPROM_SEC_1_START							0x0801F800U

#define EEEPROM_USER_CONFIG_SECTION_START     		(EEEPROM_SEC_1_START)    /*192 byte*/
#define EEEPROM_USER_CONFIG_SECTION_END       		(EEEPROM_USER_CONFIG_SECTION_START + (3 * EEEPROM_SOFTWARE_SUB_PAGE_SIZE) - 1)

#define EEEPROM_USER_CONFIG_META_DATA_SECTION_START	(EEEPROM_SEC_1_START + (EEEPROM_SOFTWARE_SUB_PAGE_SIZE * 4)) /*64 byte*/
#define EEEPROM_USER_CONFIG_META_DATA_SECTION_END	(EEEPROM_USER_CONFIG_META_DATA_SECTION_START + (EEEPROM_SOFTWARE_SUB_PAGE_SIZE * 1) - 1)

/*EEPROM Section 1 end*/

/*EEPROM Section 2 start*/
#define EEEPROM_SEC_2_END							(EEEPROM_SEC_1_START - 1)
#define EEEPROM_SEC_2_START							(EEEPROM_START_ADDRESS)

#define EEEPROM_RUNTIME_PARAM_UPDATE_SECTION_START	(EEEPROM_SEC_2_START) /*64 byte*/
#define EEEPROM_RUNTIME_PARAM_UPDATE_SECTION_END	(EEEPROM_RUNTIME_PARAM_UPDATE_SECTION_START + (EEEPROM_SOFTWARE_SUB_PAGE_SIZE * 1) - 1)

#define EEEPROM_RUNTIME_PARAM_META_DATA_SECTION_START	(EEEPROM_SEC_2_START + (EEEPROM_SOFTWARE_SUB_PAGE_SIZE * 2)) /*64 byte*/
#define EEEPROM_RUNTIME_PARAM_META_DATA_SECTION_END		(EEEPROM_RUNTIME_PARAM_META_DATA_SECTION_START + (EEEPROM_SOFTWARE_SUB_PAGE_SIZE * 1) - 1)
/*EEPROM Section 2 end*/

 typedef struct
 {
	uint32_t CAN_BaudRate;

 } Struct_EEPROM_Runtime_Parameter_Data;

 typedef struct
 {
	 uint8_t runtimeParameter_CRC8;

 } Struct_EEPROM_Runtime_Parameter_Metadata;


int16_t powerRestartParameterUpdate(Struct_EEPROM_Runtime_Parameter_Data *);

int16_t runtimeParamterUpdate(Struct_EEPROM_Runtime_Parameter_Data *);

#endif /* INC_APPLICATION_HEADERS_UPDATES_EEPROM_UPDATE_H_ */
