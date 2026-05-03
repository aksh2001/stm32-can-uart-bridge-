/*
 * bms_isr.c
 *
 *  Created on: 26-Apr-2021
 *      Author: Admin
 */

#include "main.h"
#include "bms_config.h"

#include "board_defines.h"
#include "peripherals.h"

#include "sd_card_update.h"
#include "bms_serial_can_communication_update.h"
#include "ota_update.h"
#include "sd_card_update.h"

#include "sd_card_data_retrieve_update.h"
#include "user_config_update_through_uart.h"
#include "task_update.h"
#include "generic_can_tool_update.h"
#include "uart_command_update.h"
#include "ws2812x_led_update.h"

/*********************************RTC related ISR callback end here *************************************/

static FDCAN_RxHeaderTypeDef RxHeader;

static uint8_t RxData[8];
extern volatile uint32_t totalBinaryFileSize;
volatile int32_t OTA_CommunicationTimeoutAccumulator;
extern volatile Struct_OTA_Status OTA_SlaveStatus;

extern volatile float BMS_CC_Gain;
extern volatile uint8_t BMS_CC_GainStatus;
extern volatile float user_CC_Gain;

volatile Struct_BMS_Data BMS_Data;
volatile uint8_t CAN_DataReceiveStatus;

volatile Struct_Webber_CAN_Frame_Data Webber_CAN_FrameData;
volatile uint8_t Webber_CAN_FrameStatus;

volatile Struct_Webber_CAN_Config_Frame Webber_CAN_ConfigFrame;
volatile uint8_t Webber_CAN_ConfigFrameStatus;

volatile uint8_t commandResponseStatusFrom_BMS, commandResponseValueFrom_BMS, commandResponseAddress, commandResponseFrameNumber;

/**************uSD Card Data Backup Section start******************/
extern volatile Struct_uSD_Card_Status uSD_Card_MasterStatus;

extern volatile Struct_uSD_Card_Status uSD_Card_SlaveStatus;

extern volatile Struct_uSD_Card_data_Block uSD_Card_DataBlock;

extern volatile uint8_t uSD_CardDataRetrievRequestStatus;
extern volatile int32_t uSD_CardDataRetrieveTimeoutAccumulator;
/**************uSD Card Data Backup Section end******************/

extern volatile Struct_CAN_Data_Buffer CAN_DataBuffer[];
extern volatile uint16_t totalDataReceived, receivedDataIndex, TransmitDataIndex;
extern volatile uint8_t generic_CAN_Tool_Status;
extern volatile uint32_t upTime;

volatile uint8_t ADC_ScanComplete = 0;

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
	ADC_ScanComplete = 1;
}


void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
	HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &RxHeader, RxData);

	if(generic_CAN_Tool_Status == 1)
	{
		CAN_DataBuffer[receivedDataIndex].CAN_ID = RxHeader.Identifier;
		CAN_DataBuffer[receivedDataIndex].datalength = (RxHeader.DataLength >> 16);
		CAN_DataBuffer[receivedDataIndex].timeStamp = upTime;
		CAN_DataBuffer[receivedDataIndex].data[0] = RxData[0];
		CAN_DataBuffer[receivedDataIndex].data[1] = RxData[1];
		CAN_DataBuffer[receivedDataIndex].data[2] = RxData[2];
		CAN_DataBuffer[receivedDataIndex].data[3] = RxData[3];
		CAN_DataBuffer[receivedDataIndex].data[4] = RxData[4];
		CAN_DataBuffer[receivedDataIndex].data[5] = RxData[5];
		CAN_DataBuffer[receivedDataIndex].data[6] = RxData[6];
		CAN_DataBuffer[receivedDataIndex].data[7] = RxData[7];

		totalDataReceived += (totalDataReceived < TOTAL_CAN_DATA_BUFFER_LENGTH) ? 1 : 0;
		(receivedDataIndex < (TOTAL_CAN_DATA_BUFFER_LENGTH - 1)) ? receivedDataIndex++ : (receivedDataIndex = 0);
	}

	/**************uSD Card Data Backup Section start******************/
	if(RxHeader.Identifier == SD_CARD_MASTER_STATUS_ID)
	{
		uSD_Card_SlaveStatus.connectionStatus 	= RxData[0];
		uSD_Card_SlaveStatus.frameAckStatus		= RxData[1];
		uSD_Card_SlaveStatus.dataStatus			= RxData[2];
		uSD_Card_SlaveStatus.days				= RxData[3];
		uSD_Card_SlaveStatus.totalFileSize		= ((uint32_t)RxData[5] << 8) | RxData[4];
		uSD_Card_SlaveStatus.transferedFileSize	= ((uint32_t)RxData[7] << 8) | RxData[6];

		uSD_CardDataRetrievRequestStatus = 1;
		uSD_CardDataRetrieveTimeoutAccumulator = 0;
	}
	else if(RxHeader.Identifier == SD_CARD_MASTER_DATA_ID)
	{
		if((uSD_Card_DataBlock.dataIndex + 8) <= SD_CARD_DATA_BLOCK_SIZE)
		{
			uSD_Card_DataBlock.data[uSD_Card_DataBlock.dataIndex + 0] = RxData[0];
			uSD_Card_DataBlock.data[uSD_Card_DataBlock.dataIndex + 1] = RxData[1];
			uSD_Card_DataBlock.data[uSD_Card_DataBlock.dataIndex + 2] = RxData[2];
			uSD_Card_DataBlock.data[uSD_Card_DataBlock.dataIndex + 3] = RxData[3];
			uSD_Card_DataBlock.data[uSD_Card_DataBlock.dataIndex + 4] = RxData[4];
			uSD_Card_DataBlock.data[uSD_Card_DataBlock.dataIndex + 5] = RxData[5];
			uSD_Card_DataBlock.data[uSD_Card_DataBlock.dataIndex + 6] = RxData[6];
			uSD_Card_DataBlock.data[uSD_Card_DataBlock.dataIndex + 7] = RxData[7];

			uSD_Card_DataBlock.dataIndex += 8;

			uSD_CardDataRetrievRequestStatus = 1;
			uSD_CardDataRetrieveTimeoutAccumulator = 0;
		}

	}
	else if(RxHeader.Identifier == SD_CARD_MASTER_CRC_ID)
	{
		uSD_Card_DataBlock.data_CRC = ((uint32_t)RxData[3] << 24) | ((uint32_t)RxData[2] << 16) | ((uint32_t)RxData[1] << 8) | ((uint32_t)RxData[0] << 0);
		uSD_Card_DataBlock.byteReceiveCount = ((uint32_t)RxData[5] << 8) | ((uint32_t)RxData[4] << 0);

		uSD_CardDataRetrievRequestStatus = 1;
		uSD_CardDataRetrieveTimeoutAccumulator = 0;
	}
	/***************uSD Card Data Backup Section end*****************/

	if(RxHeader.Identifier == OTA_MASTER_STATUS_ID)
	{
		OTA_SlaveStatus.connectionStatus 	= RxData[0];
		OTA_SlaveStatus.frameAckStatus		= RxData[1];
		OTA_SlaveStatus.binaryDataStatus	= RxData[2];
		OTA_SlaveStatus.remoteNodeId		= RxData[3];

		totalBinaryFileSize = ((uint32_t)RxData[7] << 24) | ((uint32_t)RxData[6] << 16) | ((uint32_t)RxData[5] << 8) | ((uint32_t)RxData[4] << 0);

		OTA_CommunicationTimeoutAccumulator = 0;
	}

	if(RxHeader.Identifier == 0x18000303)
	{
		BMS_CC_Gain = (float)(((uint32_t)RxData[3] << 24) | ((uint32_t)RxData[2] << 16) | ((uint32_t)RxData[1] << 8) | (uint32_t)RxData[0]) / 1000000;
		BMS_CC_GainStatus = 1;
	}

	/*Webber CAN User Data Updating section start*/
	if(RxHeader.Identifier == 0x1801A1F0)
	{
		Webber_CAN_FrameData.BMS_SerialNumber 	= (((uint32_t)RxData[3] << 24) | ((uint32_t)RxData[2] << 16) | ((uint32_t)RxData[1] << 8) | (uint32_t)RxData[0]);
		Webber_CAN_FrameData.DBG_Raw_Ah 		= (((uint32_t)RxData[7] << 24) | ((uint32_t)RxData[6] << 16) | ((uint32_t)RxData[5] << 8) | (uint32_t)RxData[4]);
	}
	else if(RxHeader.Identifier == 0x1801A1F1)
	{
		Webber_CAN_FrameData.restartCount 		= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_FrameData.upTimeInSeconds 	= (((uint32_t)RxData[5] << 24) | ((uint32_t)RxData[4] << 16) | ((uint32_t)RxData[3] << 8) | (uint32_t)RxData[2]);
		Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status = (((uint16_t)RxData[7] << 8) | (uint16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1F2)
	{
		Webber_CAN_FrameData.accumulatedCharge 	= (((int32_t)RxData[3] << 24) | ((int32_t)RxData[2] << 16) | ((int32_t)RxData[1] << 8) | (int32_t)RxData[0]);
		Webber_CAN_FrameData.packVolt			= (((uint16_t)RxData[5] << 8) | (uint16_t)RxData[4]);
		Webber_CAN_FrameData.DTE				= (((uint16_t)RxData[7] << 8) | (uint16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1F3)
	{
		Webber_CAN_FrameData.Cell_1_Volt	= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.Cell_2_Volt	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.Cell_3_Volt	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.Cell_4_Volt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1F4)
	{
		Webber_CAN_FrameData.Cell_5_Volt	= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.Cell_6_Volt	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.Cell_7_Volt	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.Cell_8_Volt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1F5)
	{
		Webber_CAN_FrameData.Cell_9_Volt	= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.Cell_10_Volt	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.Cell_11_Volt	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.Cell_12_Volt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1F6)
	{
		Webber_CAN_FrameData.Cell_13_Volt	= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.Cell_14_Volt	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.Cell_15_Volt	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.Cell_16_Volt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1F7)
	{
		Webber_CAN_FrameData.Cell_17_Volt	= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.Cell_18_Volt	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.Cell_19_Volt	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.Cell_20_Volt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1F8)
	{
		Webber_CAN_FrameData.Cell_21_Volt	= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.Cell_22_Volt	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.Cell_23_Volt	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.Cell_24_Volt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1F9)
	{
		Webber_CAN_FrameData.Cell_25_Volt	= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.Cell_26_Volt	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.Cell_27_Volt	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.Cell_28_Volt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1FA)
	{
		Webber_CAN_FrameData.Cell_29_Volt	= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.Cell_30_Volt	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.Cell_31_Volt	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.Cell_32_Volt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1FB)
	{
		Webber_CAN_FrameData.TS7_TempValue				= RxData[0];
		Webber_CAN_FrameData.TS8_TempValue				= RxData[1];
		Webber_CAN_FrameData.TS9_TempValue				= RxData[2];
		Webber_CAN_FrameData.TS10_TempValue				= RxData[3];
		Webber_CAN_FrameData.TS11_TempValue				= RxData[4];
		Webber_CAN_FrameData.TS12_TempValue				= RxData[5];
		Webber_CAN_FrameData.AFE_U2_TempValue			= RxData[6];
		Webber_CAN_FrameData.reserveByte_1				= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A1FC)
	{
		Webber_CAN_FrameData.BAT_Voltage	= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_FrameData.BAT_Current	= (((int32_t)RxData[5] << 24) | ((int32_t)RxData[4] << 16) | ((int32_t)RxData[3] << 8) | (int32_t)RxData[2]);
		Webber_CAN_FrameData.ThermalRunawayEarlyWarningStatus	= RxData[6];
		Webber_CAN_FrameData.HighTempStatus	= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A1FD)
	{
		Webber_CAN_FrameData.maxCellVoltage		= (((int16_t)RxData[1] << 8) | (int16_t)RxData[0]);
		Webber_CAN_FrameData.minCellVoltage		= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		Webber_CAN_FrameData.diffCellVoltage	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		Webber_CAN_FrameData.AverageCellVoltage	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1FE)
	{
		Webber_CAN_FrameData.SD_CardStatus				= RxData[0];
		Webber_CAN_FrameData.chargerConnectionStatus	= RxData[1];
		Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status			= (((uint16_t)RxData[3] << 8) | (uint16_t)RxData[2]);
		Webber_CAN_FrameData.Actual_SOC					= RxData[4];
		Webber_CAN_FrameData.SOH						= RxData[5];
		Webber_CAN_FrameData.CycleCount					= (((uint16_t)RxData[7] << 8) | (uint16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A1FF)
	{
		Webber_CAN_FrameData.IgnitionStatus				= RxData[0];
		Webber_CAN_FrameData.BMS_State					= RxData[1];
		Webber_CAN_FrameData.BMS_InternalState			= RxData[2];
		Webber_CAN_FrameData.chargerCompleteStatus		= RxData[3];
		Webber_CAN_FrameData.cellBalancingTimeoutStatus	= RxData[4];
		Webber_CAN_FrameData.sleepStatus				= RxData[5];
		Webber_CAN_FrameData.handBrake					= RxData[6];
		Webber_CAN_FrameData.chargerDetect				= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A200)
	{
		Webber_CAN_FrameData.TS1_TempValue				= RxData[0];
		Webber_CAN_FrameData.TS2_TempValue				= RxData[1];
		Webber_CAN_FrameData.TS3_TempValue				= RxData[2];
		Webber_CAN_FrameData.TS4_TempValue				= RxData[3];
		Webber_CAN_FrameData.TS5_TempValue				= RxData[4];
		Webber_CAN_FrameData.TS6_TempValue				= RxData[5];
		Webber_CAN_FrameData.AFE_TempValue				= RxData[6];
		Webber_CAN_FrameData.PDU_TempValue				= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A201)
	{
		Webber_CAN_FrameData.CHG_FET_Status				= RxData[0];
		Webber_CAN_FrameData.DSG_FET_Status				= RxData[1];
		Webber_CAN_FrameData.safetyFaultStatus			= RxData[2];
		Webber_CAN_FrameData.permanentFaultStatus		= RxData[3];
		Webber_CAN_FrameData.SF_ErrorInfo				= (((uint16_t)RxData[5] << 8) | (uint16_t)RxData[4]);
		Webber_CAN_FrameData.PF_ErrorInfo				= (((uint16_t)RxData[7] << 8) | (uint16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A202)
	{
		Webber_CAN_FrameData.HW_Version			= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_FrameData.SW_MaorVersion		= (((uint16_t)RxData[3] << 8) | (uint16_t)RxData[2]);
		Webber_CAN_FrameData.SW_MinorVersion	= RxData[4];
		Webber_CAN_FrameData.SW_PatchVersion	= RxData[5];
		Webber_CAN_FrameData.SW_FeatureVersion	= RxData[6];
		Webber_CAN_FrameData.BMS_Type			= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A203)
	{
		Webber_CAN_FrameData.CV_Client_ID			= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_FrameData.CV_Series				= RxData[2];
		Webber_CAN_FrameData.CV_Updates				= (((uint16_t)RxData[4] << 8) | (uint16_t)RxData[3]);
		Webber_CAN_FrameData.CV_ConfigModifyCount	= RxData[5];
		Webber_CAN_FrameData.CV_MinorUpdates		= RxData[6];
		Webber_CAN_FrameData.PDU_TempFrom_AFE		= RxData[7];

		CAN_DataReceiveStatus = 1;
		Webber_CAN_FrameStatus = 1;
	}
	else if(RxHeader.Identifier == 0x1801A204)
	{
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[0]		= RxData[0];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[1]		= RxData[1];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[2]		= RxData[2];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[3]		= RxData[3];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[4]		= RxData[4];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[5] 	= RxData[5];
		Webber_CAN_FrameData.FET_TemperatureSensorFailureEventCounter	= RxData[6];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus				= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A205)
	{
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[0]	= RxData[0];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[1]	= RxData[1];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[2]	= RxData[2];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[3]	= RxData[3];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[4]	= RxData[4];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[5] 	= RxData[5];
		Webber_CAN_FrameData.FET_TemperatureSensorFailureEventCounter	= RxData[6];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureStatus				= RxData[7];
	}
	/*Webber CAN User Data Updating section end*/

	/*Webber CAN Configuration Read back from BMS section start*/
	if(RxHeader.Identifier == 0x18100105)
	{
		Webber_CAN_ConfigFrame.numberOfCell 			= RxData[0];
		Webber_CAN_ConfigFrame.bms_Ah_Capacity			= (((uint16_t)RxData[2] << 8) | (uint16_t)RxData[1]);
		Webber_CAN_ConfigFrame.COV_Threshold			= (((uint16_t)RxData[4] << 8) | (uint16_t)RxData[3]);
		Webber_CAN_ConfigFrame.COV_TriggerDelay 		= RxData[5];
		Webber_CAN_ConfigFrame.COV_RecoveryThreshold	= (((uint16_t)RxData[7] << 8) | (uint16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x18100106)
	{
		Webber_CAN_ConfigFrame.COV_RecoveryDelay 		= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_ConfigFrame.CUV_Threshold			= (((uint16_t)RxData[3] << 8) | (uint16_t)RxData[2]);
		Webber_CAN_ConfigFrame.CUV_TriggerDelay			= RxData[4];
		Webber_CAN_ConfigFrame.CUV_RecoveryThreshold	= (((uint16_t)RxData[6] << 8) | (uint16_t)RxData[5]);
		Webber_CAN_ConfigFrame.totalTemperatureSensor	= RxData[7];
	}
	else if(RxHeader.Identifier == 0x18100107)
	{
		Webber_CAN_ConfigFrame.cellDeepDischargeThreshold 			= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_ConfigFrame.reserveByte_1[0]						= RxData[2];
		Webber_CAN_ConfigFrame.reserveByte_1[1]						= RxData[3];
		Webber_CAN_ConfigFrame.reserveByte_1[2]						= RxData[4];
		Webber_CAN_ConfigFrame.chargeTerminationMinCellThreshold 	= (((uint16_t)RxData[6] << 8) | (uint16_t)RxData[5]);
		Webber_CAN_ConfigFrame.OCC_1_TriggerDelay					= RxData[7];
	}
	else if(RxHeader.Identifier == 0x18100108)
	{
		Webber_CAN_ConfigFrame.chargeTerminationCurrent 	= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_ConfigFrame.OTC_Threshold				= RxData[2];
		Webber_CAN_ConfigFrame.OTC_RecoveryThreshold		= RxData[3];
		Webber_CAN_ConfigFrame.OTC_TriggerDelay				= RxData[4];
		Webber_CAN_ConfigFrame.OTD_Threshold				= RxData[5];
		Webber_CAN_ConfigFrame.OTD_RecoveryThreshold		= RxData[6];
		Webber_CAN_ConfigFrame.OTD_TriggerDelay				= RxData[7];
	}
	else if(RxHeader.Identifier == 0x18100109)
	{
		Webber_CAN_ConfigFrame.OTM_Threshold 				= RxData[0];
		Webber_CAN_ConfigFrame.OTM_RecoveryThreshold 		= RxData[1];
		Webber_CAN_ConfigFrame.OTM_TriggerDelay				= RxData[2];
		Webber_CAN_ConfigFrame.UTC_Threshold				= RxData[3];
		Webber_CAN_ConfigFrame.UTC_RecoveryThreshold		= RxData[4];
		Webber_CAN_ConfigFrame.UTC_TriggerDelay				= RxData[5];
		Webber_CAN_ConfigFrame.highTempFaultRecoveryThr		= RxData[6];
		Webber_CAN_ConfigFrame.temperatureSensorMaxIgnore	= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1810010A)
	{
		Webber_CAN_ConfigFrame.UTD_Threshold 				= RxData[0];
		Webber_CAN_ConfigFrame.UTD_RecoveryThreshold 		= RxData[1];
		Webber_CAN_ConfigFrame.UTD_TriggerDelay				= RxData[2];
		Webber_CAN_ConfigFrame.faultRecoveryDelay			= RxData[3];
		Webber_CAN_ConfigFrame.SOV_Threshold				= (((uint16_t)RxData[5] << 8) | (uint16_t)RxData[4]);
		Webber_CAN_ConfigFrame.SUV_Threshold				= (((uint16_t)RxData[7] << 8) | (uint16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1810010B)
	{
		Webber_CAN_ConfigFrame.CB_maxVoltThreshold 			= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_ConfigFrame.CB_minVoltThreshold 			= (((uint16_t)RxData[3] << 8) | (uint16_t)RxData[2]);
		Webber_CAN_ConfigFrame.CB_startDelta 				= RxData[4];
		Webber_CAN_ConfigFrame.CB_stopDelta 				= RxData[5];
		Webber_CAN_ConfigFrame.CB_balancingON_Time			= RxData[6];
		Webber_CAN_ConfigFrame.CB_balancingOFF_Time			= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1810010C)
	{
		Webber_CAN_ConfigFrame.thermalRunawayMaxTempThreshold 	= RxData[0];
		Webber_CAN_ConfigFrame.thermalRunaway_dT_Threshold 		= RxData[1];
		Webber_CAN_ConfigFrame.thermalRunawayTriggerDelay 		= (((uint16_t)RxData[3] << 8) | (uint16_t)RxData[2]);
		Webber_CAN_ConfigFrame.highTempFaultThreshold 			= RxData[4];
		Webber_CAN_ConfigFrame.highTempFaultTriggerDelay 		= (((uint16_t)RxData[6] << 8) | (uint16_t)RxData[5]);
		Webber_CAN_ConfigFrame.thermalRunawayRecoveryThreshold	= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1810010D)
	{
		Webber_CAN_ConfigFrame.currentGain = (((uint32_t)RxData[3] << 24) | ((uint32_t)RxData[2] << 16) | ((uint32_t)RxData[1] << 8) | (uint32_t)RxData[0]);
		Webber_CAN_ConfigFrame.reserveByte_2[0]						= RxData[4];
		Webber_CAN_ConfigFrame.reserveByte_2[1]						= RxData[5];
		Webber_CAN_ConfigFrame.reserveByte_2[2]						= RxData[6];
		Webber_CAN_ConfigFrame.reserveByte_2[3]						= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1810010E)
	{
		Webber_CAN_ConfigFrame.POV_Threshold 			= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_ConfigFrame.POV_RecoveryThreshold 	= (((uint16_t)RxData[3] << 8) | (uint16_t)RxData[2]);
		Webber_CAN_ConfigFrame.PUV_Threshold 			= (((uint16_t)RxData[5] << 8) | (uint16_t)RxData[4]);
		Webber_CAN_ConfigFrame.PUV_RecoveryThreshold 	= (((uint16_t)RxData[7] << 8) | (uint16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1810010F)
	{
		Webber_CAN_ConfigFrame.reserveByte_3[0] 	= RxData[0];
		Webber_CAN_ConfigFrame.reserveByte_3[1] 	= RxData[1];
		Webber_CAN_ConfigFrame.reserveByte_3[2] 	= RxData[2];
		Webber_CAN_ConfigFrame.reserveByte_3[3] 	= RxData[3];
		Webber_CAN_ConfigFrame.BMS_ConfigCount 		= (((uint16_t)RxData[5] << 8) | (uint16_t)RxData[4]);
		Webber_CAN_ConfigFrame.reserveByte_3[4] 	= RxData[6];
		Webber_CAN_ConfigFrame.reserveByte_3[5] 	= RxData[7];
	}
	else if(RxHeader.Identifier == 0x18100110)
	{
		Webber_CAN_ConfigFrame.OCD_1_Threshold 			= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		Webber_CAN_ConfigFrame.OCD_1_TriggerDelay 		= RxData[2];
		Webber_CAN_ConfigFrame.OCD_2_Threshold 			= (((uint16_t)RxData[4] << 8) | (uint16_t)RxData[3]);
		Webber_CAN_ConfigFrame.OCC_2_Threshold 			= (((uint16_t)RxData[6] << 8) | (uint16_t)RxData[5]);
		Webber_CAN_ConfigFrame.OCC_1_Threshold 			= RxData[7];

		Webber_CAN_ConfigFrameStatus = 1;
	}
	else if(RxHeader.Identifier == 0x18100400)
	{
		commandResponseStatusFrom_BMS = 1;
		commandResponseValueFrom_BMS = RxData[0];
		commandResponseAddress = RxData[1];
		commandResponseFrameNumber = RxData[2];
	}

	/*Webber CAN Configuration Readback from BMS section end*/

	/*Ampere CAN User Data Updating section start*/
	if(RxHeader.Identifier == 0x1801A1F1)
	{
		BMS_Data.BMS_Status 	= RxData[1];
		BMS_Data.BAT_Voltage 	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		BMS_Data.BAT_Current 	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		BMS_Data.Shown_SOC 		= RxData[6];
		BMS_Data.SOH 			= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A2F2)
	{
		BMS_Data.SOP		= RxData[1];
		BMS_Data.AFE_Temp	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		BMS_Data.PDU_Temp	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		BMS_Data.errorInfo	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A3F3)
	{
		BMS_Data.maxCellVoltage		= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.minCellVoltage		= (((int16_t)RxData[4] << 8) | (int16_t)RxData[3]);
		BMS_Data.availableCapacity	= RxData[5];
		BMS_Data.CycleCount			= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A4F4)
	{
		BMS_Data.fullCapacity		= RxData[1];
		BMS_Data.balancingStatus	= (((int16_t)RxData[3] << 8) | (int16_t)RxData[2]);
		BMS_Data.availableEnergy	= (((int16_t)RxData[5] << 8) | (int16_t)RxData[4]);
		BMS_Data.timeToCharge		= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801A5F5)
	{
		BMS_Data.dischargeCurrentLimit		= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.regenerationCurrentLimit	= (((int16_t)RxData[4] << 8) | (int16_t)RxData[3]);
		BMS_Data.chargerConnectionStatus	= RxData[5];
		BMS_Data.limpHomeMode				= RxData[6];
		BMS_Data.IgnitionStatus				= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A6F6)
	{
		BMS_Data.TS1_TempValue	= RxData[1];
		BMS_Data.TS2_TempValue	= RxData[2];
		BMS_Data.TS3_TempValue	= RxData[3];
		BMS_Data.TS4_TempValue	= RxData[4];
		BMS_Data.TS5_TempValue	= RxData[5];
		BMS_Data.TS6_TempValue	= RxData[6];
		BMS_Data.Max_TempValue	= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A7F7)
	{
		BMS_Data.Cell_1_Volt	= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.Cell_2_Volt	= (((int16_t)RxData[4] << 8) | (int16_t)RxData[3]);
		BMS_Data.Cell_3_Volt	= (((int16_t)RxData[6] << 8) | (int16_t)RxData[5]);
		BMS_Data.thermalRunawayEventCounter = RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801A8F8)
	{
		BMS_Data.Cell_4_Volt	= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.Cell_5_Volt	= (((int16_t)RxData[4] << 8) | (int16_t)RxData[3]);
		BMS_Data.Cell_6_Volt	= (((int16_t)RxData[6] << 8) | (int16_t)RxData[5]);
	}
	else if(RxHeader.Identifier == 0x1801A9F9)
	{
		BMS_Data.Cell_7_Volt	= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.Cell_8_Volt	= (((int16_t)RxData[4] << 8) | (int16_t)RxData[3]);
		BMS_Data.Cell_9_Volt	= (((int16_t)RxData[6] << 8) | (int16_t)RxData[5]);
	}
	else if(RxHeader.Identifier == 0x1801AAFA)
	{
		BMS_Data.Cell_10_Volt	= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.Cell_11_Volt	= (((int16_t)RxData[4] << 8) | (int16_t)RxData[3]);
		BMS_Data.Cell_12_Volt	= (((int16_t)RxData[6] << 8) | (int16_t)RxData[5]);
	}
	else if(RxHeader.Identifier == 0x1801ABFB)
	{
		BMS_Data.Cell_13_Volt	= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.Cell_14_Volt	= (((int16_t)RxData[4] << 8) | (int16_t)RxData[3]);
		BMS_Data.Cell_15_Volt	= (((int16_t)RxData[6] << 8) | (int16_t)RxData[5]);
	}
	else if(RxHeader.Identifier == 0x1801ACFC)
	{
		BMS_Data.Cell_16_Volt			= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.chargerCompleteStatus	= RxData[3];
		BMS_Data.HighTempStatus			= RxData[4];
		BMS_Data.ThermalRunawayEarlyWarningStatus	= RxData[5];
		BMS_Data.SD_CardStatus	= RxData[6];
		BMS_Data.Actual_SOC		= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801ADFD)
	{
		BMS_Data.filteredCurrent	= (((int16_t)RxData[2] << 8) | (int16_t)RxData[1]);
		BMS_Data.SW_MinorRevision	= RxData[3];
		BMS_Data.Client_ID			= RxData[4];
		BMS_Data.Series				= RxData[5];
		BMS_Data.SW_Updates			= RxData[6];
		BMS_Data.ConfigModifyCount	= RxData[7];

		CAN_DataReceiveStatus = 1;
	}
	else if(RxHeader.Identifier == 0x1801ADFE)
	{
		BMS_Data.temperatureSensorFailureStatus	= RxData[0];
		BMS_Data.outputVoltage	= RxData[1];
		BMS_Data.BMS_Status_1	= RxData[2];
		BMS_Data.BMS_Status_2	= RxData[3];
		BMS_Data.PDU_TempFrom_AFE	= RxData[4];
		BMS_Data.BMS_Status_3	= RxData[5];
		BMS_Data.averageCellVolt	= (((int16_t)RxData[7] << 8) | (int16_t)RxData[6]);
	}
	else if(RxHeader.Identifier == 0x1801ADFF)
	{
		BMS_Data.cellTemperatureSensorFailureEventCounter[0]	= RxData[0];
		BMS_Data.cellTemperatureSensorFailureEventCounter[1]	= RxData[1];
		BMS_Data.cellTemperatureSensorFailureEventCounter[2]	= RxData[2];
		BMS_Data.cellTemperatureSensorFailureEventCounter[3]	= RxData[3];
		BMS_Data.cellTemperatureSensorFailureEventCounter[4]	= RxData[4];
		BMS_Data.cellTemperatureSensorFailureEventCounter[5] 	= RxData[5];
		BMS_Data.FET_TemperatureSensorFailureEventCounter		= RxData[6];
		BMS_Data.HW_Version										= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801AE00)
	{
		BMS_Data.BMS_SerialNumber	= (((uint32_t)RxData[3] << 24) | ((uint32_t)RxData[2] << 16) | ((uint32_t)RxData[1] << 8) | (uint32_t)RxData[0]);
		BMS_Data.debugRaw_Ah		= (((int32_t)RxData[7] << 24) | ((int32_t)RxData[6] << 16) | ((int32_t)RxData[5] << 8) | (int32_t)RxData[4]);
	}
	else if(RxHeader.Identifier == 0x1801AE01)
	{
		BMS_Data.restartCount			= (((uint16_t)RxData[1] << 8) | (uint16_t)RxData[0]);
		BMS_Data.totalUptimeInSeconds	= (((uint32_t)RxData[5] << 24) | ((uint32_t)RxData[4] << 16) | ((uint32_t)RxData[3] << 8) | (uint32_t)RxData[2]);
		BMS_Data.systemState			= RxData[6];
		BMS_Data.MR_1					= RxData[7];
	}
	else if(RxHeader.Identifier == 0x1801AE02)
	{
		BMS_Data.accumulatedCharge	= (((int32_t)RxData[3] << 24) | ((int32_t)RxData[2] << 16) | ((int32_t)RxData[1] << 8) | (int32_t)RxData[0]);
		BMS_Data.lastContinuousCharge_SOC = RxData[5];
		BMS_Data.accumulatedCharge	= ((uint16_t)RxData[7] << 8) | ((uint16_t)RxData[6] << 0);
	}
	else if(RxHeader.Identifier == 0x1801AE03)
	{
		BMS_Data.debug_Ah_Compensation	= ((int16_t)RxData[1] << 8) | ((int16_t)RxData[0] << 0);

		CAN_DataReceiveStatus = 1;
	}
	/*Ampere CAN User Data Updating section end*/
}

static FDCAN_RxHeaderTypeDef CAN_STD_RxHeader;
static uint8_t CAN_STD_RxData[8];
void HAL_FDCAN_RxFifo1Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo1ITs)
{
	HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO1, &CAN_STD_RxHeader, CAN_STD_RxData);

	if(generic_CAN_Tool_Status == 1)
	{
		CAN_DataBuffer[receivedDataIndex].CAN_ID = CAN_STD_RxHeader.Identifier;
		CAN_DataBuffer[receivedDataIndex].datalength = (CAN_STD_RxHeader.DataLength >> 16);
		CAN_DataBuffer[receivedDataIndex].timeStamp = upTime;
		CAN_DataBuffer[receivedDataIndex].data[0] = CAN_STD_RxData[0];
		CAN_DataBuffer[receivedDataIndex].data[1] = CAN_STD_RxData[1];
		CAN_DataBuffer[receivedDataIndex].data[2] = CAN_STD_RxData[2];
		CAN_DataBuffer[receivedDataIndex].data[3] = CAN_STD_RxData[3];
		CAN_DataBuffer[receivedDataIndex].data[4] = CAN_STD_RxData[4];
		CAN_DataBuffer[receivedDataIndex].data[5] = CAN_STD_RxData[5];
		CAN_DataBuffer[receivedDataIndex].data[6] = CAN_STD_RxData[6];
		CAN_DataBuffer[receivedDataIndex].data[7] = CAN_STD_RxData[7];

		totalDataReceived += (totalDataReceived < TOTAL_CAN_DATA_BUFFER_LENGTH) ? 1 : 0;
		(receivedDataIndex < (TOTAL_CAN_DATA_BUFFER_LENGTH - 1)) ? receivedDataIndex++ : (receivedDataIndex = 0);
	}

	/*Webber CAN User Data Updating section start*/
	if(CAN_STD_RxHeader.Identifier == 0x180)
	{
		Webber_CAN_FrameData.BMS_SerialNumber 	= (((uint32_t)CAN_STD_RxData[3] << 24) | ((uint32_t)CAN_STD_RxData[2] << 16) | ((uint32_t)CAN_STD_RxData[1] << 8) | (uint32_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.DBG_Raw_Ah 		= (((uint32_t)CAN_STD_RxData[7] << 24) | ((uint32_t)CAN_STD_RxData[6] << 16) | ((uint32_t)CAN_STD_RxData[5] << 8) | (uint32_t)CAN_STD_RxData[4]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x181)
	{
		Webber_CAN_FrameData.restartCount 		= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.upTimeInSeconds 	= (((uint32_t)CAN_STD_RxData[5] << 24) | ((uint32_t)CAN_STD_RxData[4] << 16) | ((uint32_t)CAN_STD_RxData[3] << 8) | (uint32_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status = (((uint16_t)CAN_STD_RxData[7] << 8) | (uint16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x182)
	{
		Webber_CAN_FrameData.accumulatedCharge 	= (((int32_t)CAN_STD_RxData[3] << 24) | ((int32_t)CAN_STD_RxData[2] << 16) | ((int32_t)CAN_STD_RxData[1] << 8) | (int32_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.packVolt			= (((uint16_t)CAN_STD_RxData[5] << 8) | (uint16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.DTE			= (((uint16_t)CAN_STD_RxData[7] << 8) | (uint16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x183)
	{
		Webber_CAN_FrameData.Cell_1_Volt	= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.Cell_2_Volt	= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Cell_3_Volt	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.Cell_4_Volt	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x184)
	{
		Webber_CAN_FrameData.Cell_5_Volt	= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.Cell_6_Volt	= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Cell_7_Volt	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.Cell_8_Volt	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x185)
	{
		Webber_CAN_FrameData.Cell_9_Volt	= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.Cell_10_Volt	= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Cell_11_Volt	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.Cell_12_Volt	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x186)
	{
		Webber_CAN_FrameData.Cell_13_Volt	= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.Cell_14_Volt	= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Cell_15_Volt	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.Cell_16_Volt	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x187)
	{
		Webber_CAN_FrameData.Cell_17_Volt	= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.Cell_18_Volt	= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Cell_19_Volt	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.Cell_20_Volt	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x188)
	{
		Webber_CAN_FrameData.Cell_21_Volt	= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.Cell_22_Volt	= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Cell_23_Volt	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.Cell_24_Volt	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x189)
	{
		Webber_CAN_FrameData.Cell_25_Volt	= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.Cell_26_Volt	= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Cell_27_Volt	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.Cell_28_Volt	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x18A)
	{
		Webber_CAN_FrameData.Cell_29_Volt	= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.Cell_30_Volt	= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Cell_31_Volt	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.Cell_32_Volt	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x18B)
	{
		Webber_CAN_FrameData.TS7_TempValue				= CAN_STD_RxData[0];
		Webber_CAN_FrameData.TS8_TempValue				= CAN_STD_RxData[1];
		Webber_CAN_FrameData.TS9_TempValue				= CAN_STD_RxData[2];
		Webber_CAN_FrameData.TS10_TempValue				= CAN_STD_RxData[3];
		Webber_CAN_FrameData.TS11_TempValue				= CAN_STD_RxData[4];
		Webber_CAN_FrameData.TS12_TempValue				= CAN_STD_RxData[5];
		Webber_CAN_FrameData.AFE_U2_TempValue			= CAN_STD_RxData[6];
		Webber_CAN_FrameData.reserveByte_1				= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x18C)
	{
		Webber_CAN_FrameData.BAT_Voltage	= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.BAT_Current	= (((int32_t)CAN_STD_RxData[5] << 24) | ((int32_t)CAN_STD_RxData[4] << 16) | ((int32_t)CAN_STD_RxData[3] << 8) | (int32_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.ThermalRunawayEarlyWarningStatus	= CAN_STD_RxData[6];
		Webber_CAN_FrameData.HighTempStatus	= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x18D)
	{
		Webber_CAN_FrameData.maxCellVoltage		= (((int16_t)CAN_STD_RxData[1] << 8) | (int16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.minCellVoltage		= (((int16_t)CAN_STD_RxData[3] << 8) | (int16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.diffCellVoltage	= (((int16_t)CAN_STD_RxData[5] << 8) | (int16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.AverageCellVoltage	= (((int16_t)CAN_STD_RxData[7] << 8) | (int16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x18E)
	{
		Webber_CAN_FrameData.SD_CardStatus				= CAN_STD_RxData[0];
		Webber_CAN_FrameData.chargerConnectionStatus	= CAN_STD_RxData[1];
		Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status			= (((uint16_t)CAN_STD_RxData[3] << 8) | (uint16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.Actual_SOC					= CAN_STD_RxData[4];
		Webber_CAN_FrameData.SOH						= CAN_STD_RxData[5];
		Webber_CAN_FrameData.CycleCount					= (((uint16_t)CAN_STD_RxData[7] << 8) | (uint16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x18F)
	{
		Webber_CAN_FrameData.IgnitionStatus				= CAN_STD_RxData[0];
		Webber_CAN_FrameData.BMS_State					= CAN_STD_RxData[1];
		Webber_CAN_FrameData.BMS_InternalState			= CAN_STD_RxData[2];
		Webber_CAN_FrameData.chargerCompleteStatus		= CAN_STD_RxData[3];
		Webber_CAN_FrameData.cellBalancingTimeoutStatus	= CAN_STD_RxData[4];
		Webber_CAN_FrameData.sleepStatus				= CAN_STD_RxData[5];
		Webber_CAN_FrameData.handBrake					= CAN_STD_RxData[6];
		Webber_CAN_FrameData.chargerDetect				= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x190)
	{
		Webber_CAN_FrameData.TS1_TempValue				= CAN_STD_RxData[0];
		Webber_CAN_FrameData.TS2_TempValue				= CAN_STD_RxData[1];
		Webber_CAN_FrameData.TS3_TempValue				= CAN_STD_RxData[2];
		Webber_CAN_FrameData.TS4_TempValue				= CAN_STD_RxData[3];
		Webber_CAN_FrameData.TS5_TempValue				= CAN_STD_RxData[4];
		Webber_CAN_FrameData.TS6_TempValue				= CAN_STD_RxData[5];
		Webber_CAN_FrameData.AFE_TempValue				= CAN_STD_RxData[6];
		Webber_CAN_FrameData.PDU_TempValue				= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x191)
	{
		Webber_CAN_FrameData.CHG_FET_Status				= CAN_STD_RxData[0];
		Webber_CAN_FrameData.DSG_FET_Status				= CAN_STD_RxData[1];
		Webber_CAN_FrameData.safetyFaultStatus			= CAN_STD_RxData[2];
		Webber_CAN_FrameData.permanentFaultStatus		= CAN_STD_RxData[3];
		Webber_CAN_FrameData.SF_ErrorInfo				= (((uint16_t)CAN_STD_RxData[5] << 8) | (uint16_t)CAN_STD_RxData[4]);
		Webber_CAN_FrameData.PF_ErrorInfo				= (((uint16_t)CAN_STD_RxData[7] << 8) | (uint16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x192)
	{
		Webber_CAN_FrameData.HW_Version			= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.SW_MaorVersion		= (((uint16_t)CAN_STD_RxData[3] << 8) | (uint16_t)CAN_STD_RxData[2]);
		Webber_CAN_FrameData.SW_MinorVersion	= CAN_STD_RxData[4];
		Webber_CAN_FrameData.SW_PatchVersion	= CAN_STD_RxData[5];
		Webber_CAN_FrameData.SW_FeatureVersion	= CAN_STD_RxData[6];
		Webber_CAN_FrameData.BMS_Type			= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x193)
	{
		Webber_CAN_FrameData.CV_Client_ID			= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_FrameData.CV_Series				= CAN_STD_RxData[2];
		Webber_CAN_FrameData.CV_Updates				= (((uint16_t)CAN_STD_RxData[4] << 8) | (uint16_t)CAN_STD_RxData[3]);
		Webber_CAN_FrameData.CV_ConfigModifyCount	= CAN_STD_RxData[5];
		Webber_CAN_FrameData.CV_MinorUpdates		= CAN_STD_RxData[6];
		Webber_CAN_FrameData.PDU_TempFrom_AFE		= CAN_STD_RxData[7];

		CAN_DataReceiveStatus = 1;
		Webber_CAN_FrameStatus = 1;
	}
	else if(CAN_STD_RxHeader.Identifier == 0x194)
	{
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[0]		= CAN_STD_RxData[0];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[1]		= CAN_STD_RxData[1];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[2]		= CAN_STD_RxData[2];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[3]		= CAN_STD_RxData[3];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[4]		= CAN_STD_RxData[4];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[5] 	= CAN_STD_RxData[5];
		Webber_CAN_FrameData.FET_TemperatureSensorFailureEventCounter	= CAN_STD_RxData[6];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus				= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x195)
	{
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[0]	= CAN_STD_RxData[0];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[1]	= CAN_STD_RxData[1];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[2]	= CAN_STD_RxData[2];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[3]	= CAN_STD_RxData[3];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[4]	= CAN_STD_RxData[4];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[5] 	= CAN_STD_RxData[5];
		Webber_CAN_FrameData.FET_TemperatureSensorFailureEventCounter	= CAN_STD_RxData[6];
		Webber_CAN_FrameData.TS_7_To_12_SensorFailureStatus				= CAN_STD_RxData[7];
	}
	/*Webber CAN User Data Updating section end*/

	/*Webber CAN Configuration Read back from BMS section start*/
	if(CAN_STD_RxHeader.Identifier == 0x205)
	{
		Webber_CAN_ConfigFrame.numberOfCell 			= CAN_STD_RxData[0];
		Webber_CAN_ConfigFrame.bms_Ah_Capacity			= (((uint16_t)CAN_STD_RxData[2] << 8) | (uint16_t)CAN_STD_RxData[1]);
		Webber_CAN_ConfigFrame.COV_Threshold			= (((uint16_t)CAN_STD_RxData[4] << 8) | (uint16_t)CAN_STD_RxData[3]);
		Webber_CAN_ConfigFrame.COV_TriggerDelay 		= CAN_STD_RxData[5];
		Webber_CAN_ConfigFrame.COV_RecoveryThreshold	= (((uint16_t)CAN_STD_RxData[7] << 8) | (uint16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x206)
	{
		Webber_CAN_ConfigFrame.COV_RecoveryDelay 		= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_ConfigFrame.CUV_Threshold			= (((uint16_t)CAN_STD_RxData[3] << 8) | (uint16_t)CAN_STD_RxData[2]);
		Webber_CAN_ConfigFrame.CUV_TriggerDelay			= CAN_STD_RxData[4];
		Webber_CAN_ConfigFrame.CUV_RecoveryThreshold	= (((uint16_t)CAN_STD_RxData[6] << 8) | (uint16_t)CAN_STD_RxData[5]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x207)
	{
		Webber_CAN_ConfigFrame.cellDeepDischargeThreshold 			= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_ConfigFrame.reserveByte_1[0]						= CAN_STD_RxData[2];
		Webber_CAN_ConfigFrame.reserveByte_1[1]						= CAN_STD_RxData[3];
		Webber_CAN_ConfigFrame.reserveByte_1[2]						= CAN_STD_RxData[4];
		Webber_CAN_ConfigFrame.chargeTerminationMinCellThreshold 	= (((uint16_t)CAN_STD_RxData[6] << 8) | (uint16_t)CAN_STD_RxData[5]);
		Webber_CAN_ConfigFrame.OCC_1_TriggerDelay					= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x208)
	{
		Webber_CAN_ConfigFrame.chargeTerminationCurrent 	= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_ConfigFrame.OTC_Threshold				= CAN_STD_RxData[2];
		Webber_CAN_ConfigFrame.OTC_RecoveryThreshold		= CAN_STD_RxData[3];
		Webber_CAN_ConfigFrame.OTC_TriggerDelay				= CAN_STD_RxData[4];
		Webber_CAN_ConfigFrame.OTD_Threshold				= CAN_STD_RxData[5];
		Webber_CAN_ConfigFrame.OTD_RecoveryThreshold		= CAN_STD_RxData[6];
		Webber_CAN_ConfigFrame.OTD_TriggerDelay				= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x209)
	{
		Webber_CAN_ConfigFrame.OTM_Threshold 				= CAN_STD_RxData[0];
		Webber_CAN_ConfigFrame.OTM_RecoveryThreshold 		= CAN_STD_RxData[1];
		Webber_CAN_ConfigFrame.OTM_TriggerDelay				= CAN_STD_RxData[2];
		Webber_CAN_ConfigFrame.UTC_Threshold				= CAN_STD_RxData[3];
		Webber_CAN_ConfigFrame.UTC_RecoveryThreshold		= CAN_STD_RxData[4];
		Webber_CAN_ConfigFrame.UTC_TriggerDelay				= CAN_STD_RxData[5];
		Webber_CAN_ConfigFrame.highTempFaultRecoveryThr		= CAN_STD_RxData[6];
		Webber_CAN_ConfigFrame.temperatureSensorMaxIgnore	= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x20A)
	{
		Webber_CAN_ConfigFrame.UTD_Threshold 				= CAN_STD_RxData[0];
		Webber_CAN_ConfigFrame.UTD_RecoveryThreshold 		= CAN_STD_RxData[1];
		Webber_CAN_ConfigFrame.UTD_TriggerDelay				= CAN_STD_RxData[2];
		Webber_CAN_ConfigFrame.faultRecoveryDelay			= CAN_STD_RxData[3];
		Webber_CAN_ConfigFrame.SOV_Threshold				= (((uint16_t)CAN_STD_RxData[5] << 8) | (uint16_t)CAN_STD_RxData[4]);
		Webber_CAN_ConfigFrame.SUV_Threshold				= (((uint16_t)CAN_STD_RxData[7] << 8) | (uint16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x20B)
	{
		Webber_CAN_ConfigFrame.CB_maxVoltThreshold 			= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_ConfigFrame.CB_minVoltThreshold 			= (((uint16_t)CAN_STD_RxData[3] << 8) | (uint16_t)CAN_STD_RxData[2]);
		Webber_CAN_ConfigFrame.CB_startDelta 				= CAN_STD_RxData[4];
		Webber_CAN_ConfigFrame.CB_stopDelta 				= CAN_STD_RxData[5];
		Webber_CAN_ConfigFrame.CB_balancingON_Time			= CAN_STD_RxData[6];
		Webber_CAN_ConfigFrame.CB_balancingOFF_Time			= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x20C)
	{
		Webber_CAN_ConfigFrame.thermalRunawayMaxTempThreshold 	= CAN_STD_RxData[0];
		Webber_CAN_ConfigFrame.thermalRunaway_dT_Threshold 		= CAN_STD_RxData[1];
		Webber_CAN_ConfigFrame.thermalRunawayTriggerDelay 		= (((uint16_t)CAN_STD_RxData[3] << 8) | (uint16_t)CAN_STD_RxData[2]);
		Webber_CAN_ConfigFrame.highTempFaultThreshold 			= CAN_STD_RxData[4];
		Webber_CAN_ConfigFrame.highTempFaultTriggerDelay 		= (((uint16_t)CAN_STD_RxData[6] << 8) | (uint16_t)CAN_STD_RxData[5]);
		Webber_CAN_ConfigFrame.thermalRunawayRecoveryThreshold	= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x20D)
	{
		Webber_CAN_ConfigFrame.currentGain = (((uint32_t)CAN_STD_RxData[3] << 24) | ((uint32_t)CAN_STD_RxData[2] << 16) | ((uint32_t)CAN_STD_RxData[1] << 8) | (uint32_t)CAN_STD_RxData[0]);
		Webber_CAN_ConfigFrame.reserveByte_2[0]						= CAN_STD_RxData[4];
		Webber_CAN_ConfigFrame.reserveByte_2[1]						= CAN_STD_RxData[5];
		Webber_CAN_ConfigFrame.reserveByte_2[2]						= CAN_STD_RxData[6];
		Webber_CAN_ConfigFrame.reserveByte_2[3]						= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x20E)
	{
		Webber_CAN_ConfigFrame.POV_Threshold 			= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_ConfigFrame.POV_RecoveryThreshold 	= (((uint16_t)CAN_STD_RxData[3] << 8) | (uint16_t)CAN_STD_RxData[2]);
		Webber_CAN_ConfigFrame.PUV_Threshold 			= (((uint16_t)CAN_STD_RxData[5] << 8) | (uint16_t)CAN_STD_RxData[4]);
		Webber_CAN_ConfigFrame.PUV_RecoveryThreshold 	= (((uint16_t)CAN_STD_RxData[7] << 8) | (uint16_t)CAN_STD_RxData[6]);
	}
	else if(CAN_STD_RxHeader.Identifier == 0x20F)
	{
		Webber_CAN_ConfigFrame.reserveByte_3[0] 	= CAN_STD_RxData[0];
		Webber_CAN_ConfigFrame.reserveByte_3[1] 	= CAN_STD_RxData[1];
		Webber_CAN_ConfigFrame.reserveByte_3[2] 	= CAN_STD_RxData[2];
		Webber_CAN_ConfigFrame.reserveByte_3[3] 	= CAN_STD_RxData[3];
		Webber_CAN_ConfigFrame.BMS_ConfigCount 		= (((uint16_t)CAN_STD_RxData[5] << 8) | (uint16_t)CAN_STD_RxData[4]);
		Webber_CAN_ConfigFrame.reserveByte_3[4] 	= CAN_STD_RxData[6];
		Webber_CAN_ConfigFrame.reserveByte_3[5] 	= CAN_STD_RxData[7];
	}
	else if(CAN_STD_RxHeader.Identifier == 0x210)
	{
		Webber_CAN_ConfigFrame.OCD_1_Threshold 			= (((uint16_t)CAN_STD_RxData[1] << 8) | (uint16_t)CAN_STD_RxData[0]);
		Webber_CAN_ConfigFrame.OCD_1_TriggerDelay 		= CAN_STD_RxData[2];
		Webber_CAN_ConfigFrame.OCD_2_Threshold 			= (((uint16_t)CAN_STD_RxData[4] << 8) | (uint16_t)CAN_STD_RxData[3]);
		Webber_CAN_ConfigFrame.OCC_2_Threshold 			= (((uint16_t)CAN_STD_RxData[6] << 8) | (uint16_t)CAN_STD_RxData[5]);
		Webber_CAN_ConfigFrame.OCC_1_Threshold 			= CAN_STD_RxData[7];

		Webber_CAN_ConfigFrameStatus = 1;
	}
	/*Webber CAN Configuration Readback from BMS section end*/
}

volatile uint8_t USART_Data_RX_Temp_Buffer;	/*written by @HAL_UART_RxCpltCallback, @start_BMS and read by @HAL_UART_RxCpltCallback*/

extern UART_HandleTypeDef huart2;

/******************User Config Update Section Start*******************/
//volatile uint8_t USART_Command_RX_Buffer[UART_RX_BUFFER_SIZE];	/*written by @HAL_UART_RxCpltCallback, @userCommandProcess and read by @HAL_UART_RxCpltCallback, @userCommandProcess*/
//
//volatile uint16_t USART_RX_Counter = 0;			/*written by @HAL_UART_RxCpltCallback, @userCommandProcess and read by @HAL_UART_RxCpltCallback, @userCommandProcess*/
//
//volatile int8_t frameStartingIndex = -1;

/******************User Config Update Section End*******************/

/******************Boot loader section start*******************/
volatile uint8_t USART_Bootloader_RX_Buffer[UART_RX_BUFFER_SIZE];	/*written by @HAL_UART_RxCpltCallback, @userCommandProcess and read by @HAL_UART_RxCpltCallback, @userCommandProcess*/

volatile uint16_t USART_Bootloader_RX_Counter = 0;			/*written by @HAL_UART_RxCpltCallback, @userCommandProcess and read by @HAL_UART_RxCpltCallback, @userCommandProcess*/

volatile int8_t bootloaderFrameStartingIndex = -1;

volatile uint32_t receiveAddress;

volatile uint8_t bootloaderModeRequest;
/******************Boot loader section end*******************/

extern volatile Struct_RTC_Data_From_SerialPort RTC_DataFromSerialPort;

extern volatile Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Rx_Frame;
extern volatile uint8_t UART_CommandRequestTransitStatus;

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	huart->Instance->ICR |= USART_ICR_TCBGTCF | USART_ICR_TXFECF | USART_ICR_IDLECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_ORECF;

	huart->Instance->RDR;
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	UNUSED(huart);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	/******************Boot loader section start*******************/
	USART_Bootloader_RX_Buffer[USART_Bootloader_RX_Counter] = USART_Data_RX_Temp_Buffer;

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
/******************Boot loader section end*******************/

	USART_RECEIVE_IT(&huart2, (uint8_t *)&USART_Data_RX_Temp_Buffer, 1);
}
/*************************** Serial communication related ISR callback end here ***************************/

/*********************************** Timer related ISR callback start here ********************************/

extern volatile uint8_t PWM_DataTransmitCompleteStatus;
void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
	HAL_TIM_PWM_Stop_DMA(htim, LED_TIM_CHANNEL);
	PWM_DataTransmitCompleteStatus = 1;
}


extern volatile uint8_t IgnitionKeyStatus;
extern volatile uint8_t chargerDetectionFlag;

extern volatile uint8_t IWDG_RelodeStaus;
static int32_t IWDG_RelodeTimeAccumulator = 0;
extern IWDG_HandleTypeDef hiwdg;

extern TIM_HandleTypeDef htim3;

#if(MICRO_SD_CARD_FEATURE_STATUS == FEATURE_ENABLE)
/*SD Card related variable section start*/
static volatile uint8_t FAT_FsCounter = 0;
/*Written by @HAL_TIM_PeriodElapsedCallback and read by @HAL_TIM_PeriodElapsedCallback, @SD_RxDataBlock, @SD_disk_initialize*/
volatile uint8_t Timer1, Timer2;
/*Written by @HAL_TIM_PeriodElapsedCallback, @SD_Card_Initialize and read by @SD_Card_Initialize*/
volatile uint32_t uSD_CardRetryAccumulator;
extern volatile Struct_Config_File config_File;
/*SD Card related variable section end*/
#endif /*MICRO_SD_CARD_FEATURE_STATUS*/

volatile uint32_t taskLoopSpeedAccumulator;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM1)	/*2 mSec time interval continuous timer*/
	{

		OTA_CommunicationTimeoutAccumulator += 2;

		/******SD card section start******/
#if (MICRO_SD_CARD_FEATURE_STATUS == FEATURE_ENABLE)
		FAT_FsCounter += 1;
		if(FAT_FsCounter >= 10)
		{
			FAT_FsCounter = 0;

			if(Timer1 > 0)
			{
				Timer1 --;
			}

			if(Timer2 > 0)
			{
				Timer2 --;
			}
		}
#endif /*MICRO_SD_CARD_FEATURE_STATUS*/
		/******SD card section End******/

		upTime += 2;

		taskLoopSpeedAccumulator += 2;
	}

	if(htim->Instance == TIM3)	/*80 mSec time interval single pulse timer*/
	{
		HAL_TIM_Base_Stop_IT(&htim3);
	}

	if(htim->Instance == TIM4)	/*100 mSec time interval continuous timer*/
	{

		HEART_BEAT_LED_Toggle();
#if(MICRO_SD_CARD_FEATURE_STATUS == FEATURE_ENABLE)
	    if(config_File.SD_CardStatus != FR_OK)
	    {
	    	uSD_CardRetryAccumulator += 100;
	    }
	    else
	    {
	    	uSD_CardRetryAccumulator = 0;
	    }
#endif /*MICRO_SD_CARD_FEATURE_STATUS*/

	    /**************uSD Card Data Backup Section start******************/
	    if(uSD_CardDataRetrievRequestStatus == 1)
	    {
	    	uSD_CardDataRetrieveTimeoutAccumulator += 100;

	    	if(uSD_CardDataRetrieveTimeoutAccumulator >= SD_CARD_TIMEOUT)
	    	{
	    		uSD_CardDataRetrievRequestStatus = 0;
	    		uSD_CardDataRetrieveTimeoutAccumulator = 0;
	    		uSD_Card_SlaveStatus.connectionStatus = 0;
	    	}
	    }
	    /**************uSD Card Data Backup Section end******************/

		/*****IWDG timer reload section start here*****/
		if((IWDG_RelodeStaus == 1)/* && (bootloaderModeRequest == 0)*/)
		{
			/*Reloads IWDG counter*/
			hiwdg.Instance->KR = IWDG_KEY_RELOAD;

			IWDG_RelodeTimeAccumulator = 0;
			IWDG_RelodeStaus = 0;
		}
		else if((IWDG_RelodeStaus == 0) && (IWDG_RelodeTimeAccumulator <= 10000) /*&& (bootloaderModeRequest == 0)*/)
		{
			/*Reloads IWDG counter*/
			hiwdg.Instance->KR = IWDG_KEY_RELOAD;

			IWDG_RelodeTimeAccumulator += 100;
		}
		else
		{
			/*After 10 Sec if BMS could not established communication then the Watch-dog fault is triggered and restart the BMS*/
		}
		/*****IWDG timer reload section end here*****/
	}
}
/*********************************** Timer related ISR callback end here ********************************/

#if 0
/****************************** GPIO PORT related ISR callback start here *******************************/

void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{

}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{

}
/****************************** GPIO PORT related ISR callback end here *******************************/
#endif
