/*
 * webber_app_update.c
 *
 *  Created on: May 29, 2023
 *      Author: Admin
 */

#include <stdio.h>

#include "main.h"
#include "wec_std_library.h"
#include "board_defines.h"
#include "peripherals.h"

#include "bms_serial_can_communication_update.h"
#include "uart_command_update.h"

int _write(int file, char *ptr, int len);

/*********************extern variables section start*********************/
extern UART_HandleTypeDef huart2;

static volatile uint8_t USART_Command_TX_Buffer[17];

extern volatile Struct_BMS_Data BMS_Data;
extern volatile const uint8_t *versionNumber;

extern volatile Struct_Webber_CAN_Frame_Data Webber_CAN_FrameData;
extern volatile uint8_t Webber_CAN_FrameStatus;

extern volatile Struct_Webber_CAN_Config_Frame Webber_CAN_ConfigFrame;
extern volatile uint8_t Webber_CAN_ConfigFrameStatus;

extern volatile Struct_APP_UART_Generic_Frame Struct_APP_UART_Generic_Tx_Frame;
/*********************extern variables section end*********************/

uint8_t checkSum(const uint8_t * ptr, uint8_t len)
{
	uint8_t i;
	uint8_t checkSum = 0;

	/*add checksum */
	for(i = 0; i < len; i ++)
	{
		checkSum += ptr[i];
	}

	/*make 1's compliment to store in checksum format*/
	checkSum = 0xff & ~checkSum;

	return checkSum ;
}
int16_t sendDataIn_ASCII_Format(int32_t loopSpeed, uint32_t upTime)
{

#if 0
	if(Webber_CAN_FrameStatus == 1)
	{
		Webber_CAN_FrameStatus = 0;

		printf("WEC_CAN_SW:%d.%d.%d.%d.%d, BMS_Ser_NO: %u, DBG: %d, UpTime: %u, RST_Cnt: %hu, Capacity: %d, Pack_V:%d, DTE: %hu, ", (int)CLIENT_UNQ_NUMBER, BMS_SERIES, (int)BMS_SOFTWARE_UPDATE, (int)BMS_CONFIG_MODIFY_COUNT, (int)BMS_MINOR_REVISION,
				(unsigned int)Webber_CAN_FrameData.BMS_SerialNumber, (int)Webber_CAN_FrameData.DBG_Raw_Ah, (unsigned int)Webber_CAN_FrameData.upTimeInSeconds, (unsigned short)Webber_CAN_FrameData.restartCount, (int)Webber_CAN_FrameData.accumulatedCharge,
				(int)(Webber_CAN_FrameData.packVolt * 10), (unsigned short)Webber_CAN_FrameData.DTE);

		printf("C1: %d, C2: %d, C3: %d, C4: %d, C5: %d, C6: %d, C7: %d, C8: %d, C9: %d, C10: %d, C11: %d, C12: %d, C13: %d, C14: %d, C15: %d, C16: %d, ", Webber_CAN_FrameData.Cell_1_Volt, Webber_CAN_FrameData.Cell_2_Volt, Webber_CAN_FrameData.Cell_3_Volt,
				Webber_CAN_FrameData.Cell_4_Volt, Webber_CAN_FrameData.Cell_5_Volt, Webber_CAN_FrameData.Cell_6_Volt, Webber_CAN_FrameData.Cell_7_Volt, Webber_CAN_FrameData.Cell_8_Volt, Webber_CAN_FrameData.Cell_9_Volt, Webber_CAN_FrameData.Cell_10_Volt,
				Webber_CAN_FrameData.Cell_11_Volt, Webber_CAN_FrameData.Cell_12_Volt, Webber_CAN_FrameData.Cell_13_Volt, Webber_CAN_FrameData.Cell_14_Volt, Webber_CAN_FrameData.Cell_15_Volt, Webber_CAN_FrameData.Cell_16_Volt);

		if(Webber_CAN_FrameData.BMS_Type == BMS_32S_CONTACTOR_TYPE)
		{
			printf("C17: %d, C18: %d, C19: %d, C20: %d, C21: %d, C22: %d, C23: %d, C24: %d, C25: %d, C26: %d, C27: %d, C28: %d, C29: %d, C30: %d, C31: %d, C32: %d, ", Webber_CAN_FrameData.Cell_17_Volt, Webber_CAN_FrameData.Cell_18_Volt, Webber_CAN_FrameData.Cell_19_Volt,
					Webber_CAN_FrameData.Cell_20_Volt, Webber_CAN_FrameData.Cell_21_Volt, Webber_CAN_FrameData.Cell_22_Volt, Webber_CAN_FrameData.Cell_23_Volt, Webber_CAN_FrameData.Cell_24_Volt, Webber_CAN_FrameData.Cell_25_Volt, Webber_CAN_FrameData.Cell_26_Volt,
					Webber_CAN_FrameData.Cell_27_Volt, Webber_CAN_FrameData.Cell_28_Volt, Webber_CAN_FrameData.Cell_29_Volt, Webber_CAN_FrameData.Cell_30_Volt, Webber_CAN_FrameData.Cell_31_Volt, Webber_CAN_FrameData.Cell_32_Volt);
		}

		printf("Volt: %d, Current: %d, EarlyThermalRunAway: %d, High_TempWarning: %d, ", (int)(Webber_CAN_FrameData.BAT_Voltage * 10), (int)Webber_CAN_FrameData.BAT_Current, (int)Webber_CAN_FrameData.ThermalRunawayEarlyWarningStatus, (int)Webber_CAN_FrameData.HighTempStatus);

		printf("MaxCell_V: %d, MinCell_V: %d, DiffCell_V: %d, AVgCell_V: %d, uSD_Card: %d, CAN_CHG_Connect: %d, ", (int)Webber_CAN_FrameData.maxCellVoltage, (int)Webber_CAN_FrameData.minCellVoltage, (int)Webber_CAN_FrameData.diffCellVoltage, (int)Webber_CAN_FrameData.AverageCellVoltage,
				 Webber_CAN_FrameData.SD_CardStatus, Webber_CAN_FrameData.chargerConnectionStatus);

		printf("CB_1_16: %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 0) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 1) & 0x1),
				(int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 2) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 3) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 4) & 0x1),
				(int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 5) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 6) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 7) & 0x1),
				(int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 8) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 9) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 10) & 0x1),
				(int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 11) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 12) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 13) & 0x1),
				(int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 14) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 15) & 0x1));

		if(Webber_CAN_FrameData.BMS_Type == BMS_32S_CONTACTOR_TYPE)
		{
			printf("CB_17_32: %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, ", (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 0) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 1) & 0x1),
					(int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 2) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 3) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 4) & 0x1),
					(int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 5) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 6) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 7) & 0x1),
					(int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 8) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 9) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 10) & 0x1),
					(int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 11) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 12) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 13) & 0x1),
					(int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 14) & 0x1), (int)((Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 15) & 0x1));
		}

		printf("SOC: %d, SOH: %d. C_Count: %d, Ign_Key: %d, BMS_State: %d, SystemState: %d, CHG_Term_Status: %d, CB_Timeout: %d, Sleep: %d, HandBrake: %d, CHG_Dect: %d, ", Webber_CAN_FrameData.Actual_SOC, Webber_CAN_FrameData.SOH, Webber_CAN_FrameData.CycleCount,
				Webber_CAN_FrameData.IgnitionStatus, Webber_CAN_FrameData.BMS_State, Webber_CAN_FrameData.BMS_InternalState, Webber_CAN_FrameData.chargerCompleteStatus, Webber_CAN_FrameData.cellBalancingTimeoutStatus,
				Webber_CAN_FrameData.sleepStatus, Webber_CAN_FrameData.handBrake, Webber_CAN_FrameData.chargerDetect);

		printf("TS1: %d, TS2: %d, TS3: %d, TS4: %d, TS5: %d, TS6: %d, AFE_TS: %d, PDU_TS: %d, ", Webber_CAN_FrameData.TS1_TempValue, Webber_CAN_FrameData.TS2_TempValue, Webber_CAN_FrameData.TS3_TempValue, Webber_CAN_FrameData.TS4_TempValue, Webber_CAN_FrameData.TS5_TempValue,
				Webber_CAN_FrameData.TS6_TempValue, Webber_CAN_FrameData.AFE_TempValue, Webber_CAN_FrameData.PDU_TempValue);

		if(Webber_CAN_FrameData.BMS_Type == BMS_32S_CONTACTOR_TYPE)
		{
			printf("TS7: %d, TS8: %d, TS9: %d, TS10: %d, TS11: %d, TS12: %d, AFE_U2_TS: %d, ", Webber_CAN_FrameData.TS7_TempValue, Webber_CAN_FrameData.TS8_TempValue, Webber_CAN_FrameData.TS9_TempValue, Webber_CAN_FrameData.TS10_TempValue, Webber_CAN_FrameData.TS11_TempValue,
					Webber_CAN_FrameData.TS12_TempValue, Webber_CAN_FrameData.AFE_U2_TempValue);
		}

		printf("CHG_FET: %d, DSG_FET: %d, SF: %d, PF: %d, COV: %d, CUV: %d, POV: %d, PUV: %d, OCC: %d, OCD: %d, SCD: %d, OTC: %d, OTD: %d, OTF: %d, OTINT: %d, UTC: %d, UTD: %d, UTF: %d, RVSR_Cur: %d, ",
				Webber_CAN_FrameData.CHG_FET_Status, Webber_CAN_FrameData.DSG_FET_Status, Webber_CAN_FrameData.safetyFaultStatus, Webber_CAN_FrameData.permanentFaultStatus, ((Webber_CAN_FrameData.SF_ErrorInfo  >> 0) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 1) & 0x1),
				((Webber_CAN_FrameData.SF_ErrorInfo  >> 2) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 3) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 4) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 5) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 6) & 0x1),
				((Webber_CAN_FrameData.SF_ErrorInfo  >> 7) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 8) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 9) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 10) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 11) & 0x1),
				((Webber_CAN_FrameData.SF_ErrorInfo  >> 12) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 14) & 0x1), ((Webber_CAN_FrameData.SF_ErrorInfo  >> 15) & 0x1));

		printf("CFETPF: %d, DFETPF: %d, SOV: %d, SUV: %d, OpenWire: %d, SCDL: %d, OCDL: %d, PDU_From_AFE: %d, ", ((Webber_CAN_FrameData.PF_ErrorInfo  >> 0) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 1) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 2) & 0x1),
				((Webber_CAN_FrameData.PF_ErrorInfo  >> 3) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 4) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 5) & 0x1), ((Webber_CAN_FrameData.PF_ErrorInfo  >> 6) & 0x1), Webber_CAN_FrameData.PDU_TempFrom_AFE);

		printf("TS1_Fail_C: %d, TS2_Fail_C: %d, TS3_Fail_C: %d, TS4_Fail_C: %d, TS5_Fail_C: %d, TS6_Fail_C: %d, FET_Fail_C: %d, TS1_Fail: %d, TS2_Fail: %d, TS3_Fail: %d, TS4_Fail: %d, TS5_Fail: %d, TS6_Fail: %d, FET_Fail: %d, ",
				Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[0], Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[1], Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[2], Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[3],
				Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[4], Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[5], Webber_CAN_FrameData.FET_TemperatureSensorFailureEventCounter, ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 0) & 0x1),
				((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 1) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 2) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 3) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 4) & 0x1),
				((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 5) & 0x1), ((Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus >> 6) & 0x1));

		if(Webber_CAN_FrameData.BMS_Type == BMS_32S_CONTACTOR_TYPE)
		{
			printf("TS7_Fail_C: %d, TS8_Fail_C: %d, TS9_Fail_C: %d, TS10_Fail_C: %d, TS11_Fail_C: %d, TS12_Fail_C: %d, TS7_Fail: %d, TS8_Fail: %d, TS9_Fail: %d, TS10_Fail: %d, TS11_Fail: %d, TS12_Fail: %d, ",
					Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[0], Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[1], Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[2], Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[3],
					Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[4], Webber_CAN_FrameData.TS_7_To_12_SensorFailureEventCounter[5], ((Webber_CAN_FrameData.TS_7_To_12_SensorFailureStatus >> 0) & 0x1),
					((Webber_CAN_FrameData.TS_7_To_12_SensorFailureStatus >> 1) & 0x1), ((Webber_CAN_FrameData.TS_7_To_12_SensorFailureStatus >> 2) & 0x1), ((Webber_CAN_FrameData.TS_7_To_12_SensorFailureStatus >> 3) & 0x1), ((Webber_CAN_FrameData.TS_7_To_12_SensorFailureStatus >> 4) & 0x1),
					((Webber_CAN_FrameData.TS_7_To_12_SensorFailureStatus >> 5) & 0x1));
		}
		printf("HW_V: %d, CV:%d:%d:%d:%d, MR:%d\r\n\n", Webber_CAN_FrameData.HW_Version, Webber_CAN_FrameData.CV_Client_ID, Webber_CAN_FrameData.CV_Series, Webber_CAN_FrameData.CV_Updates, Webber_CAN_FrameData.CV_ConfigModifyCount, Webber_CAN_FrameData.CV_MinorUpdates);

	}
	else
	{
		printf("WEC_CAN_SW:%d.%d.%d.%d.%d, Time: %u, BMS_Status: %d, Volt: %d, Cur: %d, Shown SOC: %d, SOH: %d, ", (int)CLIENT_UNQ_NUMBER, BMS_SERIES, (int)BMS_SOFTWARE_UPDATE, (int)BMS_CONFIG_MODIFY_COUNT, (int)BMS_MINOR_REVISION,
				(unsigned int)upTime, BMS_Data.BMS_Status, (BMS_Data.BAT_Voltage * 10), (BMS_Data.BAT_Current * 10), BMS_Data.Shown_SOC, BMS_Data.SOH);

		printf("SOP: %d, AFE_Temp: %d, PDU_Temp: %d, COV: %d, CUV: %d, POV: %d, PUV: %d, Deep_DSG: %d, OT: %d, UT: %d, SF: %d, OTF: %d, UTF: %d, OCC: %d, OCD: %d, SCD: %d, OpenWire: %d, PF: %d, ",
				BMS_Data.SOP, (BMS_Data.AFE_Temp / 10), (BMS_Data.PDU_Temp / 10), ((BMS_Data.errorInfo >> 8) & 0x1), ((BMS_Data.errorInfo >> 9) & 0x1), ((BMS_Data.errorInfo >> 10) & 0x1), ((BMS_Data.errorInfo >> 11) & 0x1), ((BMS_Data.errorInfo >> 12) & 0x1), ((BMS_Data.errorInfo >> 13) & 0x1),
				((BMS_Data.errorInfo >> 14) & 0x1), ((BMS_Data.errorInfo >> 15) & 0x1), ((BMS_Data.errorInfo >> 1) & 0x1), ((BMS_Data.errorInfo >> 2) & 0x1), ((BMS_Data.errorInfo >> 3) & 0x1), ((BMS_Data.errorInfo >> 4) & 0x1), ((BMS_Data.errorInfo >> 5) & 0x1),
				((BMS_Data.errorInfo >> 6) & 0x1), ((BMS_Data.errorInfo >> 7) & 0x1));

		printf("MaxCell_V: %d, MinCell_V: %d, Ah: %d, C_Count: %d, ", BMS_Data.maxCellVoltage, BMS_Data.minCellVoltage, BMS_Data.availableCapacity, BMS_Data.CycleCount);

		printf("Full_Ah: %d, Balancing: %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, Wh: %d, TimeToChg: %d, ", BMS_Data.fullCapacity, ((BMS_Data.balancingStatus >> 0) & 0x1), ((BMS_Data.balancingStatus >> 1) & 0x1), ((BMS_Data.balancingStatus >> 2) & 0x1), ((BMS_Data.balancingStatus >> 3) & 0x1),
				((BMS_Data.balancingStatus >> 4) & 0x1), ((BMS_Data.balancingStatus >> 5) & 0x1), ((BMS_Data.balancingStatus >> 6) & 0x1), ((BMS_Data.balancingStatus >> 7) & 0x1), ((BMS_Data.balancingStatus >> 8) & 0x1), ((BMS_Data.balancingStatus >> 9) & 0x1), ((BMS_Data.balancingStatus >> 10) & 0x1),
				((BMS_Data.balancingStatus >> 11) & 0x1), ((BMS_Data.balancingStatus >> 12) & 0x1), ((BMS_Data.balancingStatus >> 13) & 0x1), ((BMS_Data.balancingStatus >> 14) & 0x1), ((BMS_Data.balancingStatus >> 15) & 0x1), BMS_Data.availableEnergy, BMS_Data.timeToCharge);

		printf("DSG_Cur_CMD: %d, Regen_CMD: %d, ChargerStatus: %d, LimpHomeMode: %d, IGN_Key: %d, ", (BMS_Data.dischargeCurrentLimit * 10), (BMS_Data.regenerationCurrentLimit * 10), BMS_Data.chargerConnectionStatus, BMS_Data.limpHomeMode, BMS_Data.IgnitionStatus);

		printf("TS1: %d, TS2: %d, TS3: %d, TS4: %d, TS5: %d, TS6: %d, MaxCellTemp: %d, ", BMS_Data.TS1_TempValue, BMS_Data.TS2_TempValue, BMS_Data.TS3_TempValue, BMS_Data.TS4_TempValue, BMS_Data.TS5_TempValue, BMS_Data.TS6_TempValue, BMS_Data.Max_TempValue);

		printf("C1: %d, C2: %d, C3: %d, C4: %d, C5: %d, C6: %d, C7: %d, C8: %d, C9: %d, C10: %d, C11: %d, C12: %d, C13: %d, C14: %d, C15: %d, C16: %d, ThermalRunawayEventCount: %d, ", BMS_Data.Cell_1_Volt, BMS_Data.Cell_2_Volt, BMS_Data.Cell_3_Volt, BMS_Data.Cell_4_Volt, BMS_Data.Cell_5_Volt, BMS_Data.Cell_6_Volt, BMS_Data.Cell_7_Volt,
				BMS_Data.Cell_8_Volt, BMS_Data.Cell_9_Volt, BMS_Data.Cell_10_Volt, BMS_Data.Cell_11_Volt, BMS_Data.Cell_12_Volt, BMS_Data.Cell_13_Volt, BMS_Data.Cell_14_Volt, BMS_Data.Cell_15_Volt, BMS_Data.Cell_16_Volt, BMS_Data.thermalRunawayEventCounter);

		printf("CHG_Complete: %d, High_TempWarning: %d, EarlyThermalRunAway: %d, uSD_Card: %d, Actual_SOC: %d, ", BMS_Data.chargerCompleteStatus, BMS_Data.HighTempStatus, BMS_Data.ThermalRunawayEarlyWarningStatus, BMS_Data.SD_CardStatus, BMS_Data.Actual_SOC);

		printf("TS1_Fail: %d, TS2_Fail: %d, TS3_Fail: %d, TS4_Fail: %d, TS5_Fail: %d, TS6_Fail: %d, FET_Fail: %d, Pack_V: %d, CHG_FET: %d, DSG_FET: %d, CFETF: %d, DFETF: %d, OTINT: %d, SCDL: %d, OCDL: %d, ",
				((BMS_Data.temperatureSensorFailureStatus >> 5) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 0) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 1) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 2) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 3) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 4) & 0x1), ((BMS_Data.temperatureSensorFailureStatus >> 6) & 0x1),
				BMS_Data.outputVoltage * 1000, ((BMS_Data.BMS_Status_1 >> 1) & 0x1), ((BMS_Data.BMS_Status_1 >> 0) & 0x1), ((BMS_Data.BMS_Status_1 >> 2) & 0x1), ((BMS_Data.BMS_Status_1 >> 3) & 0x1), ((BMS_Data.BMS_Status_1 >> 4) & 0x1), ((BMS_Data.BMS_Status_1 >> 5) & 0x1), ((BMS_Data.BMS_Status_1 >> 6) & 0x1));

		printf("RVRS_Fault: %d, DSOP_Fault: %d, SOV: %d, SUV: %d, Cell_1_Err: %d, CV_LoopCorect: %d, OCV_Correct: %d, FET_TempFrom_AFE: %d, OTC:%d, OTD:%d, UTC:%d, UTD:%d, UTF: %d, AvgCellVolt: %d, ",
				((BMS_Data.BMS_Status_2 >> 0) & 0x1), ((BMS_Data.BMS_Status_2 >> 1) & 0x1), ((BMS_Data.BMS_Status_2 >> 3) & 0x1), ((BMS_Data.BMS_Status_2 >> 4) & 0x1), ((BMS_Data.BMS_Status_2 >> 5) & 0x1), ((BMS_Data.BMS_Status_2 >> 6) & 0x1), ((BMS_Data.BMS_Status_2 >> 7) & 0x1), BMS_Data.PDU_TempFrom_AFE,
				((BMS_Data.BMS_Status_3 >> 0) & 0x1), ((BMS_Data.BMS_Status_3 >> 1) & 0x1), ((BMS_Data.BMS_Status_3 >> 2) & 0x1), ((BMS_Data.BMS_Status_3 >> 3) & 0x1), ((BMS_Data.BMS_Status_3 >> 4) & 0x1), BMS_Data.averageCellVolt);

		printf("TS1_Fail_C: %d, TS2_Fail_C: %d, TS3_Fail_C: %d, TS4_Fail_C: %d, TS5_Fail_C: %d, TS6_Fail_C: %d, FET_Fail_C: %d, ", BMS_Data.cellTemperatureSensorFailureEventCounter[0], BMS_Data.cellTemperatureSensorFailureEventCounter[1], BMS_Data.cellTemperatureSensorFailureEventCounter[2],
				BMS_Data.cellTemperatureSensorFailureEventCounter[3], BMS_Data.cellTemperatureSensorFailureEventCounter[4], BMS_Data.cellTemperatureSensorFailureEventCounter[5], BMS_Data.FET_TemperatureSensorFailureEventCounter);

		printf("BMS_SerialNumber: %u, DebugRaw_Ah: %d, RST_Count: %d, Uptime: %d, SystemState: %d, Accumulated_Ah: %d, LastCharge_SOC: %d, LastChargeTime: %d, Ah_Compensation: %d, ", (unsigned int)BMS_Data.BMS_SerialNumber, (int)BMS_Data.debugRaw_Ah, (int)BMS_Data.restartCount, (int)BMS_Data.totalUptimeInSeconds, (int)BMS_Data.systemState, (int)BMS_Data.accumulatedCharge,
				(int)BMS_Data.lastContinuousCharge_SOC, (int)BMS_Data.accumulatedCharge, (int)BMS_Data.debug_Ah_Compensation);

		printf("FilterCurrent: %d, HW_V: %d, SW:%d.%d.%d.%d, MR:%d\r\n\n", BMS_Data.filteredCurrent, BMS_Data.HW_Version, BMS_Data.Client_ID, BMS_Data.Series, BMS_Data.SW_Updates, BMS_Data.ConfigModifyCount, BMS_Data.SW_MinorRevision);

	}

#endif
	return 0;
}
void sendConfigurationIn_Webber_App_Format()
{
	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_1;
    Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.numberOfCell;
    Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.bms_Ah_Capacity >> 0) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.bms_Ah_Capacity >> 8) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.COV_Threshold >> 0) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_ConfigFrame.COV_Threshold >> 8) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.COV_TriggerDelay;
    Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.COV_RecoveryThreshold >> 0) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_ConfigFrame.COV_RecoveryThreshold >> 8) & 0xFF;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_2;
    Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.COV_RecoveryDelay >> 0) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.COV_RecoveryDelay >> 8) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.CUV_Threshold >> 0) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.CUV_Threshold >> 8) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.CUV_TriggerDelay;
    Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.CUV_RecoveryThreshold >> 0) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.CUV_RecoveryThreshold >> 8) & 0xFF;
    Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.totalTemperatureSensor;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_3;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.cellDeepDischargeThreshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.cellDeepDischargeThreshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.reserveByte_1[0];	/*Reserved*/
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.reserveByte_1[1];	/*Reserved*/
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.reserveByte_1[2];	/*Reserved*/
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.chargeTerminationMinCellThreshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.chargeTerminationMinCellThreshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.OCC_1_TriggerDelay;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_4;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.chargeTerminationCurrent >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.chargeTerminationCurrent >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.OTC_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.OTC_RecoveryThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.OTC_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.OTD_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_ConfigFrame.OTD_RecoveryThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.OTD_TriggerDelay;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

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

	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_6;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.UTD_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_ConfigFrame.UTD_RecoveryThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.UTD_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_ConfigFrame.faultRecoveryDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_ConfigFrame.SOV_Threshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.SOV_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.SUV_Threshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_ConfigFrame.SUV_Threshold >> 8) & 0xFF;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_7;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.CB_maxVoltThreshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.CB_maxVoltThreshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.CB_minVoltThreshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.CB_minVoltThreshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.CB_startDelta;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_ConfigFrame.CB_stopDelta;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_ConfigFrame.CB_balancingON_Time;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.CB_balancingOFF_Time;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_8;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_ConfigFrame.thermalRunawayMaxTempThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_ConfigFrame.thermalRunaway_dT_Threshold;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.thermalRunawayTriggerDelay >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.thermalRunawayTriggerDelay >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_ConfigFrame.highTempFaultThreshold;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.highTempFaultTriggerDelay >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.highTempFaultTriggerDelay >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.thermalRunawayRecoveryThreshold;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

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

	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_10;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.POV_Threshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.POV_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_ConfigFrame.POV_RecoveryThreshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.POV_RecoveryThreshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_ConfigFrame.PUV_Threshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.PUV_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.PUV_RecoveryThreshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_ConfigFrame.PUV_RecoveryThreshold >> 8) & 0xFF;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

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

	Struct_APP_UART_Generic_Tx_Frame.address = BMS_CONFIG_TX_ID_12;
	Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_ConfigFrame.OCD_1_Threshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_ConfigFrame.OCD_1_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_ConfigFrame.OCD_1_TriggerDelay;
	Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_ConfigFrame.OCD_2_Threshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_ConfigFrame.OCD_2_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_ConfigFrame.OCC_2_Threshold >> 0) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_ConfigFrame.OCC_2_Threshold >> 8) & 0xFF;
	Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_ConfigFrame.OCC_1_Threshold;
	APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
}

void convertAmpereFrameToWebberFrame()
{
	if((Webber_CAN_ConfigFrameStatus == 0) && (Webber_CAN_FrameStatus == 0))
	{
		Webber_CAN_FrameData.BMS_SerialNumber 	= BMS_Data.BMS_SerialNumber;
		Webber_CAN_FrameData.DBG_Raw_Ah			= BMS_Data.debugRaw_Ah;

		Webber_CAN_FrameData.restartCount 		= BMS_Data.restartCount;
		Webber_CAN_FrameData.upTimeInSeconds	= BMS_Data.totalUptimeInSeconds;

		Webber_CAN_FrameData.accumulatedCharge 	= BMS_Data.accumulatedCharge;
		Webber_CAN_FrameData.DTE		= 0;

		Webber_CAN_FrameData.Cell_1_Volt 		= BMS_Data.Cell_1_Volt;
		Webber_CAN_FrameData.Cell_2_Volt		= BMS_Data.Cell_2_Volt;
		Webber_CAN_FrameData.Cell_3_Volt 		= BMS_Data.Cell_3_Volt;
		Webber_CAN_FrameData.Cell_4_Volt		= BMS_Data.Cell_4_Volt;

		Webber_CAN_FrameData.Cell_5_Volt 		= BMS_Data.Cell_5_Volt;
		Webber_CAN_FrameData.Cell_6_Volt		= BMS_Data.Cell_6_Volt;
		Webber_CAN_FrameData.Cell_7_Volt 		= BMS_Data.Cell_7_Volt;
		Webber_CAN_FrameData.Cell_8_Volt		= BMS_Data.Cell_8_Volt;

		Webber_CAN_FrameData.Cell_9_Volt 		= BMS_Data.Cell_9_Volt;
		Webber_CAN_FrameData.Cell_10_Volt		= BMS_Data.Cell_10_Volt;
		Webber_CAN_FrameData.Cell_11_Volt 		= BMS_Data.Cell_11_Volt;
		Webber_CAN_FrameData.Cell_12_Volt		= BMS_Data.Cell_12_Volt;

		Webber_CAN_FrameData.Cell_13_Volt 		= BMS_Data.Cell_13_Volt;
		Webber_CAN_FrameData.Cell_14_Volt		= BMS_Data.Cell_14_Volt;
		Webber_CAN_FrameData.Cell_15_Volt 		= BMS_Data.Cell_15_Volt;
		Webber_CAN_FrameData.Cell_16_Volt		= BMS_Data.Cell_16_Volt;

		Webber_CAN_FrameData.BAT_Voltage 		= BMS_Data.BAT_Voltage;
		Webber_CAN_FrameData.BAT_Current		= BMS_Data.BAT_Current * 10;
		Webber_CAN_FrameData.ThermalRunawayEarlyWarningStatus 	= BMS_Data.ThermalRunawayEarlyWarningStatus;
		Webber_CAN_FrameData.HighTempStatus		= BMS_Data.HighTempStatus;

		Webber_CAN_FrameData.maxCellVoltage 	= BMS_Data.maxCellVoltage;
		Webber_CAN_FrameData.minCellVoltage		= BMS_Data.minCellVoltage;
		Webber_CAN_FrameData.diffCellVoltage 	= (BMS_Data.maxCellVoltage - BMS_Data.minCellVoltage);
		Webber_CAN_FrameData.AverageCellVoltage	= BMS_Data.averageCellVolt;

		Webber_CAN_FrameData.SD_CardStatus 		= BMS_Data.SD_CardStatus;
		Webber_CAN_FrameData.chargerConnectionStatus		= BMS_Data.chargerConnectionStatus;
		Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status 	= BMS_Data.balancingStatus;
		Webber_CAN_FrameData.Actual_SOC			= BMS_Data.Actual_SOC;
		Webber_CAN_FrameData.SOH 				= BMS_Data.SOH;
		Webber_CAN_FrameData.CycleCount			= BMS_Data.CycleCount;

		Webber_CAN_FrameData.IgnitionStatus 	= BMS_Data.IgnitionStatus;
		Webber_CAN_FrameData.BMS_State			= BMS_Data.BMS_Status;
		Webber_CAN_FrameData.BMS_InternalState 	= BMS_Data.systemState;
		Webber_CAN_FrameData.chargerCompleteStatus		= BMS_Data.chargerCompleteStatus;
		Webber_CAN_FrameData.cellBalancingTimeoutStatus 	= 0;
		Webber_CAN_FrameData.sleepStatus		= 0;
		Webber_CAN_FrameData.handBrake 			= BMS_Data.MR_1;
		Webber_CAN_FrameData.chargerDetect		= 0;

		Webber_CAN_FrameData.TS1_TempValue 		= BMS_Data.TS1_TempValue;
		Webber_CAN_FrameData.TS2_TempValue		= BMS_Data.TS2_TempValue;
		Webber_CAN_FrameData.TS3_TempValue 		= BMS_Data.TS3_TempValue;
		Webber_CAN_FrameData.TS4_TempValue		= BMS_Data.TS4_TempValue;
		Webber_CAN_FrameData.TS5_TempValue 		= BMS_Data.TS5_TempValue;
		Webber_CAN_FrameData.TS6_TempValue		= BMS_Data.TS6_TempValue;
		Webber_CAN_FrameData.AFE_TempValue 		= BMS_Data.AFE_Temp / 10;
		Webber_CAN_FrameData.PDU_TempValue		= BMS_Data.PDU_Temp / 10;

		Webber_CAN_FrameData.CHG_FET_Status 	= (BMS_Data.BMS_Status_1 >> 1) & 0x01;
		Webber_CAN_FrameData.DSG_FET_Status		= (BMS_Data.BMS_Status_1 >> 0) & 0x01;
		Webber_CAN_FrameData.safetyFaultStatus 	= (BMS_Data.errorInfo >> 15) & 0x1;
		Webber_CAN_FrameData.permanentFaultStatus	= (BMS_Data.errorInfo >> 7) & 0x1;
		Webber_CAN_FrameData.SF_ErrorInfo 	= (((BMS_Data.BMS_Status_2 >> 0) & 0x1 /*RVSR*/) << 15) | (((BMS_Data.BMS_Status_3 >> 4) & 0x1 /*UTF*/) << 14) | (((BMS_Data.BMS_Status_3 >> 2) & 0x3 /*UTC, UTD*/) << 11) |
												(((BMS_Data.BMS_Status_1 >> 4) & 0x1 /*OTINT*/) << 10) | (((BMS_Data.errorInfo >> 1) & 0x1 /*OTF*/) << 9) | (((BMS_Data.BMS_Status_3 >> 0) & 0x3 /*OTC, OTD*/) << 7) |
												(((BMS_Data.errorInfo >> 3) & 0x7/*OCC, OCD, SCD*/) << 4) | ((BMS_Data.errorInfo >> 8) & 0xf/*COV, CUV, POV, PUV*/);
		Webber_CAN_FrameData.PF_ErrorInfo		= (((BMS_Data.BMS_Status_1 >> 5) & 0x3 /*SCDL, OCDL*/) << 5) | (((BMS_Data.BMS_Status_2 >> 2) & 0x1 /*Open wire*/) << 4) | (((BMS_Data.BMS_Status_2 >> 3) & 0x3 /*SOV, SUV*/) << 2) | (((BMS_Data.BMS_Status_1 >> 2) & 0x3 /*CFETF, DFETF*/) << 0);

		Webber_CAN_FrameData.HW_Version		= BMS_Data.HW_Version;

		Webber_CAN_FrameData.CV_Client_ID 	= BMS_Data.Client_ID;
		Webber_CAN_FrameData.CV_Series		= BMS_Data.Series;
		Webber_CAN_FrameData.CV_Updates		= BMS_Data.SW_Updates;
		Webber_CAN_FrameData.CV_ConfigModifyCount = BMS_Data.ConfigModifyCount;
		Webber_CAN_FrameData.CV_MinorUpdates		= BMS_Data.SW_MinorRevision;
		Webber_CAN_FrameData.PDU_TempFrom_AFE		= BMS_Data.PDU_TempFrom_AFE;

		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[0]		= BMS_Data.cellTemperatureSensorFailureEventCounter[0];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[1]		= BMS_Data.cellTemperatureSensorFailureEventCounter[1];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[2]		= BMS_Data.cellTemperatureSensorFailureEventCounter[2];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[3]		= BMS_Data.cellTemperatureSensorFailureEventCounter[3];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[4]		= BMS_Data.cellTemperatureSensorFailureEventCounter[4];
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[5] 	= BMS_Data.cellTemperatureSensorFailureEventCounter[5];
		Webber_CAN_FrameData.FET_TemperatureSensorFailureEventCounter	= BMS_Data.FET_TemperatureSensorFailureEventCounter;
		Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus				= (BMS_Data.temperatureSensorFailureStatus << 1) | ((BMS_Data.temperatureSensorFailureStatus >> 5) & 0x1);

		Webber_CAN_FrameStatus = 1;
	}
}

int16_t sendDataIn_Webber_App_Format(int32_t loopSpeed, uint32_t upTime)
{
	if(Webber_CAN_ConfigFrameStatus == 1)
	{
		Webber_CAN_ConfigFrameStatus = 0;

		sendConfigurationIn_Webber_App_Format();
	}
	else if(Webber_CAN_FrameStatus == 1)
	{
		Webber_CAN_FrameStatus = 0;

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_1;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.BMS_SerialNumber >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.BMS_SerialNumber >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.BMS_SerialNumber >> 16) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.BMS_SerialNumber >> 24) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.DBG_Raw_Ah >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.DBG_Raw_Ah >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.DBG_Raw_Ah >> 16) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.DBG_Raw_Ah >> 24) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_2;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.restartCount >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.restartCount >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.upTimeInSeconds >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.upTimeInSeconds >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.upTimeInSeconds >> 16) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.upTimeInSeconds >> 24) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.cellBalancing_C16_To_C32_Status >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_3;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.accumulatedCharge >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.accumulatedCharge >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.accumulatedCharge >> 16) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.accumulatedCharge >> 24) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.packVolt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.packVolt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.DTE >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.DTE >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_4;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.Cell_1_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.Cell_1_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.Cell_2_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.Cell_2_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.Cell_3_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.Cell_3_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.Cell_4_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.Cell_4_Volt >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_5;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.Cell_5_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.Cell_5_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.Cell_6_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.Cell_6_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.Cell_7_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.Cell_7_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.Cell_8_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.Cell_8_Volt >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_6;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.Cell_9_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.Cell_9_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.Cell_10_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.Cell_10_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.Cell_11_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.Cell_11_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.Cell_12_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.Cell_12_Volt >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_7;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.Cell_13_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.Cell_13_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.Cell_14_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.Cell_14_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.Cell_15_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.Cell_15_Volt >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.Cell_16_Volt >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.Cell_16_Volt >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_13;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.BAT_Voltage >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.BAT_Voltage >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.BAT_Current >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.BAT_Current >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.BAT_Current >> 16) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.BAT_Current >> 24) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_FrameData.ThermalRunawayEarlyWarningStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_FrameData.HighTempStatus;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_14;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.maxCellVoltage >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.maxCellVoltage >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.minCellVoltage >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.minCellVoltage >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.diffCellVoltage >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.diffCellVoltage >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.AverageCellVoltage >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.AverageCellVoltage >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_15;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_FrameData.SD_CardStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_FrameData.chargerConnectionStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.cellBalancing_C1_To_C16_Status >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_FrameData.Actual_SOC;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_FrameData.SOH;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.CycleCount >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.CycleCount >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_16;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_FrameData.IgnitionStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_FrameData.BMS_State;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_FrameData.BMS_InternalState;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_FrameData.chargerCompleteStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_FrameData.cellBalancingTimeoutStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_FrameData.sleepStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_FrameData.handBrake;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_FrameData.chargerDetect;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_17;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_FrameData.TS1_TempValue;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_FrameData.TS2_TempValue;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_FrameData.TS3_TempValue;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_FrameData.TS4_TempValue;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_FrameData.TS5_TempValue;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_FrameData.TS6_TempValue;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_FrameData.AFE_TempValue;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_FrameData.PDU_TempValue;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_18;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_FrameData.CHG_FET_Status;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_FrameData.DSG_FET_Status;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_FrameData.safetyFaultStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_FrameData.permanentFaultStatus;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.SF_ErrorInfo >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = (Webber_CAN_FrameData.SF_ErrorInfo >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = (Webber_CAN_FrameData.PF_ErrorInfo >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = (Webber_CAN_FrameData.PF_ErrorInfo >> 8) & 0xFF;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_19;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.HW_Version >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.HW_Version >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = (Webber_CAN_FrameData.SW_MaorVersion >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.SW_MaorVersion >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_FrameData.SW_MinorVersion & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_FrameData.SW_PatchVersion;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_FrameData.SW_FeatureVersion;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_FrameData.BMS_Type;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_20;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = (Webber_CAN_FrameData.CV_Client_ID >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[1] = (Webber_CAN_FrameData.CV_Client_ID >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_FrameData.CV_Series;
		Struct_APP_UART_Generic_Tx_Frame.data[3] = (Webber_CAN_FrameData.CV_Updates >> 0) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[4] = (Webber_CAN_FrameData.CV_Updates >> 8) & 0xFF;
		Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_FrameData.CV_ConfigModifyCount;
		Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_FrameData.CV_MinorUpdates;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_FrameData.PDU_TempFrom_AFE;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);

		Struct_APP_UART_Generic_Tx_Frame.address = BMS_BROADCAST_MSG_21;
		Struct_APP_UART_Generic_Tx_Frame.data[0] = Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[0];
		Struct_APP_UART_Generic_Tx_Frame.data[1] = Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[1];
		Struct_APP_UART_Generic_Tx_Frame.data[2] = Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[2];
		Struct_APP_UART_Generic_Tx_Frame.data[3] = Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[3];
		Struct_APP_UART_Generic_Tx_Frame.data[4] = Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[4];
		Struct_APP_UART_Generic_Tx_Frame.data[5] = Webber_CAN_FrameData.TS_1_To_6_SensorFailureEventCounter[5];
		Struct_APP_UART_Generic_Tx_Frame.data[6] = Webber_CAN_FrameData.FET_TemperatureSensorFailureEventCounter;
		Struct_APP_UART_Generic_Tx_Frame.data[7] = Webber_CAN_FrameData.TS_1_To_6_SensorFailureStatus;
		APP_UART_Tx_Data(Struct_APP_UART_Generic_Tx_Frame);
	}

    return 0;
}


