/*
 * ws2812x_led_update.h
 *
 *  Created on: May 10, 2023
 *      Author: Admin
 */

#ifndef INC_APPLICATION_HEADERS_UPDATES_WS2812X_LED_UPDATE_H_
#define INC_APPLICATION_HEADERS_UPDATES_WS2812X_LED_UPDATE_H_

#include "main.h"

#include "wec_std_library.h"

#define MAX_LED_NUMBER				3
#define BRIGHTNESS_CONTROL			2	/*Range is 0 to 10*/
/*As Total One Bit Width = 1.25uS, so clock value = (1 / 1.25uS) = 800000 Hz.
 * Controller Clock Frequency = 48MHz, so to achieve 800KHz prescaler value = 48MHz / 800KHz = 60.
 * So We are keeping Prescaler = 1 and Auto Reload Resistor = 60
 *
 * For 0: T_Total = 1.25uS, T_High = 0.35uS, T_Low = 0.8uS.
 * For 1: T_Total = 1.25uS, T_High = 0.7uS, T_Low = 0.6uS.
 * So it is maintaining 70% & 30% duty ratio.
 * So Our ARR = 60, 70% = 42, 30% = 18
 * */
#define PWM_DUTY_HIGH_SIGNAL		42
#define PWM_DUTY_LOW_SIGNAL			18

#define LED_TIM_CHANNEL				TIM_CHANNEL_1

typedef struct
{
	uint8_t green[MAX_LED_NUMBER];
	uint8_t red[MAX_LED_NUMBER];
	uint8_t blue[MAX_LED_NUMBER];
}Struct_WS2812x_LED_Parameters;

void WS2812x_LED_Indication(uint8_t SOC_Value, uint8_t BMS_State, int32_t loopSpeed);
#endif /* INC_APPLICATION_HEADERS_UPDATES_WS2812X_LED_UPDATE_H_ */
