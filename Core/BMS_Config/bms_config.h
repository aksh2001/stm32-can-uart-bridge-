/*
 * bms_config.h
 *
 *  Created on: 14-Aug-2021
 *      Author: Admin
 *
 */

#ifndef BMS_CONFIG_H_
#define BMS_CONFIG_H_

/******************BMS Version Info******************/
#define BMS_SW_VERSION_MAJOR					4				/*1 Byte*/
#define BMS_SW_VERSION_MINOR					5				/*1 Byte*/
#define BMS_SW_VERSION_PATCH					3				/*2 Byte*/	/*Bug Fix Count*/
#define BMS_SW_VERSION_FEATURE					10				/*1 Byte*/
#define BMS_SW_VERSION_STATUS					'S'				/*1 Byte*/	/*s: Stable, D: Developing Stage*/

#define TASK_LOOP_SPEED							1000				/*In mSec*/
#define APP_COMMAND_PROCESS_TIMEOUT				20000			/*In mSec*/

/*****************SD Card related Macros***************/
#define SD_CARD_RETRY_DELAY						10000	/*In mSec*/

#define FEATURE_ENABLE                     		1
#define FEATURE_DISABLE                    		0

#define M95P32_EEPROM_FEATURE_STATUS			FEATURE_DISABLE//FEATURE_ENABLE//
#define M95P32_EEPROM_DATA_UPDATE_INTERVAL		90000	/*In mSec*/

#define CAN_PROTOCOL_FEATURE_STATUS				FEATURE_ENABLE
#define MICRO_SD_CARD_FEATURE_STATUS			FEATURE_ENABLE
#define USB_SERIAL_COM_PORT_FEATURE				FEATURE_DISABLE//FEATURE_ENABLE
#define CAN_TOOL_HW_TEST_FEATURE				FEATURE_DISABLE//FEATURE_ENABLE

#endif /* BMS_CONFIG_H_ */
