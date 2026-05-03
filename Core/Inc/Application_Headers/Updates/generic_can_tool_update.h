/*
 * generic_can_tool_update.h
 *
 *  Created on: May 21, 2024
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_GENERIC_CAN_TOOL_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_GENERIC_CAN_TOOL_UPDATE_H_

#include <stdint.h>

#define TOTAL_CAN_DATA_BUFFER_LENGTH	60

typedef struct
{
	uint32_t CAN_ID;
	uint8_t data[8];
	uint32_t timeStamp;
	uint8_t datalength;
}Struct_CAN_Data_Buffer;


void generic_CAN_Tool_Operation();
void generic_CAN_ToolOperation();
void CAN_Speed_Task();
#endif /* INC_APPLICATION_HEADERS_UPDATES_GENERIC_CAN_TOOL_UPDATE_H_ */
