/*
 * task_update.h
 *
 *  Created on: Jan 4, 2023
 *      Author: Admin
 */

#ifndef SRC_APPLICATION_SOURCES_UPDATES_TASK_UPDATE_H_
#define SRC_APPLICATION_SOURCES_UPDATES_TASK_UPDATE_H_

#include <stdio.h>

#include "main.h"
#include "wec_std_library.h"
#include "board_defines.h"
#include "peripherals.h"

#include "bms_serial_can_communication_update.h"
#include "eeprom_update.h"

#include "sd_card_update.h"
#include "ota_update.h"

typedef enum
{
	TOOL_IDLE,
	TOOL_GENERIC_CAN_TOOL,
	TOOL_STD_DATA_FRAME,
	TOOL_ASCII_DATA_FRAME,
	TOOL_BMS_CONFIG_UPDATE_MODE,
	TOOL_BMS_LIVE_DATA_LOG
}Enum_CAN_Tool_Present_Operation;

void transmit_SOC(uint8_t SOC);
void SOC_UpdateTask(void);

void firmwareUpdateTask(void);
void currentCalibrationTask(void);
void cycleCountUpdateTask(void);
void BMS_Unique_ID_Update(void);
void BMS_InputSignalStatusUpdate(void);
void BMS_UserControlOperation(void);

void get_CC_Gain(void);
void set_CC_Gain(float new_CC_Gain);
void cycleCount_CAN_FrameTransmit(uint32_t cycleCount);

void logLiveData();

void taskScheduleAndUpdate(int32_t loopSpeed);

#endif /* SRC_APPLICATION_SOURCES_UPDATES_TASK_UPDATE_H_ */
