/*
 * BQ76952_ProjectHeader.h
 *
 *  Created on: 28-Jan-2021
 *      Author: Admin
 */


#ifndef BOARD_DEFINE_H_
#define BOARD_DEFINE_H_

#include <stdint.h>
#include "bms_config.h"
#include "main.h"

#include "usbd_cdc_if.h"

#define PF_LED_Set()   			HAL_GPIO_WritePin(PF_LED_GPIO_Port, PF_LED_Pin, GPIO_PIN_SET)
#define PF_LED_Clear() 			HAL_GPIO_WritePin(PF_LED_GPIO_Port, PF_LED_Pin, GPIO_PIN_RESET)
#define PF_LED_Toggle()			HAL_GPIO_TogglePin(PF_LED_GPIO_Port, PF_LED_Pin)

#define HEART_BEAT_LED_Set()    HAL_GPIO_WritePin(HEART_BEAT_LED_GPIO_Port, HEART_BEAT_LED_Pin, GPIO_PIN_SET)
#define HEART_BEAT_LED_Clear()  HAL_GPIO_WritePin(HEART_BEAT_LED_GPIO_Port, HEART_BEAT_LED_Pin, GPIO_PIN_RESET)
#define HEART_BEAT_LED_Toggle()	HAL_GPIO_TogglePin(HEART_BEAT_LED_GPIO_Port, HEART_BEAT_LED_Pin)

#define SF_LED_Set()    		HAL_GPIO_WritePin(SF_LED_GPIO_Port, SF_LED_Pin, GPIO_PIN_SET)
#define SF_LED_Clear()  		HAL_GPIO_WritePin(SF_LED_GPIO_Port, SF_LED_Pin, GPIO_PIN_RESET)
#define SF_LED_Toggle()			HAL_GPIO_TogglePin(SF_LED_GPIO_Port, SF_LED_Pin)

#define GPIO_1_Set()    		HAL_GPIO_WritePin(GPIO_1_GPIO_Port, GPIO_1_Pin, GPIO_PIN_SET)
#define GPIO_1_Clear()  		HAL_GPIO_WritePin(GPIO_1_GPIO_Port, GPIO_1_Pin, GPIO_PIN_RESET)
#define GPIO_1_Toggle()			HAL_GPIO_TogglePin(GPIO_1_GPIO_Port, GPIO_1_Pin)

#define GPIO_2_Set()    		HAL_GPIO_WritePin(GPIO_2_GPIO_Port, GPIO_2_Pin, GPIO_PIN_SET)
#define GPIO_2_Clear()  		HAL_GPIO_WritePin(GPIO_2_GPIO_Port, GPIO_2_Pin, GPIO_PIN_RESET)
#define GPIO_2_Toggle()			HAL_GPIO_TogglePin(GPIO_2_GPIO_Port, GPIO_2_Pin)

#define CAN_STB_HIGH()			HAL_GPIO_WritePin(CAN_STB_GPIO_Port, CAN_STB_Pin, GPIO_PIN_SET)
#define CAN_STB_LOW()			HAL_GPIO_WritePin(CAN_STB_GPIO_Port, CAN_STB_Pin, GPIO_PIN_RESET)

#define EEPROM_WP_Set()			HAL_GPIO_WritePin(EEPROM_WP_GPIO_Port, EEPROM_WP_Pin, GPIO_PIN_SET)
#define EEPROM_WP_Clear()		HAL_GPIO_WritePin(EEPROM_WP_GPIO_Port, EEPROM_WP_Pin, GPIO_PIN_RESET)

#define EEPROM_HOLD_Set()		HAL_GPIO_WritePin(EEPROM_HOLD_GPIO_Port, EEPROM_HOLD_Pin, GPIO_PIN_SET)
#define EEPROM_HOLD_Clear()		HAL_GPIO_WritePin(EEPROM_HOLD_GPIO_Port, EEPROM_HOLD_Pin, GPIO_PIN_RESET)

#define LDO_EN_HIGH()			HAL_GPIO_WritePin(LDO_EN_GPIO_Port, LDO_EN_Pin, GPIO_PIN_SET)
#define LDO_EN_LOW()			HAL_GPIO_WritePin(LDO_EN_GPIO_Port, LDO_EN_Pin, GPIO_PIN_RESET)

#define HEART_BEAT_ON()     	(HEART_BEAT_LED_Set())
#define HEART_BEAT_OFF()    	(HEART_BEAT_LED_Clear())

#if(USB_SERIAL_COM_PORT_FEATURE == FEATURE_ENABLE)
#define USART_TRANSMIT(handler, txBuffer, len, delay) 	(WEC_USB_Tx_Data((char *)txBuffer, (int)len))
#define USART_RECEIVE_IT(handler, rxBuffer, len)		(HAL_UART_Receive_IT(handler, rxBuffer, len))
#else
#define USART_TRANSMIT(handler, txBuffer, len, delay) 	(HAL_UART_Transmit(handler, txBuffer, len, delay))
#define USART_RECEIVE_IT(handler, rxBuffer, len)		(HAL_UART_Receive_IT(handler, rxBuffer, len))
#endif	/*USB_SERIAL_COM_PORT_FEATURE*/

//#define UART_RX_BUFFER_SIZE 40

void delay(volatile uint32_t);

int16_t start_Application(void);			/*project code flow start from this function, Note: call this function only in main function*/

int16_t sendDataIn_ASCII_Format(int32_t loopSpeed, uint32_t upTime);
int16_t sendDataIn_Webber_App_Format(int32_t loopSpeed, uint32_t upTime);
void convertAmpereFrameToWebberFrame();

void WEC_USB_Tx_Data(char *ptr, int len);

/*int16_t BLE_FrameTransfer(void);*/

#endif /* BOARD_DEFINE_H_ */
