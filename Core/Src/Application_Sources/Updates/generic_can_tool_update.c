/*
 * generic_can_tool_update.c
 *
 *  Created on: May 21, 2024
 *      Author: Admin
 */

#include "generic_can_tool_update.h"
#include "bms_serial_can_communication_update.h"
#include "task_update.h"
#include "uart_command_update.h"
#include "eeprom_update.h"

volatile Struct_CAN_Data_Buffer CAN_DataBuffer[TOTAL_CAN_DATA_BUFFER_LENGTH];
volatile uint16_t totalDataReceived, receivedDataIndex, TransmitDataIndex;
volatile uint8_t generic_CAN_Tool_Status;
volatile uint8_t transmittBuffer[200];

/*Extern section start*/
extern FDCAN_HandleTypeDef hfdcan2;
extern UART_HandleTypeDef huart2;
extern volatile uint8_t IWDG_RelodeStaus;
extern volatile uint8_t user_UART_InputStatus;
extern volatile int32_t user_UART_InputValue;

extern volatile Struct_APP_UART_Command APP_UART_Command;

extern volatile uint8_t CAN_BaudrateSetting;
extern volatile Struct_EEPROM_Runtime_Parameter_Data EEPROM_RuntimeParameter;
/*Extern section end*/

void CAN_Speed_Task()
{
	if((APP_UART_Command.data == 1) || (CAN_BaudrateSetting == 1))
	{
		HAL_FDCAN_DeInit(&hfdcan2);
		HAL_Delay(100);
		hfdcan2.Init.NominalPrescaler = 6;
		HAL_FDCAN_Init(&hfdcan2);
		HAL_Delay(100);
		CAN_Initialization();
		printf("CAN Tool is switched to 500Kbps\r\n");

		CAN_BaudrateSetting = 1;
		runtimeParamterUpdate((Struct_EEPROM_Runtime_Parameter_Data *)&EEPROM_RuntimeParameter);
	}
	else if((APP_UART_Command.data == 2) || (CAN_BaudrateSetting == 2))
	{
		HAL_FDCAN_DeInit(&hfdcan2);
		HAL_Delay(100);
		hfdcan2.Init.NominalPrescaler = 12;
		HAL_FDCAN_Init(&hfdcan2);
		HAL_Delay(100);
		CAN_Initialization();
		printf("CAN Tool is switched to 250Kbps\r\n");

		CAN_BaudrateSetting = 2;
		runtimeParamterUpdate((Struct_EEPROM_Runtime_Parameter_Data *)&EEPROM_RuntimeParameter);
	}
	else
	{
		printf("Invalid Input..\r\n");
	}
}

void generic_CAN_ToolOperation()
{
	if(totalDataReceived != 0)
	{
		WEC_STD_Library_sprintf((char *)transmittBuffer, "T:%u,\tID:%x,\tSz:%u,\tD:, %x, %x, %x, %x, %x, %x, %x, %x\r\n", (unsigned int)CAN_DataBuffer[TransmitDataIndex].timeStamp, (unsigned int)CAN_DataBuffer[TransmitDataIndex].CAN_ID,
				(unsigned int)CAN_DataBuffer[TransmitDataIndex].datalength, CAN_DataBuffer[TransmitDataIndex].data[0], CAN_DataBuffer[TransmitDataIndex].data[1],
				CAN_DataBuffer[TransmitDataIndex].data[2], CAN_DataBuffer[TransmitDataIndex].data[3], CAN_DataBuffer[TransmitDataIndex].data[4],
				CAN_DataBuffer[TransmitDataIndex].data[5], CAN_DataBuffer[TransmitDataIndex].data[6], CAN_DataBuffer[TransmitDataIndex].data[7]);

		USART_TRANSMIT(&huart2, (uint8_t *)transmittBuffer, (uint16_t)WEC_STD_Library_strlen((const char *)transmittBuffer), HAL_MAX_DELAY);

		totalDataReceived -= (totalDataReceived > 0) ? 1 : 0;
		(TransmitDataIndex < (TOTAL_CAN_DATA_BUFFER_LENGTH - 1)) ? TransmitDataIndex++ : (TransmitDataIndex = 0);
	}
}
