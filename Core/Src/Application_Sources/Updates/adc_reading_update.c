/*
 * adc_reading_update.c
 *
 *  Created on: Sep 17, 2025
 *      Author: DELL
 */
#include <stdio.h>
#include <stdint.h>

#include "main.h"
#include "wec_std_library.h"

#include "peripherals.h"

int32_t convertDataIntoVolt(int32_t ADC_Value);
int32_t getResistanceFromVolt(int32_t dataInVolt);
int32_t getTemperatureFromResistance(int32_t thermResister);

/***********************************NXRT15XV103FA1B040 LOOK UP TABLE***************************************/
int32_t resisterTable[] = { 337503, 243332, 177496, 130859, 97428, 73230, 55529, 42467, 32747, 25450, 19932, 15727,
						 	 12498, 10000, 8054, 6529, 5324, 4366, 3601, 2985, 2488, 2083, 1752, 1480, 1256, 1070,
							 916, 787, 679, 588, 512, 446, 391, 343};

int32_t tempTable[]	 = { -40, -35, -30, -25, -20, -15, -10, -5, 0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75,
						 	 80, 85, 90, 95, 100, 105, 110, 115, 120, 125};
/****************************************************************************************/

#define TOTAL_TEMP_SENSOR						2								/*number*/
#define BQ_ADC_LSB_COUNT_ADCIN_MEASUREMENT      0.241   						/*uV*/
#define EXTERNAL_REF_VOLTAGE                 	2495							/*mVolt*/
#define PULL_UP_RESISTOR                        30000							/*ohm*/
#define STM32_ADC_GAIN_ERROR					1.003							/*in %*/

volatile uint32_t TL413_ReferenceVoltage = EXTERNAL_REF_VOLTAGE;
static uint32_t ADC_DataReadTImeoutAccumulator;

static uint32_t channel[] = {ADC_CHANNEL_4, ADC_CHANNEL_5};
extern volatile uint8_t ADC_ScanComplete;
extern ADC_HandleTypeDef hadc1;

int32_t temperatureRawData[TOTAL_TEMP_SENSOR];
volatile int32_t temperature_ADC_Voltage[TOTAL_TEMP_SENSOR];
volatile int32_t temperatureResistance[TOTAL_TEMP_SENSOR];
int16_t temperatureArray[TOTAL_TEMP_SENSOR] = {0};

void ADC_ReadingUpdate()
{
	for(uint8_t counter = 0; counter < 2; counter ++)
	{
		select_ADC_Channel(channel[counter], ADC_REGULAR_RANK_1);
		HAL_ADC_Start_IT(&hadc1);

		ADC_DataReadTImeoutAccumulator = 0;
		while(ADC_ScanComplete != 1)
		{
			ADC_DataReadTImeoutAccumulator++;
			if(ADC_DataReadTImeoutAccumulator >= 1000)
			{
				ADC_DataReadTImeoutAccumulator = 0;
				break;
			}
		}

		HAL_ADC_Stop_IT(&hadc1);
		ADC_ConversionStop(&hadc1);
		ADC_ScanComplete = 0;

		if(counter == 0)
		{
			temperatureRawData[0] 			= HAL_ADC_GetValue(&hadc1);
			temperature_ADC_Voltage[0] 		= (temperatureRawData[0] * STM32_ADC_GAIN_ERROR * TL413_ReferenceVoltage / 4095);
			temperature_ADC_Voltage[0]		*= (temperature_ADC_Voltage[0] <= 350) ? 0.99 : 1;
			temperatureResistance[0]		= getResistanceFromVolt(temperature_ADC_Voltage[0]);
			temperatureArray[0]				= getTemperatureFromResistance(temperatureResistance[0]);
		}
		else if(counter == 1)
		{
			temperatureRawData[1] 			= HAL_ADC_GetValue(&hadc1);
			temperature_ADC_Voltage[1] 		= (temperatureRawData[1] * STM32_ADC_GAIN_ERROR * TL413_ReferenceVoltage / 4095);
			temperature_ADC_Voltage[1]		*= (temperature_ADC_Voltage[1] <= 350) ? 0.99 : 1;
			temperatureResistance[1]		= getResistanceFromVolt(temperature_ADC_Voltage[1]);
			temperatureArray[1]				= getTemperatureFromResistance(temperatureResistance[1]);
		}
	}

	printf("TS_1: %d C, TS_2: %d C, ", temperatureArray[0] / 10, temperatureArray[1] / 10);
}

int32_t convertDataIntoVolt(int32_t ADC_Value)
{
	int32_t voltage;

	voltage = ((double)ADC_Value * (double)BQ_ADC_LSB_COUNT_ADCIN_MEASUREMENT) / 1000;    /*multiply 1000 to convert to millivolt*/

	return voltage;
}

int32_t getResistanceFromVolt(int32_t dataInVolt)
{
	int32_t thermResister;

	/*To protect from overflow*/
	if(dataInVolt >= TL413_ReferenceVoltage)
	{
		dataInVolt = dataInVolt - 5;
	}

	/*Voltage divider formula for sense resistor connect to ground and pull up resistor is connected to positive terminal*/
	thermResister = (PULL_UP_RESISTOR * (((TL413_ReferenceVoltage * 1000) / (TL413_ReferenceVoltage - dataInVolt)) - (1 * 1000))) / 1000;		// multiplying 1000 & dividing 1000 for getting the accuracy in division, so in total result there will be no change

	thermResister = thermResister - 100; /*ESD resistance value is subtracted*/

	/*To avoid negative resistance value*/
	if(thermResister < (int32_t)0)
	{
		thermResister = 1;
	}

	return thermResister;
}

int32_t getTemperatureFromResistance(int32_t thermResister)
{
	int32_t  centigradeValue, i,checkTable = 0;     //y=m*x+b is the equation for two point from a line.
	int32_t b = 0, m1 = 0;
	for(i = 0; i < 32; i++)		//32 is the limit because final index is 33 and calculate 2 data at a time.so in 32 index we will check 32 and 33 index value
    {
        if((thermResister <= resisterTable[i]) && (thermResister >= resisterTable[i+1]))	//check the range in Lookup table
        {
            /*get slope m=y2-y1/x2-x1, but calculate m1=1/m for accuracy in our calculation*/
            m1 =(resisterTable[i] - resisterTable[i+1]) / (tempTable[i] - tempTable[i+1]);

            /*get interface b=y-m*x; but multiply 10 for getting accuracy*/
            b = (tempTable[i] * 10)-((resisterTable[i] * 10) / m1);

            /*Convert centigrade into deci-centigrade*/
            centigradeValue = ( ((thermResister * 10) / m1) + b);

            /*Make checkTable equal to 1 to indicate that correct data is received*/
            checkTable = 1;

            break;		//Break the loop after getting data from lookup table
        }
    }
    if(checkTable == 0)
    {
        if(thermResister > 337503)
        {
            centigradeValue = -250;		//If we receive wrong value then we give our predefined value to check error in output.
        }
        else
        {
            centigradeValue = 1270;		//If we receive wrong value then we give our predefined value to check error in output.
        }
    }
    return centigradeValue;
}
