/*
 * peripherals.c
 *
 *  Created on: 06-May-2021
 *      Author: Admin
 */

#include "board_defines.h"
#include "peripherals.h"
#include "bms_config.h"
#include "bms_serial_can_communication_update.h"

#define VREF_BUFF_BASE_POINTER	VREFBUF

/******RTC related global symbols start******/
volatile RTC_TimeTypeDef RTC_Time;		/*Written by @HAL_TIM_PeriodElapsedCallback and read by @terminalPrintFunction, @HAL_TIM_PeriodElapsedCallback*/
volatile RTC_DateTypeDef RTC_Date;
volatile int32_t RTC_PreviousSec = 0;
volatile uint32_t RTC_TimeAccumulator;	/*Written by @HAL_TIM_PeriodElapsedCallback and read by @terminalPrintFunction, @HAL_TIM_PeriodElapsedCallback, @send_BMS_DataToClientThrough_CAN*/
/******RTC related global symbols end******/

/*ADC Section start*/
VREFBUF_TypeDef vRefBuffConfig =
{
		.CSR = 0x00000005
};

/*It is used to provide reference voltage to ADC*/
void VREF_BUFF_Initialization(void)
{
	  VREF_BUFF_BASE_POINTER->CSR = vRefBuffConfig.CSR;
	  while((VREFBUF_CSR_VRR & VREF_BUFF_BASE_POINTER->CSR )  == 0)
	  {
		  ;
	  }
}

extern ADC_HandleTypeDef hadc1;
void select_ADC_Channel(uint32_t channel, uint32_t rank)
{
	ADC_ChannelConfTypeDef sConfig = {0};

	/* Configure Regular Channel*/
	sConfig.Channel = channel;
	sConfig.Rank = rank;
	sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
	HAL_ADC_ConfigChannel(&hadc1, &sConfig);
}
/*ADC section end*/


extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim4;
void Timer_Initialize(void)
{
	HAL_TIM_Base_Start_IT(&htim1);	/*2 mSec timer*/
	HAL_TIM_Base_Start_IT(&htim4);	/*100 mSec timer*/
}

#if (CAN_PROTOCOL_FEATURE_STATUS == FEATURE_ENABLE)
extern FDCAN_HandleTypeDef hfdcan2;
FDCAN_HandleTypeDef * HAL_CAN = &hfdcan2;

static FDCAN_FilterTypeDef canFilterConfig;
volatile FDCAN_TxHeaderTypeDef TxHeader;

static FDCAN_FilterTypeDef STD_CAN_FilterConfig;
volatile FDCAN_TxHeaderTypeDef STD_TxHeader;

void CAN_Initialization(void)
{
	HAL_FDCAN_ConfigGlobalFilter(HAL_CAN, FDCAN_REJECT, FDCAN_REJECT, FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);

	HAL_FDCAN_Start(HAL_CAN);

	canFilterConfig.FilterConfig 	= FDCAN_FILTER_TO_RXFIFO0;
	canFilterConfig.FilterID1 		= 0x00;			/*Extended filter ID*/
	canFilterConfig.FilterID2 		= 0x1FFFFFFF;
	canFilterConfig.FilterIndex 	= 1;
	canFilterConfig.FilterType 		= FDCAN_FILTER_RANGE;
	canFilterConfig.IdType 			= FDCAN_EXTENDED_ID;

	HAL_FDCAN_ActivateNotification(HAL_CAN, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);

	HAL_FDCAN_ConfigFilter(HAL_CAN, &canFilterConfig);


	TxHeader.DataLength 			= FDCAN_DLC_BYTES_8;
	TxHeader.BitRateSwitch 			= FDCAN_BRS_OFF;
	TxHeader.ErrorStateIndicator 	= FDCAN_ESI_ACTIVE;
	TxHeader.FDFormat 				= FDCAN_CLASSIC_CAN;
	TxHeader.IdType 				= FDCAN_EXTENDED_ID;
	TxHeader.Identifier 			= OTA_CAN_TX_ID;			/*Extended transmit ID*/
	TxHeader.MessageMarker 			= 0;
	TxHeader.TxEventFifoControl 	= FDCAN_NO_TX_EVENTS;
	TxHeader.TxFrameType 			= FDCAN_DATA_FRAME;

	/*STD CAN Frame Config Section Start*/
	STD_CAN_FilterConfig.FilterConfig 	= FDCAN_FILTER_TO_RXFIFO1;
	STD_CAN_FilterConfig.FilterID1 		= 0x00;
	STD_CAN_FilterConfig.FilterID2 		= 0x7FF;
	STD_CAN_FilterConfig.FilterIndex 	= 1;
	STD_CAN_FilterConfig.FilterType 	= FDCAN_FILTER_RANGE;
	STD_CAN_FilterConfig.IdType 		= FDCAN_STANDARD_ID;

	HAL_FDCAN_ActivateNotification(HAL_CAN, FDCAN_IT_RX_FIFO1_NEW_MESSAGE, 0);

	HAL_FDCAN_ConfigFilter(HAL_CAN, &STD_CAN_FilterConfig);

	STD_TxHeader.DataLength 			= FDCAN_DLC_BYTES_8;
	STD_TxHeader.BitRateSwitch 			= FDCAN_BRS_OFF;
	STD_TxHeader.ErrorStateIndicator 	= FDCAN_ESI_ACTIVE;
	STD_TxHeader.FDFormat 				= FDCAN_CLASSIC_CAN;
	STD_TxHeader.IdType 				= FDCAN_STANDARD_ID;
	STD_TxHeader.Identifier 			= STD_CAN_FILTER_ID_1;
	STD_TxHeader.MessageMarker 			= 0;
	STD_TxHeader.TxEventFifoControl 	= FDCAN_NO_TX_EVENTS;
	STD_TxHeader.TxFrameType 			= FDCAN_DATA_FRAME;
	/*STD CAN Frame Config Section End*/
}
#endif /*CAN_PROTOCOL_FEATURE_STATUS*/
