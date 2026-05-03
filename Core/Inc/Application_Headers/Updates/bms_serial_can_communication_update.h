/*
 * bms_serial_can_communication_update.h
 *
 *  Created on: Jan 6, 2022
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_BMS_SERIAL_CAN_COMMUNICATION_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_BMS_SERIAL_CAN_COMMUNICATION_UPDATE_H_

#include <stdint.h>
#include "bms_config.h"

#define OTA_CAN_FILTER_ID						0x18000000U
#define OTA_CAN_FILTER_ID_END					0x19000000U
#define OTA_CAN_TX_ID							0x18000300U

#define OTA_MASTER_STATUS_ID					0x18000300U
#define OTA_MASTER_DATA_ID						0x18000301U
#define OTA_MASTER_CRC_ID						0x18000302U

#define OTA_SLAVE_STATUS_ID						0x18000200U
#define OTA_SLAVE_DATA_ID						0x18000201U
#define OTA_SLAVE_CRC_ID						0x18000202U

#define CLIENT_DATA_LENGTH						8U

#define CAN_DIRTY_DELAY_COUNTS 					500U
#define CAN_DIRTY_DELAY_WAIT_COUNT 				100U

#define RTC_DATE_UPDATE_IDE						0x18000003
#define RTC_TIME_UPDATE_IDE						0x18000004

#define STD_CAN_FILTER_ID_1						0x180
#define STD_CAN_FILTER_ID_2						0x300

typedef enum
{
	HOURFORMAT_24 = 1,
	HOURFORMAT_12
}Enum_RTC_Hour_Format;

typedef struct
{
	uint16_t year;
	uint8_t month;
	uint8_t date;
	uint8_t weekDay;
	uint8_t dateUpdateStatus;

	uint8_t hour;
	uint8_t minutes;
	uint8_t seconds;
	uint8_t Hour_Format;
	uint16_t mSeconds;
	uint8_t timeUpdateStatus;

	uint8_t system_RTC_UpdateStatus;

}Struct_RTC_Data_From_SerialPort;

typedef struct
{
	uint32_t client_ID;
	uint8_t indexNumber;
	uint8_t rxData[CLIENT_DATA_LENGTH];

}Struct_Client_Data;

typedef struct
{
	/*0x1801A1F0*/
	uint32_t BMS_SerialNumber;
	int32_t DBG_Raw_Ah;

	/*0x1801A1F1*/
	uint16_t restartCount;
	uint32_t upTimeInSeconds;
	uint16_t cellBalancing_C16_To_C32_Status;

	/*0x1801A1F2*/
	int32_t accumulatedCharge;
	uint16_t packVolt;
	uint16_t DTE;

	/*0x1801A1F3*/
	int16_t Cell_1_Volt;
	int16_t Cell_2_Volt;
	int16_t Cell_3_Volt;
	int16_t Cell_4_Volt;

	/*0x1801A1F4*/
	int16_t Cell_5_Volt;
	int16_t Cell_6_Volt;
	int16_t Cell_7_Volt;
	int16_t Cell_8_Volt;

	/*0x1801A1F5*/
	int16_t Cell_9_Volt;
	int16_t Cell_10_Volt;
	int16_t Cell_11_Volt;
	int16_t Cell_12_Volt;

	/*0x1801A1F6*/
	int16_t Cell_13_Volt;
	int16_t Cell_14_Volt;
	int16_t Cell_15_Volt;
	int16_t Cell_16_Volt;

	/*0x1801A1F7*/
	int16_t Cell_17_Volt;
	int16_t Cell_18_Volt;
	int16_t Cell_19_Volt;
	int16_t Cell_20_Volt;

	/*0x1801A1F8*/
	int16_t Cell_21_Volt;
	int16_t Cell_22_Volt;
	int16_t Cell_23_Volt;
	int16_t Cell_24_Volt;

	/*0x1801A1F9*/
	int16_t Cell_25_Volt;
	int16_t Cell_26_Volt;
	int16_t Cell_27_Volt;
	int16_t Cell_28_Volt;

	/*0x1801A1FA*/
	int16_t Cell_29_Volt;
	int16_t Cell_30_Volt;
	int16_t Cell_31_Volt;
	int16_t Cell_32_Volt;

	/*0x1801A1FB*/
	int8_t TS7_TempValue;
	int8_t TS8_TempValue;
	int8_t TS9_TempValue;
	int8_t TS10_TempValue;
	int8_t TS11_TempValue;
	int8_t TS12_TempValue;
	int8_t AFE_U2_TempValue;
	uint8_t reserveByte_1;

	/*0x1801A1FC*/
	uint16_t BAT_Voltage;
	int32_t BAT_Current;
	uint8_t ThermalRunawayEarlyWarningStatus;
	uint8_t HighTempStatus;

	/*0x1801A1FD*/
	int16_t maxCellVoltage;
	int16_t minCellVoltage;
	int16_t diffCellVoltage;
	int16_t AverageCellVoltage;

	/*0x1801A1FE*/
	uint8_t SD_CardStatus;
	uint8_t chargerConnectionStatus;
	uint16_t cellBalancing_C1_To_C16_Status;
	uint8_t Actual_SOC;
	uint8_t SOH;
	uint16_t CycleCount;

	/*0x1801A1FF*/
	uint8_t IgnitionStatus;
	uint8_t BMS_State;
	uint8_t BMS_InternalState;
	uint8_t chargerCompleteStatus;
	uint8_t cellBalancingTimeoutStatus;
	uint8_t sleepStatus;
	uint8_t handBrake;
	uint8_t chargerDetect;

	/*0x1801A200*/
	int8_t TS1_TempValue;
	int8_t TS2_TempValue;
	int8_t TS3_TempValue;
	int8_t TS4_TempValue;
	int8_t TS5_TempValue;
	int8_t TS6_TempValue;
	int8_t AFE_TempValue;
	int8_t PDU_TempValue;

	/*0x1801A201*/
	uint8_t CHG_FET_Status;
	uint8_t DSG_FET_Status;
	uint8_t safetyFaultStatus;
	uint8_t permanentFaultStatus;
	uint16_t SF_ErrorInfo;
	uint16_t PF_ErrorInfo;

	/*0x1801A202*/
	uint16_t HW_Version;
	uint16_t SW_MaorVersion;
	uint8_t SW_MinorVersion;
	uint8_t SW_PatchVersion;
	uint8_t SW_FeatureVersion;
	uint8_t BMS_Type;

	/*0x1801A203*/
	uint16_t CV_Client_ID;
	uint8_t CV_Series;
	uint16_t CV_Updates;
	uint8_t CV_ConfigModifyCount;
	uint8_t CV_MinorUpdates;
	int8_t PDU_TempFrom_AFE;	/*In case of faulty*/

	/*0x1801A204*/
	uint8_t TS_1_To_6_SensorFailureEventCounter[6];
	uint8_t FET_TemperatureSensorFailureEventCounter;
	uint8_t TS_1_To_6_SensorFailureStatus;

	/*0x1801A204*/
	uint8_t TS_7_To_12_SensorFailureEventCounter[6];
	uint8_t TS_7_To_12_SensorFailureStatus;

}Struct_Webber_CAN_Frame_Data;

typedef struct
 {
	uint8_t numberOfCell;          			/*Dependencies : @activeCells.activeCells and @configuration.vCell_Mode*/
	int32_t bms_Ah_Capacity;				/*Dependencies : @BMS_Max_Ah_Capacity, @BMS_Initial_Ah_Capacity*/
	int16_t COV_Threshold;					/*Dependencies : @COV_FaultConfig.faultThreshold, @prot_COV.threshold, @cali_VCellOffset.VCellOffset*/
	int8_t  COV_TriggerDelay;				/*Dependencies : @COV_FaultConfig.faultTriggerDelay, @POV_FaultConfig.POV_TriggerDelay*/
	int16_t COV_RecoveryThreshold;			/*Dependencies : @COV_FaultConfig.recoveryThreshold_1 and @COV_FaultConfig.recoveryThreshold_2*/

	int16_t COV_RecoveryDelay;				/*Dependencies : @COV_FaultConfig.recoveryDelay_1 and @COV_FaultConfig.recoveryDelay_2*/
	int16_t CUV_Threshold;					/*Dependencies : @CUV_FaultConfig.faultThreshold */
	int8_t  CUV_TriggerDelay;				/*Dependencies : @CUV_FaultConfig.faultTriggerDelay, @PUV_FaultConfig.faultTriggerDelay*/
	int16_t CUV_RecoveryThreshold;			/*Dependencies : @CUV_FaultConfig.recoveryThreshold_1 and @CUV_FaultConfig.recoveryThreshold_2*/
	uint8_t totalTemperatureSensor;

	int16_t cellDeepDischargeThreshold;		/*power shutdown*/
	int16_t chargeTerminationMinCellThreshold;
	uint8_t reserveByte_1[3];
	uint8_t OCC_1_TriggerDelay;

	int32_t chargeTerminationCurrent;
	int8_t  OTC_Threshold;
	int8_t  OTC_RecoveryThreshold;
	int16_t OTC_TriggerDelay;
	int8_t  OTD_Threshold;
	int8_t  OTD_RecoveryThreshold;
	int16_t OTD_TriggerDelay;

	int8_t  OTM_Threshold;
	int8_t  OTM_RecoveryThreshold;
	int16_t OTM_TriggerDelay;
	int8_t  UTC_Threshold;
	int8_t  UTC_RecoveryThreshold;
	int16_t UTC_TriggerDelay;
	int8_t highTempFaultRecoveryThr;
	uint8_t temperatureSensorMaxIgnore;

	int8_t  UTD_Threshold ;
	int8_t  UTD_RecoveryThreshold;
	int16_t UTD_TriggerDelay;
	int16_t faultRecoveryDelay;    	/*Dependencies : @OTC_Config.recoveryDelay_1, @OTC_Config.recoveryDelay_2, @OTD_Config.recoveryDelay_1,
									 *  @OTD_Config.recoveryDelay_2, @OTF_Config.recoveryDelay_1, @OTF_Config.recoveryDelay_2, @UTC_Config.recoveryDelay_1,
									 @UTC_Config.recoveryDelay_2, @UTD_Config.recoveryDelay_1, @UTD_Config.recoveryDelay_2, @PUV_DOD_ControlFaultConfig, @non_CAN_ChargerFaultConfig*/
	int16_t SOV_Threshold;
	int16_t SUV_Threshold;

	int16_t CB_maxVoltThreshold;	/*dependency : @cellBalanceConfig*/
	int16_t CB_minVoltThreshold;	/*dependency : @cellBalanceConfig*/
	int8_t  CB_startDelta;			/*dependency : @cellBalanceConfig*/
	int8_t  CB_stopDelta;			/*dependency : @cellBalanceConfig*/
	int8_t  CB_balancingON_Time; 	/*dependency : @cellBalanceConfig*/
	int8_t  CB_balancingOFF_Time;	/*dependency : @cellBalanceConfig*/

	uint8_t thermalRunawayMaxTempThreshold;
	uint8_t thermalRunaway_dT_Threshold;
	uint16_t thermalRunawayTriggerDelay;
	uint8_t highTempFaultThreshold;
	uint16_t highTempFaultTriggerDelay;
	uint8_t thermalRunawayRecoveryThreshold;

	uint32_t currentGain;
	uint8_t reserveByte_2[4];

	int32_t POV_Threshold;
	int32_t POV_RecoveryThreshold;
	int32_t PUV_Threshold;
	int32_t PUV_RecoveryThreshold;

	uint16_t BMS_ConfigCount;
	uint8_t reserveByte_3[6];

	uint16_t OCD_1_Threshold;
	uint8_t OCD_1_TriggerDelay;
	uint16_t OCD_2_Threshold;
	uint16_t OCC_2_Threshold;
	uint8_t OCC_1_Threshold;

 }Struct_Webber_CAN_Config_Frame;


typedef struct
{
	/*0x1801A1F1*/
	uint8_t BMS_Status;
	uint16_t BAT_Voltage;
	int16_t BAT_Current;
	uint8_t Shown_SOC;
	uint8_t SOH;

	/*0x1801A2F2*/
	uint8_t SOP;
	int16_t AFE_Temp;
	int16_t PDU_Temp;
	uint16_t errorInfo;

	/*0x1801A3F3*/
	int16_t maxCellVoltage;
	int16_t minCellVoltage;
	uint8_t availableCapacity;
	uint16_t CycleCount;

	/*0x1801A4F4*/
	uint8_t fullCapacity;
	uint16_t balancingStatus;
	uint16_t availableEnergy;
	uint16_t timeToCharge;

	/*0x1801A5F5*/
	int16_t dischargeCurrentLimit;
	int16_t regenerationCurrentLimit;
	uint8_t chargerConnectionStatus;
	uint8_t limpHomeMode;
	uint8_t IgnitionStatus;

	/*0x1801A6F6*/
	int8_t TS1_TempValue;
	int8_t TS2_TempValue;
	int8_t TS3_TempValue;
	int8_t TS4_TempValue;
	int8_t TS5_TempValue;
	int8_t TS6_TempValue;
	int8_t Max_TempValue;

	/*0x1801A7F7*/
	int16_t Cell_1_Volt;
	int16_t Cell_2_Volt;
	int16_t Cell_3_Volt;
	uint8_t thermalRunawayEventCounter;

	/*0x1801A8F8*/
	int16_t Cell_4_Volt;
	int16_t Cell_5_Volt;
	int16_t Cell_6_Volt;

	/*0x1801A9F9*/
	int16_t Cell_7_Volt;
	int16_t Cell_8_Volt;
	int16_t Cell_9_Volt;

	/*0x1801AAFA*/
	int16_t Cell_10_Volt;
	int16_t Cell_11_Volt;
	int16_t Cell_12_Volt;

	/*0x1801ABFB*/
	int16_t Cell_13_Volt;
	int16_t Cell_14_Volt;
	int16_t Cell_15_Volt;

	/*0x1801ACFC*/
	int16_t Cell_16_Volt;
	uint8_t chargerCompleteStatus;
	uint8_t HighTempStatus;
	uint8_t ThermalRunawayEarlyWarningStatus;
	uint8_t SD_CardStatus;
	uint8_t Actual_SOC;

	/*0x1801ADFD*/
	int16_t filteredCurrent;
	uint8_t SW_MinorRevision;
	uint8_t Client_ID;
	uint8_t Series;
	uint8_t SW_Updates;
	uint8_t ConfigModifyCount;

	/*0x1801ADFE*/
	uint8_t temperatureSensorFailureStatus;
	uint8_t outputVoltage;
	uint8_t BMS_Status_1;
	uint8_t BMS_Status_2;
	int8_t PDU_TempFrom_AFE;
	uint8_t BMS_Status_3;
	int16_t averageCellVolt;

	/*0x1801ADFF*/
	uint8_t cellTemperatureSensorFailureEventCounter[6];
	uint8_t FET_TemperatureSensorFailureEventCounter;
	uint8_t HW_Version;

	/*0x1801AE00*/
	uint32_t BMS_SerialNumber;
	int32_t debugRaw_Ah;

	/*0x1801AE01*/
	uint16_t restartCount;
	uint32_t totalUptimeInSeconds;
	uint8_t systemState;
	uint8_t MR_1;

	/*0x1801AE02*/
	int32_t accumulatedCharge;
	uint8_t lastContinuousCharge_SOC;
	uint16_t lastContinuousChargeTime;

	/*0x1801AE03*/
	int16_t debug_Ah_Compensation;

}Struct_BMS_Data;


int16_t send_BMS_DataToClientThrough_CAN(void);

#endif /* INC_APPLICATION_HEADERS_UPDATES_BMS_SERIAL_CAN_COMMUNICATION_UPDATE_H_ */
