/*
 * uart_command_update.c
 *
 *  Created on: Aug 28, 2024
 *      Author: Admin
 */

#include "bms_config.h"
#include "board_defines.h"
#include "user_config_update_through_uart.h"
#include "bms_serial_can_communication_update.h"
#include "uart_command_update.h"
#include "task_update.h"

/*********************Generic frame variable declaration section start*********************/
static uint8_t localBuffer[50];

volatile Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Tx_Frame = {
		.timeoutAccumulator = -1
};
volatile Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Rx_Frame = {
		.timeoutAccumulator = -1
};

volatile Struct_APP_UART_Command APP_UART_Command = {
		.timeoutAccumulator = -1
};
volatile Struct_APP_UART_Command_Response APP_UART_Command_Response;

volatile uint8_t UART_CommandRequestTransitStatus = 0;

volatile uint8_t USB_CDC_Rx_Data[UART_RX_BUFFER_SIZE];
volatile uint32_t USB_CDC_Rx_DataLength;
volatile uint8_t USB_CDC_Rx_DataStatus;
volatile uint8_t USB_CommandRequestTransitStatus = 0;
/*********************Generic frame variable declaration section end*********************/

/*********************command & sub-command variable declaration section start*********************/
volatile Enum_APP_Commands AppCommands;
volatile Enum_APP_SubCommand_CURRENT_CALIBRATION AppSubCommandCurrentCalibration;
volatile Enum_APP_SubCommand_LOCAL_STORAGE_OPERATION AppSubCommandLocalStorageOperation;
volatile Enum_APP_SubCommand_INPUT_SIGNAL_CONTROL AppSubCommandInputSignalControl;
volatile Enum_APP_SubCommand_BMS_DATA_FRAME AppSubcommand_BMS_DataFrame;
/*********************command & sub-command variable declaration section end*********************/

/*********************extern variables section start*********************/
extern UART_HandleTypeDef huart2;
extern volatile Enum_CAN_Tool_Present_Operation toolPresentOperation;

extern volatile FDCAN_TxHeaderTypeDef TxHeader;
extern FDCAN_HandleTypeDef * HAL_CAN;

/******************Boot loader section start*******************/
extern volatile uint8_t USART_Bootloader_RX_Buffer[UART_RX_BUFFER_SIZE];
extern volatile uint16_t USART_Bootloader_RX_Counter;
extern volatile int8_t bootloaderFrameStartingIndex;
extern volatile uint32_t receiveAddress;
extern volatile uint8_t bootloaderModeRequest;
/******************Boot loader section end*******************/

extern volatile Struct_RTC_Data_From_SerialPort RTC_DataFromSerialPort;
/*********************extern variables section end*********************/

/*********************function definition section start*********************/
uint8_t APP_UART_Tx_Data(Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Tx_Frame)
{
	localBuffer[0] 	= '<';
	localBuffer[1] 	=  '+';
	localBuffer[2] 	= (Struct_APP_UART_Generic_Tx_Frame.address >> 0) & 0xFF;
	localBuffer[3] 	= (Struct_APP_UART_Generic_Tx_Frame.address >> 8) & 0xFF;
	localBuffer[4] 	= (Struct_APP_UART_Generic_Tx_Frame.address >> 16) & 0xFF;
	localBuffer[5] 	= (Struct_APP_UART_Generic_Tx_Frame.address >> 24) & 0xFF;
	localBuffer[6] 	= Struct_APP_UART_Generic_Tx_Frame.data[0];
	localBuffer[7] 	= Struct_APP_UART_Generic_Tx_Frame.data[1];
	localBuffer[8] 	= Struct_APP_UART_Generic_Tx_Frame.data[2];
	localBuffer[9] 	= Struct_APP_UART_Generic_Tx_Frame.data[3];
	localBuffer[10] = Struct_APP_UART_Generic_Tx_Frame.data[4];
	localBuffer[11] = Struct_APP_UART_Generic_Tx_Frame.data[5];
	localBuffer[12] = Struct_APP_UART_Generic_Tx_Frame.data[6];
	localBuffer[13] = Struct_APP_UART_Generic_Tx_Frame.data[7];
	localBuffer[14] = '\r';
	localBuffer[15] = '\n';

	USART_TRANSMIT(&huart2, (uint8_t *)localBuffer, (uint16_t)16, HAL_MAX_DELAY);

	return 0;
}

uint8_t APP_UART_CommandResponse(Struct_APP_UART_Command_Response UART_Command_Response)
{
	localBuffer[0] 	= '<';
	localBuffer[1] 	=  '+';
	localBuffer[2] 	= (UART_Command_Response.address >> 0) & 0xFF;
	localBuffer[3] 	= (UART_Command_Response.address >> 8) & 0xFF;
	localBuffer[4] 	= (UART_Command_Response.address >> 16) & 0xFF;
	localBuffer[5] 	= (UART_Command_Response.address >> 24) & 0xFF;
	localBuffer[6] 	= UART_Command_Response.response;
	localBuffer[7] 	= UART_Command_Response.failureCause;
	localBuffer[8] 	= 0;	/*Reserved*/
	localBuffer[9] 	= 0;	/*Reserved*/
	localBuffer[10] = (UART_Command_Response.data >> 0) & 0xFF;
	localBuffer[11] = (UART_Command_Response.data >> 8) & 0xFF;
	localBuffer[12] = (UART_Command_Response.data >> 16) & 0xFF;
	localBuffer[13] = (UART_Command_Response.data >> 24) & 0xFF;
	localBuffer[14] = '\r';
	localBuffer[15] = '\n';

	USART_TRANSMIT(&huart2, (uint8_t *)localBuffer, (uint16_t)16, HAL_MAX_DELAY);

	return 0;
}

uint8_t APP_UART_CommandProcess(int32_t loopSpeed)
{
	switch(APP_UART_Command.command)
	{
		case APP_CMD_FIRMWARE_UPDATE:
			AppCommands = APP_CMD_FIRMWARE_UPDATE;
			break;

		case APP_CMD_BMS_RESTART:
			AppCommands = APP_CMD_BMS_RESTART;
			break;

		case APP_CMD_BMS_SHUTDOWN:
			AppCommands = APP_CMD_BMS_SHUTDOWN;
			break;

		case APP_CMD_SOC_UPDATE:
			AppCommands = APP_CMD_SOC_UPDATE;
			break;

		case APP_CMD_CURRENT_CALIBRATION:
			AppCommands = APP_CMD_CURRENT_CALIBRATION;
			AppSubCommandCurrentCalibration = APP_UART_Command.subCommand;

			if(AppSubCommandCurrentCalibration > APP_SUB_CMD_BMS_READ_CURRENT)
			{
				APP_UART_Command_Response.response 		= APP_CMD_NACK;
				APP_UART_Command_Response.failureCause	= APP_CMD_UNKNOWN_CMD;
				APP_UART_Command_Response.dataStatus 	= 1;
			}
			break;

		case APP_CMD_CYCLE_COUNT_UPDATE:
			AppCommands = APP_CMD_CYCLE_COUNT_UPDATE;
			break;

		case APP_CMD_LOCAL_STORAGE_OPERATION:
			AppCommands = APP_CMD_LOCAL_STORAGE_OPERATION;
			AppSubCommandLocalStorageOperation = APP_UART_Command.subCommand;

			if(AppSubCommandLocalStorageOperation > APP_SUB_CMD_EEPROM_DATA_ERASE)
			{
				APP_UART_Command_Response.response 		= APP_CMD_NACK;
				APP_UART_Command_Response.failureCause	= APP_CMD_UNKNOWN_CMD;
				APP_UART_Command_Response.dataStatus 	= 1;
			}
			break;

		case APP_CMD_BMS_SERIAL_NUMBER:
			AppCommands = APP_CMD_BMS_SERIAL_NUMBER;
			break;

		case APP_CMD_INPUT_SIGNAL_CONTROL:
			AppCommands = APP_CMD_INPUT_SIGNAL_CONTROL;
			AppSubCommandInputSignalControl = APP_UART_Command.subCommand;

			if(AppSubCommandInputSignalControl > APP_SUB_CMD_CHARGE_DETECT_CONTROL)
			{
				APP_UART_Command_Response.response 		= APP_CMD_NACK;
				APP_UART_Command_Response.failureCause	= APP_CMD_UNKNOWN_CMD;
				APP_UART_Command_Response.dataStatus 	= 1;
			}
			break;

		case APP_CMD_USER_CONFIG_ERASE:
			AppCommands = APP_CMD_USER_CONFIG_ERASE;
			break;

		case APP_CMD_CAN_COMMUNICATION_SPEED:
			AppCommands = APP_CMD_CAN_COMMUNICATION_SPEED;
			break;

		case APP_CMD_GENERIC_CAN_TOOL:
			AppCommands = APP_CMD_GENERIC_CAN_TOOL;
			break;

		case APP_CMD_BMS_CONFIGURATION_UPDATE:
			AppCommands = APP_CMD_BMS_CONFIGURATION_UPDATE;
			break;

		case APP_CMD_BMS_DATA_FRAME:
			AppCommands = APP_CMD_BMS_DATA_FRAME;
			AppSubcommand_BMS_DataFrame = APP_UART_Command.subCommand;

			if(AppSubcommand_BMS_DataFrame > APP_SUB_CMD_ASCII_FRAME)
			{
				APP_UART_Command_Response.response 		= APP_CMD_NACK;
				APP_UART_Command_Response.failureCause	= APP_CMD_UNKNOWN_CMD;
				APP_UART_Command_Response.dataStatus 	= 1;
			}
			break;

		case APP_CMD_LIVE_DATA_LOG:
			AppCommands = APP_CMD_LIVE_DATA_LOG;
			break;

		case APP_CMD_CAPACITY_TEST_MODE:
			AppCommands = APP_CMD_CAPACITY_TEST_MODE;
			break;

		default:
			APP_UART_Command_Response.response 		= APP_CMD_NACK;
			APP_UART_Command_Response.failureCause	= APP_CMD_UNKNOWN_CMD;
			APP_UART_Command_Response.dataStatus 	= 1;
	}

	/*Response section*/
	APP_UART_Command.timeoutAccumulator += (APP_UART_Command.timeoutAccumulator == -1) ? 1 : 100;

	if(APP_UART_Command.timeoutAccumulator >= APP_COMMAND_PROCESS_TIMEOUT)
	{
		APP_UART_Command_Response.response 		= APP_CMD_NACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_BMS_ACK_TIMEOUT;
		APP_UART_Command_Response.dataStatus 	= 1;
	}

	if(APP_UART_Command_Response.dataStatus == 1)
	{
		APP_UART_Command_Response.address 			= COMMAND_RESPONSE_CAN_TOOL_TO_APP;

		APP_UART_CommandResponse(APP_UART_Command_Response);

		APP_UART_Command.timeoutAccumulator = -1;
		APP_UART_Command.dataStatus			= 0;

		APP_UART_Command_Response.address		= 0;
		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.data			= 0;
		APP_UART_Command_Response.dataStatus 	= 0;

		Struct_APP_UART_Generic_Rx_Frame.address		= 0;
		Struct_APP_UART_Generic_Rx_Frame.dataStatus		= 0;
		Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator = -1;

		AppCommands 							= APP_CMD_NO_ACTION;
		AppSubCommandCurrentCalibration 		= APP_SUB_CMD_IDLE;
		AppSubCommandLocalStorageOperation 		= APP_SUB_CMD_IDLE;
		AppSubCommandInputSignalControl			= APP_SUB_CMD_IDLE;
		AppSubcommand_BMS_DataFrame				= APP_SUB_CMD_IDLE;
	}
	else
	{
		APP_UART_Command_Response.address 			= COMMAND_RESPONSE_CAN_TOOL_TO_APP;
		APP_UART_Command_Response.response 			= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause		= APP_CMD_TASK_UNDER_PROCESS;

		APP_UART_CommandResponse(APP_UART_Command_Response);
	}

	return 0;
}

void send_Generic_Tx_Command_To_CAN(Struct_APP_UART_Generic_Frame UART_Generic_Rx_Frame)
{
	uint8_t CAN_Tx_Data[CLIENT_DATA_LENGTH];

	WEC_STD_Library_memcpy(CAN_Tx_Data, UART_Generic_Rx_Frame.data, 8);

	TxHeader.Identifier = UART_Generic_Rx_Frame.address;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);
}

uint8_t APP_UART_FrameAnalyze(int32_t loopSpeed)
{
	if(UART_CommandRequestTransitStatus == 2)
	{
		UART_CommandRequestTransitStatus = 0;
	}
	/*Process Application Command to CAN Tool*/
	if((UART_CommandRequestTransitStatus == 0) && (Struct_APP_UART_Generic_Rx_Frame.dataStatus == 1) && (Struct_APP_UART_Generic_Rx_Frame.address == COMMAND_FROM_APP_TO_CAN_TOOL))
	{
		APP_UART_Command.dataStatus = 1;
		APP_UART_Command.address	= Struct_APP_UART_Generic_Rx_Frame.address;
		APP_UART_Command.command	= Struct_APP_UART_Generic_Rx_Frame.data[0];
		APP_UART_Command.subCommand	= Struct_APP_UART_Generic_Rx_Frame.data[1];
		APP_UART_Command.data		= ((int32_t)Struct_APP_UART_Generic_Rx_Frame.data[4] << 0) | ((int32_t)Struct_APP_UART_Generic_Rx_Frame.data[5] << 8) |
				((int32_t)Struct_APP_UART_Generic_Rx_Frame.data[6] << 16) | ((int32_t)Struct_APP_UART_Generic_Rx_Frame.data[7] << 24);
		APP_UART_Command.timeoutAccumulator = -1;

		APP_UART_CommandProcess(loopSpeed);
	}
	else if((UART_CommandRequestTransitStatus == 0) && (Struct_APP_UART_Generic_Rx_Frame.dataStatus == 1) && ((toolPresentOperation == TOOL_IDLE) || (toolPresentOperation == TOOL_GENERIC_CAN_TOOL)))
	{
		if(Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator == -1)
		{
			send_Generic_Tx_Command_To_CAN(Struct_APP_UART_Generic_Rx_Frame);

			Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator = -1;
			Struct_APP_UART_Generic_Rx_Frame.dataStatus = 0;
		}
	}
	else if((UART_CommandRequestTransitStatus == 0) && (Struct_APP_UART_Generic_Rx_Frame.dataStatus == 1) && (toolPresentOperation == TOOL_BMS_CONFIG_UPDATE_MODE))
	{
		;/*In config update mode, no need to clear the flag, as it will be handled by its own function*/
	}
	else if((UART_CommandRequestTransitStatus == 0) && (Struct_APP_UART_Generic_Rx_Frame.dataStatus == 1))
	{
		Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator = -1;
		Struct_APP_UART_Generic_Rx_Frame.dataStatus = 0;
	}


	return 0;
}

void USB_CDC_Generic_Rx_DataFilter(void)
{
	static uint32_t count = 0;
	uint32_t count_2 = 0;
	uint8_t frameFilterFlag = 0;

	if(USB_CDC_Rx_DataStatus > 0)
	{
		for(count_2 = 0; count < USB_CDC_Rx_DataLength; count++, count_2++)
		{
			USART_Bootloader_RX_Buffer[USART_Bootloader_RX_Counter] = USB_CDC_Rx_Data[count];

			if( (USART_Bootloader_RX_Counter >= 1) && (USART_Bootloader_RX_Buffer[USART_Bootloader_RX_Counter - 1] == OTA_UART_FRAME_SOF_BYTE_0) &&
					(USART_Bootloader_RX_Buffer[USART_Bootloader_RX_Counter] == OTA_UART_FRAME_SOF_BYTE_1))
			{
				bootloaderFrameStartingIndex = USART_Bootloader_RX_Counter - 1;
			}

			if((bootloaderFrameStartingIndex != -1) && (((USART_Bootloader_RX_Counter + 1) - bootloaderFrameStartingIndex) == OTA_UART_FRAME_TOTAL_BYTE) &&
					(USART_Bootloader_RX_Buffer[USART_Bootloader_RX_Counter - 1] == OTA_UART_FRAME_EOF_BYTE_14) && (USART_Bootloader_RX_Buffer[USART_Bootloader_RX_Counter] == OTA_UART_FRAME_EOF_BYTE_15))
			{
				/*Collect data*/
				receiveAddress = ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 5] << 24) | ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 4] << 16) |
						((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 3] << 8) | ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 2] << 0);

				if(receiveAddress == OTA_SLAVE_STATUS_ID)
				{
					bootloaderModeRequest = 1;
				}
				else if((receiveAddress == RTC_DATE_UPDATE_IDE) || ((receiveAddress == 0) && (USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 5] == 0)))
				{
					RTC_DataFromSerialPort.year 	= ((uint16_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 1] << 8) | USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 0];
					RTC_DataFromSerialPort.month	= USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 2];
					RTC_DataFromSerialPort.date		= USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 3];
					RTC_DataFromSerialPort.weekDay	= USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 4];

					RTC_DataFromSerialPort.dateUpdateStatus = 1;
				}
				else if((receiveAddress == RTC_TIME_UPDATE_IDE) || ((receiveAddress == 0) && (USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 5] != 0)))
				{
					RTC_DataFromSerialPort.hour			= USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 0];
					RTC_DataFromSerialPort.minutes		= USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 1];
					RTC_DataFromSerialPort.seconds		= USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 2];
					RTC_DataFromSerialPort.mSeconds 	= ((uint16_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 4] << 8) | USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 3];
					RTC_DataFromSerialPort.Hour_Format 	= USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 5];

					RTC_DataFromSerialPort.timeUpdateStatus = 1;
				}
				else
				{
					/*Generic UART Frame filter, if previous data is under process, then do not accept the new command*/
					if(Struct_APP_UART_Generic_Rx_Frame.dataStatus == 0)
					{
						UART_CommandRequestTransitStatus = 1;

						Struct_APP_UART_Generic_Rx_Frame.address 			= receiveAddress;
						Struct_APP_UART_Generic_Rx_Frame.data[0] 			= ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 0] << 0);
						Struct_APP_UART_Generic_Rx_Frame.data[1] 			= ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 1] << 0);
						Struct_APP_UART_Generic_Rx_Frame.data[2] 			= ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 2] << 0);
						Struct_APP_UART_Generic_Rx_Frame.data[3] 			= ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 3] << 0);
						Struct_APP_UART_Generic_Rx_Frame.data[4] 			= ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 4] << 0);
						Struct_APP_UART_Generic_Rx_Frame.data[5] 			= ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 5] << 0);
						Struct_APP_UART_Generic_Rx_Frame.data[6] 			= ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 6] << 0);
						Struct_APP_UART_Generic_Rx_Frame.data[7] 			= ((uint32_t)USART_Bootloader_RX_Buffer[bootloaderFrameStartingIndex + 6 + 7] << 0);
						Struct_APP_UART_Generic_Rx_Frame.dataStatus 		= 1;
						Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator = -1;

						UART_CommandRequestTransitStatus = 2;
					}
				}
				bootloaderFrameStartingIndex = -1;
				USART_Bootloader_RX_Counter = 0;
				USART_Bootloader_RX_Buffer[USART_Bootloader_RX_Counter - 1] = 0;	/*Clear \r & \n*/
				USART_Bootloader_RX_Buffer[USART_Bootloader_RX_Counter] 	= 0;

				frameFilterFlag = 1;
				break;
			}
			else if(USART_Bootloader_RX_Counter >= (UART_RX_BUFFER_SIZE - 1))
			{
				bootloaderFrameStartingIndex = -1;
				USART_Bootloader_RX_Counter = 0;
			}
			else if(USART_Bootloader_RX_Counter < (UART_RX_BUFFER_SIZE - 1))
			{
				USART_Bootloader_RX_Counter++;
			}
		}

		/*Clearing the buffer*/
		WEC_STD_Library_memset((void *)&USB_CDC_Rx_Data[count - count_2], 0, (count_2 + 1));

		if(frameFilterFlag == 1)
		{
			count++;
		}

		if(count >= USB_CDC_Rx_DataLength)
		{
			count = 0;
			USB_CDC_Rx_DataLength = 0;
		}

		USB_CDC_Rx_DataStatus -= 1;
	}
}
/*********************function definition section end*********************/
