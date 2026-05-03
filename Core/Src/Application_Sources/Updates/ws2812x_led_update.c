/*
 * sw2812x_led_update.c
 *
 *  Created on: May 2, 2023
 *      Author: Admin
 */

#include "ws2812x_led_update.h"

extern TIM_HandleTypeDef htim2;
static TIM_HandleTypeDef * LED_Htim = &htim2;

static Struct_WS2812x_LED_Parameters WS2812x_LED_Parameter;

/*Extra 50 byte for sending idle signal after all bytes are transfered*/
static uint32_t PWM_DataBuffer[(24 * MAX_LED_NUMBER) + 50];

/*Each byte of below buffer will indicate the corresponding LED status*/
static uint8_t LED_EnableStatusBuffer[MAX_LED_NUMBER];

/*Written by @HAL_TIM_PWM_PulseFinishedCallback, @sendRawDataBuffer_To_WS28xx_LED and read by @sendRawDataBuffer_To_WS28xx_LED*/
volatile uint8_t PWM_DataTransmitCompleteStatus;

extern volatile uint8_t toolStatus_LED[];
/*It is used for segregate the LED for different functionality depending upon the customer requirement.*/
void LED_CustomizePrameterSettings()
{
#if 0
	for(uint8_t counter = 0; counter < MAX_LED_NUMBER; counter++)
	{
		/*SOC LED Section Indication*/
		if(counter < (MAX_LED_NUMBER - 1))
		{
			WS2812x_LED_Parameter.green[counter] 	= LED_EnableStatusBuffer[counter] * (255 * ((float)(counter + 1) / (MAX_LED_NUMBER - 1))) * ((float)BRIGHTNESS_CONTROL / 10);
			WS2812x_LED_Parameter.red[counter] 		= LED_EnableStatusBuffer[counter] * (255 - (255 * ((float)(counter + 1) / (MAX_LED_NUMBER - 1)))) * ((float)BRIGHTNESS_CONTROL / 10);
			WS2812x_LED_Parameter.blue[counter] 	= 0/*blue* ((float)brightness / 10)*/; /*For SOC only green and red is used*/
		}
		/*BMS Output section indication*/
		else if(counter == (MAX_LED_NUMBER - 1))
		{
			WS2812x_LED_Parameter.green[counter] 	= 0/*green * ((float)brightness / 10)*/;
			WS2812x_LED_Parameter.red[counter] 	= 0/*red* ((float)brightness / 10)*/;
			WS2812x_LED_Parameter.blue[counter] 	= LED_EnableStatusBuffer[counter] * 255 * ((float)BRIGHTNESS_CONTROL / 10); /*For BMS output blue is used*/
		}
	}
#endif

	WS2812x_LED_Parameter.green[0] 	= LED_EnableStatusBuffer[0] * 255 * ((float)BRIGHTNESS_CONTROL / 10);
	WS2812x_LED_Parameter.red[0] 	= 0/*red* ((float)brightness / 10)*/;
	WS2812x_LED_Parameter.blue[0] 	= 0/*blue* ((float)brightness / 10)*/;

	WS2812x_LED_Parameter.green[1] 	= LED_EnableStatusBuffer[1] * 255 * ((float)BRIGHTNESS_CONTROL / 10);
	WS2812x_LED_Parameter.red[1] 	= LED_EnableStatusBuffer[1] * 255 * ((float)BRIGHTNESS_CONTROL / 10);
	WS2812x_LED_Parameter.blue[1] 	= 0;//LED_EnableStatusBuffer[1] * 255 * ((float)BRIGHTNESS_CONTROL / 10);

	WS2812x_LED_Parameter.green[2] 	= 0;//LED_EnableStatusBuffer[2] * 255 * ((float)BRIGHTNESS_CONTROL / 10);
	WS2812x_LED_Parameter.red[2] 	= 0;//LED_EnableStatusBuffer[2] * 255 * ((float)BRIGHTNESS_CONTROL / 10);
	WS2812x_LED_Parameter.blue[2] 	= LED_EnableStatusBuffer[2] * 255 * ((float)BRIGHTNESS_CONTROL / 10);
}

static  int32_t count, count2, count3;
static uint32_t data_24_Bit;

void sendRawDataBuffer_To_WS28xx_LED()
{
	count = 0;

	for(count3 = 0; count3 < MAX_LED_NUMBER; count3++)
	{
		data_24_Bit = ((uint32_t)WS2812x_LED_Parameter.green[count3] << 16) | ((uint32_t)WS2812x_LED_Parameter.red[count3] << 8) | WS2812x_LED_Parameter.blue[count3];

		for(count2 = 23; count2 >= 0; count2--, count++)
		{
			if(data_24_Bit & (1 << count2))
			{
				PWM_DataBuffer[count] = PWM_DUTY_HIGH_SIGNAL;
			}
			else
			{
				PWM_DataBuffer[count] = PWM_DUTY_LOW_SIGNAL;
			}
		}
	}

	for(count2 = 0; count2 < 50; count2++, count++)
	{
		PWM_DataBuffer[count] = 0;
	}

	HAL_TIM_PWM_Start_DMA(LED_Htim, LED_TIM_CHANNEL, (uint32_t *)PWM_DataBuffer, count);
	while(PWM_DataTransmitCompleteStatus != 1)
	{
		;
	}
	PWM_DataTransmitCompleteStatus = 0;
}

void WS2812x_LED_Indication(uint8_t SOC_Value, uint8_t BMS_State, int32_t loopSpeed)
{
	WEC_STD_Library_memset(LED_EnableStatusBuffer, 0, sizeof(LED_EnableStatusBuffer));

	LED_EnableStatusBuffer[2] = toolStatus_LED[2];
	LED_EnableStatusBuffer[1] = toolStatus_LED[1];
	LED_EnableStatusBuffer[0] = toolStatus_LED[0];

	LED_CustomizePrameterSettings();

	sendRawDataBuffer_To_WS28xx_LED();
}

