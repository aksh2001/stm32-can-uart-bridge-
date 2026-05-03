/*
 * task_update.c
 *
 *  Created on: Jan 4, 2023
 *      Author: Admin
 */

#include <string.h>
#include "task_update.h"

#include "bms_serial_can_communication_update.h"
#include "ota_update.h"
#include "sd_card_update.h"
#include "uart_command_update.h"
#include "sd_card_data_retrieve_update.h"
#include "generic_can_tool_update.h"
#include "ws2812x_led_update.h"

int16_t check_CAN_StatusUsingDirtydelay(uint32_t loopCounts, uint32_t waitCounts);
FRESULT uSD_CardMount();
void controllerOnlyRestart(void);

int8_t sdCardOpenStatus = 0;

int32_t ActualCurrent = 0;
int32_t BMS_ReadCurrent = 0;

volatile float BMS_CC_Gain;
volatile uint8_t BMS_CC_GainStatus = 0;
volatile float user_CC_Gain;

float newGain = 0;

static uint8_t CAN_Tx_Data[CLIENT_DATA_LENGTH];

FIL 	liveLogfil;
static FRESULT returnStatus;
uint8_t logBuffer[1024];
static UINT btw, bw;

volatile Enum_CAN_Tool_Present_Operation toolPresentOperation;
uint8_t actualCurrentReceiveStatus, BMS_CurrentReceiveStatus;

static int32_t liveLog_LED_Accumulator;
/*********************extern variables section start*********************/
extern volatile uint8_t IWDG_RelodeStaus;
#if (MICRO_SD_CARD_FEATURE_STATUS == FEATURE_ENABLE)
extern volatile Struct_Data_File binary_File;
#endif /*MICRO_SD_CARD_FEATURE_STATUS*/

extern volatile uint8_t slaveConnectionStatus;
extern volatile int32_t OTA_CommunicationTimeoutAccumulator;
extern volatile uint8_t fileUploadCompleteStatus;
extern volatile Struct_OTA_Status OTA_MasterStatus;
extern volatile Struct_OTA_Status OTA_SlaveStatus;
extern volatile Struct_OTA_Bin_Block OTA_BinaryBlock;
extern volatile int32_t OTA_CommunicationTimeoutAccumulator;

extern volatile uint8_t masterConnectionStatus;
extern volatile uint8_t accpetDataBlockStatus;
extern volatile uint8_t startApplicationStatus;

extern volatile uint32_t applicationCodeCRC;
extern volatile uint32_t totalBinaryFileSize;
extern volatile uint8_t slaveDataReceiveModeStatus;
extern volatile FRESULT uSD_CardMountStatus;

extern FDCAN_HandleTypeDef * HAL_CAN;
extern volatile FDCAN_TxHeaderTypeDef TxHeader;

extern uint8_t liveDataLogRequest;
extern volatile Struct_Webber_CAN_Frame_Data Webber_CAN_FrameData;
extern volatile FRESULT uSD_CardMountStatus;
extern volatile uint8_t Webber_CAN_FrameStatus;
extern volatile Struct_BMS_Data BMS_Data;
extern volatile uint8_t CAN_DataReceiveStatus;
extern volatile uint32_t upTime, previousUptime;
extern volatile uint8_t toolStatus_LED[];


extern volatile Struct_APP_UART_Command APP_UART_Command;
extern volatile Struct_APP_UART_Command_Response APP_UART_Command_Response;
extern volatile Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Rx_Frame;
extern volatile Enum_APP_Commands AppCommands;
extern volatile Enum_APP_SubCommand_CURRENT_CALIBRATION AppSubCommandCurrentCalibration;
extern volatile Enum_APP_SubCommand_LOCAL_STORAGE_OPERATION AppSubCommandLocalStorageOperation;
extern volatile Enum_APP_SubCommand_INPUT_SIGNAL_CONTROL AppSubCommandInputSignalControl;
extern volatile Enum_APP_SubCommand_BMS_DATA_FRAME AppSubcommand_BMS_DataFrame;
extern volatile uint8_t generic_CAN_Tool_Status;
/*********************extern variables section end*********************/

void transmit_SOC(uint8_t SOC)
{
	CAN_Tx_Data[0] = 0x10;
	CAN_Tx_Data[1] = SOC;
	CAN_Tx_Data[2] = 0;
	CAN_Tx_Data[3] = 0;
	CAN_Tx_Data[4] = 0;
	CAN_Tx_Data[5] = 0;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0x1A;

	TxHeader.Identifier = 0x18100000;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	HAL_Delay(2);
}

void get_CC_Gain(void)
{
	CAN_Tx_Data[0] = 0;
	CAN_Tx_Data[1] = 0;
	CAN_Tx_Data[2] = 0;
	CAN_Tx_Data[3] = 0;
	CAN_Tx_Data[4] = 0;
	CAN_Tx_Data[5] = 0;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0;

	TxHeader.Identifier = 0x18000204;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	HAL_Delay(2);
}

void cycleCount_CAN_FrameTransmit(uint32_t cycleCount)
{
	CAN_Tx_Data[0] = 1;
	CAN_Tx_Data[1] = (cycleCount >> 0) & 0xFF;
	CAN_Tx_Data[2] = (cycleCount >> 8) & 0xFF;
	CAN_Tx_Data[3] = (cycleCount >> 16) & 0xFF;
	CAN_Tx_Data[4] = (cycleCount >> 24) & 0xFF;
	CAN_Tx_Data[5] = 0;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0;

	TxHeader.Identifier = 0x18100001U;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	HAL_Delay(2);
}

void set_CC_Gain(float new_CC_Gain)
{
	CAN_Tx_Data[0] = ((uint32_t)(new_CC_Gain * 1000000) >> 0) & 0xFF;
	CAN_Tx_Data[1] = ((uint32_t)(new_CC_Gain * 1000000) >> 8) & 0xFF;
	CAN_Tx_Data[2] = ((uint32_t)(new_CC_Gain * 1000000) >> 16) & 0xFF;
	CAN_Tx_Data[3] = ((uint32_t)(new_CC_Gain * 1000000) >> 24) & 0xFF;
	CAN_Tx_Data[4] = 0;
	CAN_Tx_Data[5] = 0;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0;

	TxHeader.Identifier = 0x18000203U;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	HAL_Delay(2);
}

void firmwareUpdateTask(void)
{
	uint32_t LED_ControlAccumulator = 0;
	printf("Accessing uSD Card\r\n");
	HAL_Delay(100);
	uSD_CardMount();

	if(uSD_CardMountStatus == FR_OK)
	{
		printf("Connecting to BMS, wait for at-least 60 seconds..\r\n");

		while(fileUploadCompleteStatus == 0)
		{
			if(binary_File.SD_CardStatus == FR_OK)
			{
//				controllerOnlyRestart();	/*To avoid AFE watch-dog timeout*/
//				HAL_Delay(500);
				transmitBroadcastSignal();

				if(slaveConnectionStatus == 1)
				{
					printf("Flashing the firmware..\r\n");

					sendBinaryFile();
				}

				if(fileUploadCompleteStatus == 1)
				{
					SF_LED_Clear();
					PF_LED_Set();

					WEC_STD_Library_memset((void *)&OTA_MasterStatus, 0, sizeof(OTA_MasterStatus));

					WEC_STD_Library_memset((void *)&OTA_SlaveStatus, 0, sizeof(OTA_SlaveStatus));

					WEC_STD_Library_memset((void *)&OTA_BinaryBlock, 0, sizeof(OTA_BinaryBlock));

					OTA_CommunicationTimeoutAccumulator = 0;

					masterConnectionStatus = 0;
					accpetDataBlockStatus = 0;
					startApplicationStatus = 0;

					applicationCodeCRC = 0;
					totalBinaryFileSize = 0;

					slaveConnectionStatus = 0;

					slaveDataReceiveModeStatus = 0;

					f_close((FIL *)&binary_File.fil);
					WEC_STD_Library_memset((void *)&binary_File, 0, sizeof(binary_File));
				}
				HAL_Delay(50);

				LED_ControlAccumulator += 50;
				if(LED_ControlAccumulator >= 500)
				{
					LED_ControlAccumulator = 0;
					toolStatus_LED[1] ^= 1;
					SF_LED_Toggle();
				}
				WS2812x_LED_Indication(100, 1, 500);

				IWDG_RelodeStaus = 1;
			}
			else
			{
				binary_File.SD_CardStatus = uSD_CardMount();
				HAL_Delay(1000);

				IWDG_RelodeStaus = 1;
			}

			if(OTA_CommunicationTimeoutAccumulator >= OTA_COMMUNICATION_TIMEOUT)
			{
				slaveConnectionStatus = 0;
			}

			//taskValue = No_Task;
		}

		toolStatus_LED[1] = 0;
		SF_LED_Clear();

		fileUploadCompleteStatus = 0;
	}
	else
	{
		printf("uSD Card Mount Problem\r\n");
	}
}

void transmit_RTC_TimeAndDate_To_BMS(Struct_RTC_Data_From_SerialPort RTC_DataFromSerialPort)
{
	CAN_Tx_Data[0] = ((RTC_Date.Year + 2000) >> 0) & 0xFF;
	CAN_Tx_Data[1] = ((RTC_Date.Year + 2000) >> 8) & 0xFF;
	CAN_Tx_Data[2] = RTC_Date.Month;
	CAN_Tx_Data[3] = RTC_Date.Date;
	CAN_Tx_Data[4] = RTC_Date.WeekDay;
	CAN_Tx_Data[5] = 0;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0;

	TxHeader.Identifier = 0x18000003;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	HAL_Delay(2);

	CAN_Tx_Data[0] = RTC_Time.Hours;
	CAN_Tx_Data[1] = RTC_Time.Minutes;
	CAN_Tx_Data[2] = RTC_Time.Seconds;
	CAN_Tx_Data[3] = (RTC_DataFromSerialPort.mSeconds >> 0) & 0xFF;
	CAN_Tx_Data[4] = (RTC_DataFromSerialPort.mSeconds >> 8) & 0xFF;
	CAN_Tx_Data[5] = RTC_DataFromSerialPort.Hour_Format;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0;

	TxHeader.Identifier = 0x18000004;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);
}

void logLiveData(void)
{
	if(liveDataLogRequest == 0)
	{
		printf("Live data log request is selected..\r\n");
		uSD_CardMount();

		if(uSD_CardMountStatus == FR_OK)
		{
			f_close((FIL *)&liveLogfil);
			HAL_Delay(1000);
			/* Open file to write/ create a file if it doesn't exist */
			returnStatus = f_open((FIL *)&liveLogfil, (const TCHAR*)"liveLog.csv", FA_WRITE | FA_OPEN_EXISTING | FA_OPEN_APPEND);

			if((returnStatus == FR_OK))
			{
				printf("liveLog.csv file is opened..\r\n");

				HAL_Delay(1000);	/*Wait to detect CAN frame*/

				/*Ampere CAN frame*/
				if((CAN_DataReceiveStatus == 1) && (Webber_CAN_FrameStatus == 0))
				{
					WEC_STD_Library_sprintf((char *)logBuffer, "CAN_Tool_SW, Time, BMS_Status, BAT_Volt, BAT_Current, Shown SOC, SOH, SOP, AFE_Temp, PDU_Temp, COV, CUV, POV, PUV, Deep_DSG, OT, UT, SF, OTF, UTF, OCC, OCD, SCD, OpenWire, PF, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "MaxCell_V, MinCell_V, Ah, C_Count, Full_Ah, Balancing 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, Wh, TimeToChg, DSG_Cur_CMD, Regen_CMD, ChargerStatus, LimpHomeMode, IGN_Key, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "TS1, TS2, TS3, TS4, TS5, TS6, MaxCellTemp, C1, C2, C3, C4, C5, C6, C7, C8, C9, C10, C11, C12, C13, C14, C15, C16, ThermalRunawayEventCount, CHG_Complete, High_TempFault, EarlyThermalRunAway, uSD_Card, Actual_SOC, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "TS1_Fail, TS2_Fail, TS3_Fail, TS4_Fail, TS5_Fail, TS6_Fail, FET_Fail, Pack_V, CHG_FET, DSG_FET, CFETF, DFETF, OTINT, SCDL, OCDL, RVRS_Fault, DSOP_Fault, SOV, SUV, Cell_1_Err, CV_LoopCorect, OCV_Correct, FET_TempFrom_AFE, OTC, OTD, UTC, UTD, UTF, AvgCellVolt, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "TS1_fail_C, TS2_fail_C, TS3_fail_C, TS4_fail_C, TS5_fail_C, TS6_fail_C, FET_Fail_C, FilterCur, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "BMS_SerialNumber, DebugRaw_Ah, RST_Count, Uptime, SystemState, Accumulated_Ah, LastCharge_SOC, LastChargeTime, Ah_Compensation, HW_V, SW, MR\r\n");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);
				}
				/*Webber CAN frame*/
				else
				{
					WEC_STD_Library_sprintf((char *)logBuffer, "CAN_Tool_SW, SerialNumber, DBG, UpTime, RST_Cnt, mAh, Pack_V, DTE, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "C1, C2, C3, C4, C5, C6, C7, C8, C9, C10, C11, C12, C13, C14, C15, C16, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "BAT_Volt, BAT_Cur, EarlyThermalRunAway, High_TempWarning, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "MaxCell_V, MinCell_V, Diff_V, AVG_V, uSD_Status, CHG_ConnectStatus, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "Balancing 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "SOC, SOH, CycleCount, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "IGN_Key, BMS_State, SystemState, CHG_Term_Status, CB_Timeout, Sleep, HandBrake, CHG_Detect, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "TS1, TS2, TS3, TS4, TS5, TS6, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "AFE_TS_U1, MOSFET_TS, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "CHG_FET, DSG_FET, SF, PF, COV, CUV, POV, PUV, OCC, OCD, SCD, OTC, OTD, OTF, OTINT, UTC, UTD, UTF, RVSR_Cur, CFETPF, DFETPF, SOV, SUV, OpenWire, SCDL, OCDL, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "PDU_From_AFE, TS1_fail_C, TS2_fail_C, TS3_fail_C, TS4_fail_C, TS5_fail_C, TS6_fail_C, FET_Fail_C, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "TS1_Fail, TS2_Fail, TS3_Fail, TS4_Fail, TS5_Fail, TS6_Fail, FET_Fail, ");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);

					WEC_STD_Library_sprintf((char *)logBuffer, "HW, SW, MR\r\n");
					btw = WEC_STD_Library_strlen((char *)logBuffer);
					f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
					HAL_Delay(5);
				}

			}
			else
			{
				printf("liveLog.csv file open is failed..\r\n");
			}
		}
		else
		{
			printf("uSD Card Mount Problem\r\n");
		}
		liveDataLogRequest = 1;
	}

	if((returnStatus == FR_OK) && (Webber_CAN_FrameStatus == 0))
	{
		WEC_STD_Library_sprintf((char *)logBuffer, ", %d, %d, %d, %d, %d, %d, ", upTime, BMS_Data.BMS_Status, (BMS_Data.BAT_Voltage * 10), (BMS_Data.BAT_Current * 10), BMS_Data.Shown_SOC, BMS_Data.SOH);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ",
				BMS_Data.SOP, (BMS_Data.AFE_Temp / 10), (BMS_Data.PDU_Temp / 10), ((BMS_Data.errorInfo >> 8) & 0x1), ((BMS_Data.errorInfo >> 9) & 0x1), ((BMS_Data.errorInfo >> 10) & 0x1), ((BMS_Data.errorInfo >> 11) & 0x1), ((BMS_Data.errorInfo >> 12) & 0x1), ((BMS_Data.errorInfo >> 13) & 0x1),
				((BMS_Data.errorInfo >> 14) & 0x1), ((BMS_Data.errorInfo >> 15) & 0x1), ((BMS_Data.errorInfo >> 1) & 0x1), ((BMS_Data.errorInfo >> 2) & 0x1), ((BMS_Data.errorInfo >> 3) & 0x1), ((BMS_Data.errorInfo >> 4) & 0x1), ((BMS_Data.errorInfo >> 5) & 0x1),
				((BMS_Data.errorInfo >> 6) & 0x1), ((BMS_Data.errorInfo >> 7) & 0x1));
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, ", BMS_Data.maxCellVoltage, BMS_Data.minCellVoltage, BMS_Data.availableCapacity, BMS_Data.CycleCount);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", BMS_Data.fullCapacity, ((BMS_Data.balancingStatus >> 0) & 0x1), ((BMS_Data.balancingStatus >> 1) & 0x1), ((BMS_Data.balancingStatus >> 2) & 0x1), ((BMS_Data.balancingStatus >> 3) & 0x1),
				((BMS_Data.balancingStatus >> 4) & 0x1), ((BMS_Data.balancingStatus >> 5) & 0x1), ((BMS_Data.balancingStatus >> 6) & 0x1), ((BMS_Data.balancingStatus >> 7) & 0x1), ((BMS_Data.balancingStatus >> 8) & 0x1), ((BMS_Data.balancingStatus >> 9) & 0x1), ((BMS_Data.balancingStatus >> 10) & 0x1),
				((BMS_Data.balancingStatus >> 11) & 0x1), ((BMS_Data.balancingStatus >> 12) & 0x1), ((BMS_Data.balancingStatus >> 13) & 0x1), ((BMS_Data.balancingStatus >> 14) & 0x1), ((BMS_Data.balancingStatus >> 15) & 0x1), BMS_Data.availableEnergy, BMS_Data.timeToCharge);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, ", (BMS_Data.dischargeCurrentLimit * 10), (BMS_Data.regenerationCurrentLimit * 10), BMS_Data.chargerConnectionStatus, BMS_Data.limpHomeMode, BMS_Data.IgnitionStatus);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, ", BMS_Data.TS1_TempValue, BMS_Data.TS2_TempValue, BMS_Data.TS3_TempValue, BMS_Data.TS4_TempValue, BMS_Data.TS5_TempValue, BMS_Data.TS6_TempValue, BMS_Data.Max_TempValue);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", BMS_Data.Cell_1_Volt, BMS_Data.Cell_2_Volt, BMS_Data.Cell_3_Volt, BMS_Data.Cell_4_Volt, BMS_Data.Cell_5_Volt, BMS_Data.Cell_6_Volt, BMS_Data.Cell_7_Volt,
				BMS_Data.Cell_8_Volt, BMS_Data.Cell_9_Volt, BMS_Data.Cell_10_Volt, BMS_Data.Cell_11_Volt, BMS_Data.Cell_12_Volt, BMS_Data.Cell_13_Volt, BMS_Data.Cell_14_Volt, BMS_Data.Cell_15_Volt, BMS_Data.Cell_16_Volt, BMS_Data.thermalRunawayEventCounter);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, ", BMS_Data.chargerCompleteStatus, BMS_Data.HighTempStatus, BMS_Data.ThermalRunawayEarlyWarningStatus, BMS_Data.SD_CardStatus, BMS_Data.Actual_SOC);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ",
				((BMS_Data.temperatureSensorFailureStatus >> 5) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 0) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 1) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 2) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 3) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 4) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 6) & 0x1),
				BMS_Data.outputVoltage * 1000, ((BMS_Data.BMS_Status_1 >> 1) & 0x1), ((BMS_Data.BMS_Status_1 >> 0) & 0x1), ((BMS_Data.BMS_Status_1 >> 2) & 0x1), ((BMS_Data.BMS_Status_1 >> 3) & 0x1), ((BMS_Data.BMS_Status_1 >> 4) & 0x1), ((BMS_Data.BMS_Status_1 >> 5) & 0x1), ((BMS_Data.BMS_Status_1 >> 6) & 0x1),
				((BMS_Data.BMS_Status_2 >> 0) & 0x1), ((BMS_Data.BMS_Status_2 >> 1) & 0x1), ((BMS_Data.BMS_Status_2 >> 3) & 0x1), ((BMS_Data.BMS_Status_2 >> 4) & 0x1), ((BMS_Data.BMS_Status_2 >> 5) & 0x1), ((BMS_Data.BMS_Status_2 >> 6) & 0x1), ((BMS_Data.BMS_Status_2 >> 7) & 0x1), BMS_Data.PDU_TempFrom_AFE,
				((BMS_Data.BMS_Status_3 >> 0) & 0x1), ((BMS_Data.BMS_Status_3 >> 1) & 0x1), ((BMS_Data.BMS_Status_3 >> 2) & 0x1), ((BMS_Data.BMS_Status_3 >> 3) & 0x1), ((BMS_Data.BMS_Status_3 >> 4) & 0x1), BMS_Data.averageCellVolt);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, ", BMS_Data.cellTemperatureSensorFailureEventCounter[0], BMS_Data.cellTemperatureSensorFailureEventCounter[1], BMS_Data.cellTemperatureSensorFailureEventCounter[2],
				BMS_Data.cellTemperatureSensorFailureEventCounter[3], BMS_Data.cellTemperatureSensorFailureEventCounter[4], BMS_Data.cellTemperatureSensorFailureEventCounter[4], BMS_Data.FET_TemperatureSensorFailureEventCounter);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d.%d.%d.%d, %d\r\n", BMS_Data.filteredCurrent, BMS_Data.BMS_SerialNumber, BMS_Data.debugRaw_Ah, BMS_Data.restartCount, BMS_Data.totalUptimeInSeconds, BMS_Data.systemState, BMS_Data.accumulatedCharge,
				(int)BMS_Data.lastContinuousCharge_SOC, (int)BMS_Data.accumulatedCharge, (int)BMS_Data.debug_Ah_Compensation,
				BMS_Data.HW_Version, BMS_Data.Client_ID, BMS_Data.Series, BMS_Data.SW_Updates, BMS_Data.ConfigModifyCount, BMS_Data.SW_MinorRevision);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		f_sync((FIL *)&liveLogfil);

		if(btw != bw)
		{
			liveDataLogRequest = 0;
			printf("UpTime: %u, Failed\r\n", (unsigned int)upTime);
		}
		else
		{
			//printf("UpTime: %u\r\n", (unsigned int)upTime);
			SF_LED_Toggle();

			liveLog_LED_Accumulator += 500;
			if(liveLog_LED_Accumulator >= 2500)
			{
				liveLog_LED_Accumulator = 0;

				toolStatus_LED[1] ^= 1;
				WS2812x_LED_Indication(100, 1, 500);
			}
		}

		WEC_STD_Library_memset((void *)logBuffer, 0, sizeof(logBuffer));
		btw = 0;
		bw = 0;

	}
	else if((returnStatus == FR_OK) && (Webber_CAN_FrameStatus == 1))
	{
		Webber_CAN_FrameStatus = 0;
		CAN_DataReceiveStatus = 0;

		WEC_STD_Library_sprintf((char *)logBuffer, "%u, %d, %d, %u, %d, %d, %d, ", Webber_CAN_FrameData.BMS_SerialNumber, Webber_CAN_FrameData.DBG_Raw_Ah, Webber_CAN_FrameData.upTimeInSeconds, Webber_CAN_FrameData.restartCount,
				Webber_CAN_FrameData.accumulatedCharge, (int)(Webber_CAN_FrameData.packVolt * 10), Webber_CAN_FrameData.DTE);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", Webber_CAN_FrameData.Cell_1_Volt, Webber_CAN_FrameData.Cell_2_Volt, Webber_CAN_FrameData.Cell_3_Volt, Webber_CAN_FrameData.Cell_4_Volt,
				Webber_CAN_FrameData.Cell_5_Volt, Webber_CAN_FrameData.Cell_6_Volt, Webber_CAN_FrameData.Cell_7_Volt, Webber_CAN_FrameData.Cell_8_Volt,
				Webber_CAN_FrameData.Cell_9_Volt, Webber_CAN_FrameData.Cell_10_Volt, Webber_CAN_FrameData.Cell_11_Volt, Webber_CAN_FrameData.Cell_12_Volt,
				Webber_CAN_FrameData.Cell_13_Volt, Webber_CAN_FrameData.Cell_14_Volt, Webber_CAN_FrameData.Cell_15_Volt, Webber_CAN_FrameData.Cell_16_Volt);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, ", Webber_CAN_FrameData.BAT_Voltage * 10, Webber_CAN_FrameData.BAT_Current, Webber_CAN_FrameData.ThermalRunawayEarlyWarningStatus, Webber_CAN_FrameData.HighTempStatus,
				Webber_CAN_FrameData.maxCellVoltage, Webber_CAN_FrameData.minCellVoltage, Webber_CAN_FrameData.diffCellVoltage, Webber_CAN_FrameData.AverageCellVoltage);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", Webber_CAN_FrameData.SD_CardStatus, Webber_CAN_FrameData.chargerConnectionStatus, ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 0) & 0x1),
				((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 1) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 2) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 3) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 4) & 0x1),
				((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 5) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 6) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 7) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 8) & 0x1),
				((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 9) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 10) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 11) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 12) & 0x1),
				((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 13) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 14) & 0x1), ((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 15) & 0x1));
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", Webber_CAN_FrameData.Actual_SOC, Webber_CAN_FrameData.SOH, Webber_CAN_FrameData.CycleCount, Webber_CAN_FrameData.IgnitionStatus, Webber_CAN_FrameData.BMS_State, Webber_CAN_FrameData.BMS_InternalState, Webber_CAN_FrameData.chargerCompleteStatus, Webber_CAN_FrameData.cellBalancingTimeoutStatus,
				Webber_CAN_FrameData.sleepStatus, Webber_CAN_FrameData.handBrake, Webber_CAN_FrameData.chargerDetect);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, ", Webber_CAN_FrameData.TS1_TempValue, Webber_CAN_FrameData.TS2_TempValue, Webber_CAN_FrameData.TS3_TempValue, Webber_CAN_FrameData.TS4_TempValue, Webber_CAN_FrameData.TS5_TempValue, Webber_CAN_FrameData.TS6_TempValue);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", Webber_CAN_FrameData.AFE_TempValue, Webber_CAN_FrameData.PDU_TempValue,
				Webber_CAN_FrameData.CHG_FET_Status, Webber_CAN_FrameData.DSG_FET_Status, Webber_CAN_FrameData.safetyFaultStatus, Webber_CAN_FrameData.permanentFaultStatus,
				((Webber_CAN_FrameData.SF_ErrorInfo  >> 0) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 1) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 2) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 3) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 4) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 5) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 6) & 0x1),
				((Webber_CAN_FrameData.SF_ErrorInfo  >> 7) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 8) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 9) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 10) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 11) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 12) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 14) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 15) & 0x1));
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, ", ((Webber_CAN_FrameData.PF_ErrorInfo  >> 0) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 1) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 2) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 3) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 4) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 5) & 0x1),
				((Webber_CAN_FrameData.PF_ErrorInfo  >> 6) & 0x1));
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", Webber_CAN_FrameData.PDU_TempFrom_AFE, Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[0], Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[1], Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[2],
				Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[3], Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[4], Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[5], Webber_CAN_FrameData.FET_TemperatureSensorFailureEventCounter, ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 0) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 1) & 0x1),
				((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 2) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 3) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 4) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 5) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 6) & 0x1));
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		WEC_STD_Library_sprintf((char *)logBuffer, "%d, %d:%d:%d:%d, %d \r\n", Webber_CAN_FrameData.HW_Version,
				Webber_CAN_FrameData.CV_Client_ID, Webber_CAN_FrameData.CV_Series, Webber_CAN_FrameData.CV_Updates, Webber_CAN_FrameData.CV_ConfigModifyCount, Webber_CAN_FrameData.CV_MinorUpdates);
		btw = WEC_STD_Library_strlen((char *)logBuffer);
		f_write((FIL *)&liveLogfil, logBuffer, btw, &bw);
		HAL_Delay(5);

		f_sync((FIL *)&liveLogfil);

		if(btw != bw)
		{
			liveDataLogRequest = 0;
			printf("UpTime: %u, Failed\r\n", (unsigned int)upTime);
		}
		else
		{
			//printf("UpTime: %u\r\n", (unsigned int)upTime);
			SF_LED_Toggle();

			liveLog_LED_Accumulator += 500;
			if(liveLog_LED_Accumulator >= 2500)
			{
				liveLog_LED_Accumulator = 0;

				toolStatus_LED[1] ^= 1;
				WS2812x_LED_Indication(100, 1, 500);
			}
		}

		WEC_STD_Library_memset((void *)logBuffer, 0, sizeof(logBuffer));
		btw = 0;
		bw = 0;
	}

}

void currentCalibrationTask(void)
{
	if(AppSubCommandCurrentCalibration == APP_SUB_CMD_ACTUAL_CURRENT)
	{
		actualCurrentReceiveStatus = 1;
		ActualCurrent = APP_UART_Command.data;

		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
	}
	else if(AppSubCommandCurrentCalibration == APP_SUB_CMD_BMS_READ_CURRENT)
	{
		BMS_CurrentReceiveStatus = 1;
		BMS_ReadCurrent = APP_UART_Command.data;

		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
	}

	if((actualCurrentReceiveStatus == 1) && (BMS_CurrentReceiveStatus == 1))
	{
		while(BMS_CC_GainStatus == 0)
		{
			get_CC_Gain();
			HAL_Delay(100);

			IWDG_RelodeStaus = 1;
		}

		HAL_Delay(10);
		printf("Present BMS CC_Gain: %d\r\n", (int)(BMS_CC_Gain * 1000000));
		HAL_Delay(10);

		BMS_CC_GainStatus = 0;

		newGain = (float)ActualCurrent / (float)BMS_ReadCurrent;

		user_CC_Gain = BMS_CC_Gain * newGain;

		set_CC_Gain((float)user_CC_Gain);
		HAL_Delay(10);
		set_CC_Gain((float)user_CC_Gain);

		printf("Updated CC_Gain: %d\r\n", (int)(user_CC_Gain * 1000000));
		HAL_Delay(10);

		user_CC_Gain = 0;

		actualCurrentReceiveStatus = 0;
		BMS_CurrentReceiveStatus = 0;

		APP_UART_Command_Response.data			= (int)(user_CC_Gain * 1000000);
		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
	}

}

void cycleCountUpdateTask(void)
{
	printf("Cycle Count Entered: %d\r\n", (int)APP_UART_Command.data);

	if(APP_UART_Command.data > 0)
	{
		cycleCount_CAN_FrameTransmit(APP_UART_Command.data);

		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
	}
	else
	{
		APP_UART_Command_Response.response 		= APP_CMD_NACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_WRONG_DATA;
	}

	APP_UART_Command_Response.data			= APP_UART_Command.data;
	APP_UART_Command_Response.dataStatus 	= 1;
}

void UserControlOperationTask(void)
{
	if(AppCommands == APP_CMD_BMS_SERIAL_NUMBER)
	{
		CAN_Tx_Data[0] = 2;
		CAN_Tx_Data[1] = 0;
	}
	else if((AppCommands == APP_CMD_LOCAL_STORAGE_OPERATION) && (AppSubCommandLocalStorageOperation == APP_SUB_CMD_EEPROM_DATA_ERASE))
	{
		CAN_Tx_Data[0] = 4;
		CAN_Tx_Data[1] = 0;
	}
	else if(AppCommands == APP_CMD_USER_CONFIG_ERASE)
	{
		CAN_Tx_Data[0] = 5;
		CAN_Tx_Data[1] = 0;
	}
	else if(AppCommands == APP_CMD_CAPACITY_TEST_MODE)
	{
		CAN_Tx_Data[0] = 6;
		CAN_Tx_Data[1] = APP_UART_Command.data;
	}
	else if(AppCommands == APP_CMD_BMS_SHUTDOWN)
	{
		CAN_Tx_Data[0] = 10;
		CAN_Tx_Data[1] = 1;
	}

	CAN_Tx_Data[2] = 0;
	CAN_Tx_Data[3] = 0;

	if(AppCommands == APP_CMD_BMS_SERIAL_NUMBER)
	{
		CAN_Tx_Data[4] = (APP_UART_Command.data >> 0) & 0xFF;
		CAN_Tx_Data[5] = (APP_UART_Command.data >> 8) & 0xFF;
		CAN_Tx_Data[6] = (APP_UART_Command.data >> 16) & 0xFF;
		CAN_Tx_Data[7] = (APP_UART_Command.data >> 24) & 0xFF;
	}
	else
	{
		CAN_Tx_Data[4] = 0;
		CAN_Tx_Data[5] = 0;
		CAN_Tx_Data[6] = 0;
		CAN_Tx_Data[7] = 0;
	}

	TxHeader.Identifier = 0x18100002;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	APP_UART_Command_Response.response 		= APP_CMD_ACK;
	APP_UART_Command_Response.failureCause	= APP_CMD_OK;
	APP_UART_Command_Response.dataStatus 	= 1;
}

void localStorageOperation()
{
	if(AppSubCommandLocalStorageOperation == APP_SUB_CMD_CHECK_AVAILABLE_DAYS)
	{
		printf("Reading Available days..\r\n");
		readNumberOfDaysAvailable();
	}
	else if(AppSubCommandLocalStorageOperation == APP_SUB_CMD_SPECIFIC_DAY_DATA)
	{
		printf("Reading single day data..\r\n");
		readSingleDayDataFromSlave(APP_UART_Command.data);
	}
	else if(AppSubCommandLocalStorageOperation == APP_SUB_CMD_MULTIPLE_DAY_DATA)
	{
		printf("Reading multiple days data..\r\n");
		readDaysDataFromSlave(APP_UART_Command.data);
	}
	else if(AppSubCommandLocalStorageOperation == APP_SUB_CMD_EEPROM_DATA_ERASE)
	{
		UserControlOperationTask();
	}

	APP_UART_Command_Response.response 		= APP_CMD_ACK;
	APP_UART_Command_Response.failureCause	= APP_CMD_OK;
	APP_UART_Command_Response.dataStatus 	= 1;
}

void BMS_InputSignalControlTask(void)
{
	if(AppSubCommandInputSignalControl == APP_SUB_CMD_IGNITION_CONTROL)
	{
		CAN_Tx_Data[0] = 1;
		CAN_Tx_Data[1] = APP_UART_Command.data;
		CAN_Tx_Data[2] = 0;
		CAN_Tx_Data[3] = 0;
	}
	else if(AppSubCommandInputSignalControl == APP_SUB_CMD_CHARGE_DETECT_CONTROL)
	{
		CAN_Tx_Data[0] = 0;
		CAN_Tx_Data[1] = 0;
		CAN_Tx_Data[2] = 1;
		CAN_Tx_Data[3] = APP_UART_Command.data;
	}

	CAN_Tx_Data[4] = 0;
	CAN_Tx_Data[5] = 0;
	CAN_Tx_Data[6] = 0;
	CAN_Tx_Data[7] = 0;

	TxHeader.Identifier = 0x18100002;
	HAL_FDCAN_AddMessageToTxFifoQ(HAL_CAN, (FDCAN_TxHeaderTypeDef *)&TxHeader, CAN_Tx_Data);

	/*check for dirty delay to complete the CAN data transfer*/
	check_CAN_StatusUsingDirtydelay(CAN_DIRTY_DELAY_WAIT_COUNT, CAN_DIRTY_DELAY_COUNTS);

	APP_UART_Command_Response.response 		= APP_CMD_ACK;
	APP_UART_Command_Response.failureCause	= APP_CMD_OK;
	APP_UART_Command_Response.dataStatus 	= 1;
}

void taskScheduleAndUpdate(int32_t loopSpeed)
{
	switch(AppCommands)
	{
	case APP_CMD_FIRMWARE_UPDATE:
		firmwareUpdateTask();
		HAL_Delay(100);
		CAN_DataReceiveStatus = 0;
		Webber_CAN_FrameStatus = 0;
		//IWDG_RelodeStaus = 1;
		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
		break;

	case APP_CMD_BMS_RESTART:
		controllerOnlyRestart();	/*To avoid AFE watch-dog timeout*/
		HAL_Delay(500);
		transmitBroadcastSignal();
		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
		break;

	case APP_CMD_BMS_SHUTDOWN:
		UserControlOperationTask();
		break;

	case APP_CMD_SOC_UPDATE:
		transmit_SOC((uint8_t)(APP_UART_Command.data & 0xFF));
		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
		break;

	case APP_CMD_CURRENT_CALIBRATION:
		currentCalibrationTask();
		break;

	case APP_CMD_CYCLE_COUNT_UPDATE:
		cycleCountUpdateTask();
		break;

	case APP_CMD_LOCAL_STORAGE_OPERATION:
		localStorageOperation();
		break;

	case APP_CMD_BMS_SERIAL_NUMBER:
		UserControlOperationTask();
		break;

	case APP_CMD_INPUT_SIGNAL_CONTROL:
		BMS_InputSignalControlTask();
		break;

	case APP_CMD_USER_CONFIG_ERASE:
		UserControlOperationTask();
		break;

	case APP_CMD_CAN_COMMUNICATION_SPEED:
		CAN_Speed_Task();
		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
		break;

	case APP_CMD_GENERIC_CAN_TOOL:
		if(APP_UART_Command.data == 1)
		{
			toolPresentOperation = TOOL_GENERIC_CAN_TOOL;
			generic_CAN_Tool_Status = 1;
		}
		else if(APP_UART_Command.data == 2)
		{
			toolPresentOperation = TOOL_IDLE;
			generic_CAN_Tool_Status = 0;
		}

		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
		break;

	case APP_CMD_BMS_CONFIGURATION_UPDATE:
		if(APP_UART_Command.data == 1)
		{
			toolPresentOperation = TOOL_BMS_CONFIG_UPDATE_MODE;
		}
		else if(APP_UART_Command.data == 2)
		{
			toolPresentOperation = TOOL_IDLE;
		}
		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;

		break;

	case APP_CMD_BMS_DATA_FRAME:
		if(AppSubcommand_BMS_DataFrame == APP_SUB_CMD_IDLE_FRAME)
		{
			toolPresentOperation = TOOL_IDLE;
		}
		else if(AppSubcommand_BMS_DataFrame == APP_SUB_CMD_STD_FRAME)
		{
			if(APP_UART_Command.data == 1)
			{
				toolPresentOperation = TOOL_STD_DATA_FRAME;
			}
			else if(APP_UART_Command.data == 2)
			{
				toolPresentOperation = TOOL_IDLE;
			}
		}
		else if(AppSubcommand_BMS_DataFrame == APP_SUB_CMD_ASCII_FRAME)
		{
			if(APP_UART_Command.data == 1)
			{
				toolPresentOperation = TOOL_ASCII_DATA_FRAME;
			}
			else if(APP_UART_Command.data == 2)
			{
				toolPresentOperation = TOOL_IDLE;
			}
		}

		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
		break;

	case APP_CMD_LIVE_DATA_LOG:
		//toolPresentOperation = TOOL_BMS_LIVE_DATA_LOG;
		if(APP_UART_Command.data == 1)
		{
			toolPresentOperation = TOOL_BMS_LIVE_DATA_LOG;
		}
		else if(APP_UART_Command.data == 2)
		{
			toolPresentOperation = TOOL_IDLE;

			toolStatus_LED[1] = 0;
		}

		APP_UART_Command_Response.response 		= APP_CMD_ACK;
		APP_UART_Command_Response.failureCause	= APP_CMD_OK;
		APP_UART_Command_Response.dataStatus 	= 1;
		break;

	case APP_CMD_CAPACITY_TEST_MODE:
		UserControlOperationTask();
		break;

	default:
		break;
	}
}
