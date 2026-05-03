/*
 * user_command_process_update.c
 *
 *  Created on: Feb 1, 2022
 *      Author: Admin
 */

#include "bms_config.h"
#include "board_defines.h"
#include "sd_card_update.h"
#include "user_config_update_through_uart.h"
#include "bms_serial_can_communication_update.h"
#include "uart_command_update.h"

int16_t check_CAN_StatusUsingDirtydelay(uint32_t loopCounts, uint32_t waitCounts);
int16_t sendConfigurationData(void);

volatile Struct_EEPROM_User_Config_Data tempUserConfig;
volatile Struct_EEPROM_User_Config_Data userConfig;

static volatile uint8_t USART_Command_TX_Buffer[17];

static uint8_t CAN_Tx_Data[CLIENT_DATA_LENGTH];

/*********************extern variables section start*********************/
extern UART_HandleTypeDef huart2;
//extern volatile uint8_t USART_Command_RX_Buffer[40];
//extern volatile uint16_t USART_RX_Counter;
extern FDCAN_HandleTypeDef * HAL_CAN;
extern volatile FDCAN_TxHeaderTypeDef TxHeader;

extern volatile uint8_t commandResponseStatusFrom_BMS, commandResponseValueFrom_BMS, commandResponseAddress, commandResponseFrameNumber;

extern volatile Struct_Webber_CAN_Config_Frame Webber_CAN_ConfigFrame;
extern volatile uint8_t Webber_CAN_ConfigFrameStatus;

extern volatile uint8_t commandResponseStatusFrom_BMS, commandResponseValueFrom_BMS, commandResponseAddress, commandResponseFrameNumber;
extern volatile Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Tx_Frame;
extern volatile Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Rx_Frame;
/*********************extern variables section end*********************/

void delay(volatile uint32_t counter)
{
	while(counter != 0)
	{
		counter --;
	}
}

int16_t sendConfigurationData(void)
{
    /*Config parameter frame 1*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_1;
    Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.numberOfCell;
    Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.bms_Ah_Capacity & 0xFF);
    Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.bms_Ah_Capacity >> 8);
    Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.COV_Threshold & 0xFF);
    Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_ConfigFrame.COV_Threshold >> 8);
    Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.COV_TriggerDelay;
    Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.COV_RecoveryThreshold & 0xFF);
    Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_ConfigFrame.COV_RecoveryThreshold >> 8);
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 2*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_2;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.COV_RecoveryDelay & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.COV_RecoveryDelay >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.CUV_Threshold & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.CUV_Threshold >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.CUV_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.CUV_RecoveryThreshold & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.CUV_RecoveryThreshold >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.totalTemperatureSensor;
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 3*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_3;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.cellDeepDischargeThreshold & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.cellDeepDischargeThreshold >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.reserveByte_1[0];	/*Reserved*/
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.reserveByte_1[1];	/*Reserved*/
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.reserveByte_1[2];	/*Reserved*/
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.chargeTerminationMinCellThreshold & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.chargeTerminationMinCellThreshold >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.OCC_1_TriggerDelay;
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 4*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_4;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.chargeTerminationCurrent & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.chargeTerminationCurrent >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.OTC_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.OTC_RecoveryThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.OTC_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.OTD_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_ConfigFrame.OTD_RecoveryThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.OTD_TriggerDelay;
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 5*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_5;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.OTM_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_ConfigFrame.OTM_RecoveryThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.OTM_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.UTC_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.UTC_RecoveryThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.UTC_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_ConfigFrame.highTempFaultRecoveryThr;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.temperatureSensorMaxIgnore;
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 6*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_6;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.UTD_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_ConfigFrame.UTD_RecoveryThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.UTD_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.faultRecoveryDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_ConfigFrame.SOV_Threshold & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.SOV_Threshold >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.SUV_Threshold & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_ConfigFrame.SUV_Threshold >> 8);
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 7*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_7;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.CB_maxVoltThreshold & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.CB_maxVoltThreshold >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.CB_minVoltThreshold & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.CB_minVoltThreshold >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.CB_startDelta;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.CB_stopDelta;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_ConfigFrame.CB_balancingON_Time;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.CB_balancingOFF_Time;
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 8*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_8;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.thermalRunawayMaxTempThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_ConfigFrame.thermalRunaway_dT_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.thermalRunawayTriggerDelay & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.thermalRunawayTriggerDelay >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.highTempFaultThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.highTempFaultTriggerDelay & 0xFF);
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.highTempFaultTriggerDelay >> 8);
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.thermalRunawayRecoveryThreshold;
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 9*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_9;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = ((int32_t)Webber_CAN_ConfigFrame.currentGain >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = ((int32_t)Webber_CAN_ConfigFrame.currentGain >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = ((int32_t)Webber_CAN_ConfigFrame.currentGain >> 16) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = ((int32_t)Webber_CAN_ConfigFrame.currentGain >> 24) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.reserveByte_2[0];
	Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.reserveByte_2[1];
	Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_ConfigFrame.reserveByte_2[2];
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.reserveByte_2[3];
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 10*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_10;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.POV_Threshold & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.POV_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.POV_RecoveryThreshold & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.POV_RecoveryThreshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.PUV_Threshold & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.PUV_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_ConfigFrame.PUV_RecoveryThreshold & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_ConfigFrame.PUV_RecoveryThreshold >> 8) & 0xFF;
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 11*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_11;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.reserveByte_3[0];
	Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_ConfigFrame.reserveByte_3[1];
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.reserveByte_3[2];
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.reserveByte_3[3];
	Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_ConfigFrame.BMS_ConfigCount >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.BMS_ConfigCount >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_ConfigFrame.reserveByte_3[4];
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.reserveByte_3[5];
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    /*Config parameter frame 12*/
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_12;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.OCD_1_Threshold) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.OCD_1_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.OCD_1_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.OCD_2_Threshold & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_ConfigFrame.OCD_2_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.OCC_2_Threshold & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.OCC_2_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.OCC_1_Threshold;
    APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
    HAL_Delay(10);

    return 0;
}

void sendConfigFrameTo_BMS_Through_CAN(uint32_t CAN_IDE, uint8_t data[])
{
	/*1st frame is sent i.e. indexNumber @0x01*/
	CAN_Tx_Data[0] = data[0];
	CAN_Tx_Data[1] = data[1];
	CAN_Tx_Data[2] = data[2];
	CAN_Tx_Data[3] = data[3];
	CAN_Tx_Data[4] = data[4];
	CAN_Tx_Data[5] = data[5];
	CAN_Tx_Data[6] = data[6];
	CAN_Tx_Data[7] = data[7];

	TxHeader.Identifier = CAN_IDE;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);
}

uint8_t BMS_ConfigParameterUpdate(int32_t loopSpeed)
{
	/*App Command Process*/
	if((Struct_APP_UART_Generic_Rx_Frame.dataStatus == 1) && ((Struct_APP_UART_Generic_Rx_Frame.address == BMS_CONFIG_COMMAND) ||
			((Struct_APP_UART_Generic_Rx_Frame.address >= BMS_CONFIG_RX_ID_1) && (Struct_APP_UART_Generic_Rx_Frame.address <= BMS_CONFIG_RX_ID_12) )))
	{
		if(Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator == -1)
		{
			sendConfigFrameTo_BMS_Through_CAN((uint32_t)Struct_APP_UART_Generic_Rx_Frame.address, (uint8_t *)Struct_APP_UART_Generic_Rx_Frame.data);
		}

		if((Struct_APP_UART_Generic_Rx_Frame.data[0] == 4) && (Webber_CAN_ConfigFrameStatus == 1))
		{
			sendConfigurationData();
			Webber_CAN_ConfigFrameStatus = 0;
		}
	}

	/*Timeout Process*/
	if(Struct_APP_UART_Generic_Rx_Frame.dataStatus == 1)
	{
		Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator += (Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator == -1) ? 1 : loopSpeed;

		if(Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator >= APP_COMMAND_PROCESS_TIMEOUT)
		{
			Struct_APP_UART_Generic_Tx_Frame.address	= BMS_CONFIG_COMMAND_RESPONSE;
			Struct_APP_UART_Generic_Tx_Frame.data[0]	= 2;
			Struct_APP_UART_Generic_Tx_Frame.data[1]	= 0;
			Struct_APP_UART_Generic_Tx_Frame.data[2]	= 0;
			Struct_APP_UART_Generic_Tx_Frame.data[3]	= 0;
			Struct_APP_UART_Generic_Tx_Frame.data[4]	= 0;
			Struct_APP_UART_Generic_Tx_Frame.data[5]	= 0;
			Struct_APP_UART_Generic_Tx_Frame.data[6]	= 0;
			Struct_APP_UART_Generic_Tx_Frame.data[7]	= 0;

			Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator = -1;

			Struct_APP_UART_Generic_Tx_Frame.dataStatus = 1;
		}
	}

	/*BMS Response Process*/
	if(commandResponseStatusFrom_BMS == 1)
	{
		Struct_APP_UART_Generic_Tx_Frame.address	= BMS_CONFIG_COMMAND_RESPONSE;
		Struct_APP_UART_Generic_Tx_Frame.data[0]	= commandResponseValueFrom_BMS;
		Struct_APP_UART_Generic_Tx_Frame.data[1]	= commandResponseAddress;
		Struct_APP_UART_Generic_Tx_Frame.data[2]	= commandResponseFrameNumber;
		Struct_APP_UART_Generic_Tx_Frame.data[3]	= 0;
		Struct_APP_UART_Generic_Tx_Frame.data[4]	= 0;
		Struct_APP_UART_Generic_Tx_Frame.data[5]	= 0;
		Struct_APP_UART_Generic_Tx_Frame.data[6]	= 0;
		Struct_APP_UART_Generic_Tx_Frame.data[7]	= 0;

		Struct_APP_UART_Generic_Tx_Frame.dataStatus = 1;

		commandResponseStatusFrom_BMS = 0;
	}

	if(Struct_APP_UART_Generic_Tx_Frame.dataStatus == 1)
	{
		Struct_APP_UART_Generic_Rx_Frame.timeoutAccumulator = -1;

		Struct_APP_UART_Generic_Rx_Frame.dataStatus = 0;
		Struct_APP_UART_Generic_Rx_Frame.address = 0;
		Struct_APP_UART_Generic_Rx_Frame.data[0] = 0;
		Struct_APP_UART_Generic_Rx_Frame.data[1] = 0;

		HAL_Delay(500);
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.dataStatus = 0;
		Struct_APP_UART_Generic_Tx_Frame.address	= 0;
		Struct_APP_UART_Generic_Tx_Frame.data[0] 	= 0;
		Struct_APP_UART_Generic_Tx_Frame.data[1]	= 0;
	}

	return 0;
}

