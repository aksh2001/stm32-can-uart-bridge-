/*
 * peripherals.h
 *
 *  Created on: 06-May-2021
 *      Author: Admin
 */

#ifndef PERIPHERALS_H_
#define PERIPHERALS_H_

#include "main.h"

/******RTC related global symbols start******/
extern RTC_HandleTypeDef hrtc;
extern volatile RTC_TimeTypeDef RTC_Time;
extern volatile RTC_DateTypeDef RTC_Date;
extern volatile int32_t RTC_PreviousSec;
extern volatile uint32_t RTC_TimeAccumulator;
/******RTC related global symbols end******/

void Timer_Initialize(void);
void CAN_Initialization(void);

void VREF_BUFF_Initialization(void);
void select_ADC_Channel(uint32_t channel, uint32_t rank);

#endif /* PERIPHERALS_H_ */
