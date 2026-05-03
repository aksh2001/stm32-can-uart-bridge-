/************************************************
*	Developer	:Jyoti Ranjan Swain				*
*	Project		:BMS with BQ769xx				*
*	Start		:03-12-2020						*
*												*
*		 										*
*		##WEBBER ELECTRO CORP##					*
*												*
*												*
************************************************/

#include <stdio.h>

#include "main.h"
#include "wec_std_library.h"
#include "board_defines.h"
#include "peripherals.h"

#include "m95p32_eeprom.h"
#include "m95p32_eeprom_update.h"

#include "bms_serial_can_communication_update.h"
#include "eeprom_update.h"

#include "sd_card_update.h"
#include "ota_update.h"
#include "task_update.h"
#include "user_config_update_through_uart.h"
#include "sd_card_data_retrieve_update.h"
#include "generic_can_tool_update.h"
#include "uart_command_update.h"
#include "ws2812x_led_update.h"
#include "usbd_cdc_if.h"

void ADC_ReadingUpdate();

/*Written by @start_BMS, @HAL_TIM_PeriodElapsedCallback and @PendSV_Handler, read by @HAL_TIM_PeriodElapsedCallback*/
volatile uint8_t IWDG_RelodeStaus;

volatile Struct_RTC_Data_From_SerialPort RTC_DataFromSerialPort;

uint8_t liveDataLogRequest;

volatile uint32_t upTime, previousUptime;

volatile int32_t res = 0, counter = 0, sign = 0;

volatile uint32_t taskLoopSpeed = TASK_LOOP_SPEED;

static uint8_t BMS_DisconnectCount;

volatile uint8_t toolStatus_LED[3];

/**********extern symbol section start**********/
extern volatile uint8_t USART_Data_RX_Temp_Buffer;

extern I2C_HandleTypeDef hi2c2;
extern FDCAN_HandleTypeDef * HAL_CAN;
extern UART_HandleTypeDef huart2;

extern RTC_HandleTypeDef hrtc;

extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;

extern volatile Struct_APP_UART_Command APP_UART_Command;
extern volatile Struct_APP_UART_Command_Response APP_UART_Command_Response;
extern volatile Enum_CAN_Tool_Present_Operation toolPresentOperation;

extern volatile Struct_EEPROM_Runtime_Parameter_Data EEPROM_RuntimeParameter;

extern volatile uint8_t USART_Data_RX_Temp_Buffer;	/*written by @HAL_UART_RxCpltCallback, @start_BMS and read by @HAL_UART_RxCpltCallback*/
extern volatile uint8_t USART_Command_RX_Buffer_2[UART_RX_BUFFER_SIZE];	/*written by @HAL_UART_RxCpltCallback, @userCommandProcess and read by @HAL_UART_RxCpltCallback, @userCommandProcess*/
extern volatile uint16_t USART_RX_Counter_2;
extern volatile int8_t frameStartingIndex_2;
extern volatile uint8_t UART_DataReceiveStatus;

extern volatile Struct_BMS_Data BMS_Data;
extern volatile uint8_t CAN_DataReceiveStatus;
extern volatile Struct_Webber_CAN_Frame_Data Webber_CAN_FrameData;
extern volatile uint8_t Webber_CAN_FrameStatus;

extern volatile uint8_t bootloaderModeRequest;

extern volatile uint32_t taskLoopSpeedAccumulator;
extern volatile uint8_t Webber_CAN_ConfigFrameStatus;
extern volatile FRESULT uSD_CardMountStatus;
/**********extern symbol section end**********/

void WEC_USB_Tx_Data(char *ptr, int len)
{
	uint8_t returnStatus = USBD_OK;

	/*The loop try at-least 10 mSec, if the USB is busy. If the USB is free, then immediate break the loop*/
	for(uint8_t count = 0; count <= 10; count++)
	{
		returnStatus = CDC_Transmit_FS((uint8_t *)ptr, len);

		if(returnStatus == USBD_OK)
		{
			break;
		}

		HAL_Delay(1);
	}
}

int _write(int file, char *ptr, int len)
{
#if(USB_SERIAL_COM_PORT_FEATURE == FEATURE_ENABLE)
	WEC_USB_Tx_Data(ptr, len);
#else
	for(int DataIdx = 0; DataIdx < len; DataIdx++)
	{
		HAL_UART_Transmit(&huart2, (uint8_t *)ptr++, 1, HAL_MAX_DELAY);
	}
#endif	/*USB_SERIAL_COM_PORT_FEATURE*/
	return len;
}

#if 0
int32_t WEC_STD_Library_atoi(uint8_t * buff)
{
	while((buff[counter] ==' ') || (buff[counter] =='\0'))
	{
		counter++;
	}

	if(buff[counter] =='-')
	{
		sign = -1;
		counter++;
	}
	else
	{
		sign = 1;
	}

    for(; buff[counter] != '\0'; counter++)
    {
    	if((buff[counter] >='0') && (buff[counter] <='9'))
    	{
    		res = (res * 10) + (buff[counter] - '0');
    	}
    }

    return (res * sign);
}
#endif

void update_System_RTC(void)
{
	if((RTC_DataFromSerialPort.system_RTC_UpdateStatus == 0) && (RTC_DataFromSerialPort.dateUpdateStatus == 1)
			&& (RTC_DataFromSerialPort.timeUpdateStatus == 1))
	{
		RTC_DataFromSerialPort.system_RTC_UpdateStatus = 1;

		RTC_Time.Hours = RTC_DataFromSerialPort.hour;
		RTC_Time.Minutes = RTC_DataFromSerialPort.minutes;
		RTC_Time.Seconds = RTC_DataFromSerialPort.seconds;

		RTC_Date.Date = RTC_DataFromSerialPort.date;
		RTC_Date.Month = RTC_DataFromSerialPort.month;
		RTC_Date.Year = RTC_DataFromSerialPort.year % 100;
		RTC_Date.WeekDay = RTC_DataFromSerialPort.weekDay;

		HAL_RTC_SetTime(&hrtc, (RTC_TimeTypeDef *)&RTC_Time, RTC_FORMAT_BIN);
		HAL_RTC_SetDate(&hrtc, (RTC_DateTypeDef *)&RTC_Date, RTC_FORMAT_BIN);
	}

	/*Updated data & time is transmitted to BMS through CAN*/
	if(RTC_DataFromSerialPort.system_RTC_UpdateStatus == 1)
	{
		transmit_RTC_TimeAndDate_To_BMS(RTC_DataFromSerialPort);
	}

    HAL_RTC_GetTime(&hrtc, (RTC_TimeTypeDef *)&RTC_Time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, (RTC_DateTypeDef *)&RTC_Date, RTC_FORMAT_BIN);
}

int16_t start_Application(void)
{
	LDO_EN_HIGH();
	HEART_BEAT_LED_Set();		/*LED is set to indicate that configuration is updating....*/

	Timer_Initialize();

	/*Clear error of UART*/
	huart2.Instance->ICR |= USART_ICR_TCBGTCF | USART_ICR_TXFECF | USART_ICR_IDLECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_ORECF;
	USART_RECEIVE_IT(&huart2, (uint8_t *)&USART_Data_RX_Temp_Buffer, 1);

	IWDG_RelodeStaus = 1;

#if (CAN_PROTOCOL_FEATURE_STATUS == FEATURE_ENABLE)
    CAN_Initialization();
    CAN_STB_LOW();
#endif /*CAN_PROTOCOL_FEATURE_STATUS*/

    VREF_BUFF_Initialization();		/*USED FOR ADC internal reference voltage*/

    powerRestartParameterUpdate((Struct_EEPROM_Runtime_Parameter_Data *)&EEPROM_RuntimeParameter);

    HEART_BEAT_LED_Clear();		/*LED is cleared to indicate that configuration is done.*/

#if (CAN_TOOL_HW_TEST_FEATURE == FEATURE_ENABLE)
    M95P32_EEPROM_Initial_Setup();
#endif	/*CAN_TOOL_HW_TEST_FEATURE*/

    while(1)
    {
    	USB_CDC_Generic_Rx_DataFilter();

    	while(bootloaderModeRequest == 1)
    	{
    		;/*Restart the board to enter boot-loader mode*/
    	}

    	APP_UART_FrameAnalyze(taskLoopSpeed);
    	taskScheduleAndUpdate(taskLoopSpeed);

		if(toolPresentOperation == TOOL_IDLE)
		{
    		if((CAN_DataReceiveStatus == 1) && (Webber_CAN_FrameStatus == 1))
    		{
    			CAN_DataReceiveStatus = 0;
    			Webber_CAN_FrameStatus = 0;
    			Webber_CAN_ConfigFrameStatus = 0;
    			if(BMS_DisconnectCount > 0)
    			{
    				BMS_DisconnectCount--;
    			}
    		}
    		else if((CAN_DataReceiveStatus == 1) && (Webber_CAN_FrameStatus == 0))
    		{
    			CAN_DataReceiveStatus = 0;

    			if(BMS_DisconnectCount > 0)
    			{
    				BMS_DisconnectCount--;
    			}

    		}
    		else
    		{
    			if(BMS_DisconnectCount < 7)
    			{
    				BMS_DisconnectCount++;
    			}
    		}

			/*It is implemented to force the tool to mount before SD card is removed & reconnected*/
			if(uSD_CardMountStatus == FR_OK)
			{
				uSD_CardMountStatus = FR_DISK_ERR;
			}
		}

    	while(taskLoopSpeedAccumulator < TASK_LOOP_SPEED)
    	{
    		if(toolPresentOperation == TOOL_GENERIC_CAN_TOOL)
    		{
    			generic_CAN_ToolOperation();
    		}
    		else if(toolPresentOperation == TOOL_BMS_CONFIG_UPDATE_MODE)
    		{
    			BMS_ConfigParameterUpdate(5);
    		}
    		else if(toolPresentOperation == TOOL_STD_DATA_FRAME)
    		{
        		if(CAN_DataReceiveStatus == 1)
        		{
        			convertAmpereFrameToWebberFrame();

        			sendDataIn_Webber_App_Format(taskLoopSpeed, upTime);
        			CAN_DataReceiveStatus = 0;
        		}
    		}
    		else if(toolPresentOperation == TOOL_ASCII_DATA_FRAME)
    		{
        		if(CAN_DataReceiveStatus == 1)
        		{
        			sendDataIn_ASCII_Format(taskLoopSpeed, upTime);
        			CAN_DataReceiveStatus = 0;
        		}
    		}
    		else if(toolPresentOperation == TOOL_BMS_LIVE_DATA_LOG)
    		{
        		if(CAN_DataReceiveStatus == 1)
        		{
        			printf("Logging..., upTime: %u: BMS_SW:%d.%d.%d.%d, MR:%d, Volt:%d, Current: %d, SOC:%d, SF:%d, PF: %d, CFET: %d, DFET/Contactor:%d\r\n",
        					(unsigned int)upTime, (int)Webber_CAN_FrameData.CV_Client_ID, (int)Webber_CAN_FrameData.CV_Series, (int)Webber_CAN_FrameData.CV_Updates, (int)Webber_CAN_FrameData.CV_ConfigModifyCount, (int)Webber_CAN_FrameData.CV_MinorUpdates,
    						(int)Webber_CAN_FrameData.BAT_Voltage * 10, (int)Webber_CAN_FrameData.BAT_Current, (int)Webber_CAN_FrameData.Actual_SOC, (int)Webber_CAN_FrameData.safetyFaultStatus, (int)Webber_CAN_FrameData.permanentFaultStatus, (int)Webber_CAN_FrameData.CHG_FET_Status,
    						(int)Webber_CAN_FrameData.DSG_FET_Status);
        			logLiveData();
        			CAN_DataReceiveStatus = 0;
        		}
    		}

    		IWDG_RelodeStaus = 1;

    		HAL_Delay(5);
    	}
    	taskLoopSpeed = taskLoopSpeedAccumulator;
    	taskLoopSpeedAccumulator = 0;

    	update_System_RTC();

    	toolStatus_LED[0] ^= 1;
    	WS2812x_LED_Indication(100, 1, 500);

#if (CAN_TOOL_HW_TEST_FEATURE == FEATURE_ENABLE)
    	/*ADC & GPIO Test Section start*/
    	ADC_ReadingUpdate();
    	GPIO_1_Toggle();
    	GPIO_2_Toggle();
    	/*ADC & GPIO Test Section end*/

    	analyzeAndUpdateDataTo_M95P32_EEPROM(500);

    	toolStatus_LED[1] ^= 1;
    	toolStatus_LED[2] ^= 1;
#endif	/*CAN_TOOL_HW_TEST_FEATURE*/

    	IWDG_RelodeStaus = 1;
    }

	return 0;
}
