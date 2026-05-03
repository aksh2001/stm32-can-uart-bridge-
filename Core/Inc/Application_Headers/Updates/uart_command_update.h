/*
 * uart_command_update.h
 *
 *  Created on: Aug 28, 2024
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_UART_COMMAND_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_UART_COMMAND_UPDATE_H_

#include <stdint.h>

/*********************Macros definition Section start*********************/
/*********************UART ID Section start*********************/
/*Command & Response*/
#define COMMAND_FROM_APP_TO_CAN_TOOL		0x18010345
#define COMMAND_RESPONSE_CAN_TOOL_TO_APP	0x18010354

/*Configuration receive to BMS from application*/
#define BMS_CONFIG_RX_ID_1					0x18100005
#define BMS_CONFIG_RX_ID_2					0x18100006
#define BMS_CONFIG_RX_ID_3					0x18100007
#define BMS_CONFIG_RX_ID_4					0x18100008
#define BMS_CONFIG_RX_ID_5					0x18100009
#define BMS_CONFIG_RX_ID_6					0x1810000A
#define BMS_CONFIG_RX_ID_7					0x1810000B
#define BMS_CONFIG_RX_ID_8					0x1810000C
#define BMS_CONFIG_RX_ID_9					0x1810000D
#define BMS_CONFIG_RX_ID_10					0x1810000E
#define BMS_CONFIG_RX_ID_11					0x1810000F
#define BMS_CONFIG_RX_ID_12					0x18100010

/*Configuration transmit from BMS to application*/
#define BMS_CONFIG_TX_ID_1					0x18100105
#define BMS_CONFIG_TX_ID_2					0x18100106
#define BMS_CONFIG_TX_ID_3					0x18100107
#define BMS_CONFIG_TX_ID_4					0x18100108
#define BMS_CONFIG_TX_ID_5					0x18100109
#define BMS_CONFIG_TX_ID_6					0x1810010A
#define BMS_CONFIG_TX_ID_7					0x1810010B
#define BMS_CONFIG_TX_ID_8					0x1810010C
#define BMS_CONFIG_TX_ID_9					0x1810010D
#define BMS_CONFIG_TX_ID_10					0x1810010E
#define BMS_CONFIG_TX_ID_11					0x1810010F
#define BMS_CONFIG_TX_ID_12					0x18100110

#define BMS_CONFIG_COMMAND					0x18100020
#define BMS_CONFIG_COMMAND_RESPONSE			0x18100400

/*BMS broadcast message ID*/
#define BMS_BROADCAST_MSG_1					0x1801A1F0
#define BMS_BROADCAST_MSG_2					0x1801A1F1
#define BMS_BROADCAST_MSG_3					0x1801A1F2
#define BMS_BROADCAST_MSG_4					0x1801A1F3
#define BMS_BROADCAST_MSG_5					0x1801A1F4
#define BMS_BROADCAST_MSG_6					0x1801A1F5
#define BMS_BROADCAST_MSG_7					0x1801A1F6
#define BMS_BROADCAST_MSG_8					0x1801A1F7
#define BMS_BROADCAST_MSG_9					0x1801A1F8
#define BMS_BROADCAST_MSG_10				0x1801A1F9
#define BMS_BROADCAST_MSG_11				0x1801A1FA
#define BMS_BROADCAST_MSG_12				0x1801A1FB
#define BMS_BROADCAST_MSG_13				0x1801A1FC
#define BMS_BROADCAST_MSG_14				0x1801A1FD
#define BMS_BROADCAST_MSG_15				0x1801A1FE
#define BMS_BROADCAST_MSG_16				0x1801A1FF
#define BMS_BROADCAST_MSG_17				0x1801A200
#define BMS_BROADCAST_MSG_18				0x1801A201
#define BMS_BROADCAST_MSG_19				0x1801A202
#define BMS_BROADCAST_MSG_20				0x1801A203
#define BMS_BROADCAST_MSG_21				0x1801A204
#define BMS_BROADCAST_MSG_22				0x1801A205
/*********************UART ID Section end*********************/

#define UART_RX_BUFFER_SIZE 				100
/*********************Macros definition Section end*********************/

/*********************Enum definition Section start*********************/
/*********************APP command Section start*********************/
typedef enum
{
	APP_CMD_NO_ACTION,
	APP_CMD_FIRMWARE_UPDATE, 					/*1*/
	APP_CMD_BMS_RESTART,						/*2*/
	APP_CMD_BMS_SHUTDOWN,						/*3*/
	APP_CMD_SOC_UPDATE,							/*4*/
	APP_CMD_CURRENT_CALIBRATION,				/*5*/
	APP_CMD_CYCLE_COUNT_UPDATE,					/*6*/
	APP_CMD_LOCAL_STORAGE_OPERATION,			/*7*/
	APP_CMD_BMS_SERIAL_NUMBER,					/*8*/
	APP_CMD_INPUT_SIGNAL_CONTROL,				/*9*/
	APP_CMD_USER_CONFIG_ERASE,					/*10*/
	APP_CMD_CAN_COMMUNICATION_SPEED,			/*11*/
	APP_CMD_GENERIC_CAN_TOOL,					/*12*/
	APP_CMD_BMS_CONFIGURATION_UPDATE,			/*13*/
	APP_CMD_BMS_DATA_FRAME,						/*14*/
	APP_CMD_LIVE_DATA_LOG,						/*15*/
	APP_CMD_CAPACITY_TEST_MODE,					/*16*/

}Enum_APP_Commands;
/*********************APP command Section end*********************/

/*********************APP sub-command Section start*********************/
typedef enum
{
	APP_SUB_CMD_IDLE,
	APP_SUB_CMD_ACTUAL_CURRENT,
	APP_SUB_CMD_BMS_READ_CURRENT
}Enum_APP_SubCommand_CURRENT_CALIBRATION;

typedef enum
{
	APP_SUB_CMD_CHECK_AVAILABLE_DAYS = 1,
	APP_SUB_CMD_SPECIFIC_DAY_DATA,
	APP_SUB_CMD_MULTIPLE_DAY_DATA,
	APP_SUB_CMD_EEPROM_DATA_ERASE
}Enum_APP_SubCommand_LOCAL_STORAGE_OPERATION;

typedef enum
{
	APP_SUB_CMD_IGNITION_CONTROL = 1,
	APP_SUB_CMD_CHARGE_DETECT_CONTROL,
}Enum_APP_SubCommand_INPUT_SIGNAL_CONTROL;

typedef enum
{
	APP_SUB_CMD_IDLE_FRAME,
	APP_SUB_CMD_STD_FRAME,
	APP_SUB_CMD_ASCII_FRAME,
}Enum_APP_SubCommand_BMS_DATA_FRAME;
/*********************APP sub-command Section start*********************/

typedef enum
{
	APP_CMD_ACK,
	APP_CMD_NACK
}Enum_APP_CMD_Response;

typedef enum
{
	APP_CMD_OK,
	APP_CMD_UNKNOWN_CMD,
	APP_CMD_BMS_ACK_TIMEOUT,
	APP_CMD_BMS_NACK,
	APP_CMD_TASK_UNDER_PROCESS,
	APP_CMD_WRONG_DATA
}Enum_APP_CMD_Failure_Cause;
/*********************Enum definition Section end*********************/

/*********************APP struct Section start*********************/
typedef struct
{
	uint32_t address;
	uint8_t command;
	uint8_t subCommand;
	int32_t data;

	uint8_t dataStatus;
	int32_t timeoutAccumulator;
}Struct_APP_UART_Command;

typedef struct
{
	uint32_t address;
	uint8_t response;
	uint8_t failureCause;
	int32_t data;

	uint8_t dataStatus;
}Struct_APP_UART_Command_Response;

typedef struct
{
	uint32_t address;
	uint8_t data[8];
	uint8_t dataStatus;
	int32_t timeoutAccumulator;
}Struct_APP_UART_Generic_Frame;
/*********************APP struct Section end*********************/

/*********************function declaration Section start*********************/
uint8_t APP_UART_Tx_Data(Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Tx_Frame);
uint8_t APP_UART_CommandResponse(Struct_APP_UART_Command_Response UART_Command_Response);
uint8_t APP_UART_FrameAnalyze(int32_t loopSpeed);
uint8_t BMS_ConfigParameterUpdate(int32_t loopSpeed);

void USB_CDC_Generic_Rx_DataFilter(void);
/*********************function declaration Section end*********************/

#endif /* INC_APPLICATION_HEADERS_UPDATES_UART_COMMAND_UPDATE_H_ */
