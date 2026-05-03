/*
 * user_config_update_through_uart.h
 *
 *  Created on: Jun 28, 2023
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_USER_CONFIG_UPDATE_THROUGH_UART_H_
#define INC_APPLICATION_HEADERS_UPDATES_USER_CONFIG_UPDATE_THROUGH_UART_H_

#include <stdint.h>
#include "wec_std_library.h"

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

	int16_t cellDeepDischargeThreshold;		/*power shutdown*/
	int16_t chargeTerminationMinCellThreshold;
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

	int32_t POV_Threshold;
	int32_t POV_RecoveryThreshold;
	int32_t PUV_Threshold;
	int32_t PUV_RecoveryThreshold;

	uint16_t OCD_1_Threshold;
	uint8_t OCD_1_TriggerDelay;
	uint16_t OCD_2_Threshold;
	uint16_t OCC_2_Threshold;
	uint8_t OCC_1_Threshold;

 }Struct_EEPROM_User_Config_Data;

int16_t userCommandProcess(void);

int16_t sendConfigurationData(void);

uint8_t checkSum(const uint8_t *, uint8_t);

#endif /* INC_APPLICATION_HEADERS_UPDATES_USER_CONFIG_UPDATE_THROUGH_UART_H_ */
