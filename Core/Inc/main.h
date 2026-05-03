/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2021 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define TS_1_Pin GPIO_PIN_4
#define TS_1_GPIO_Port GPIOA
#define TS_2_Pin GPIO_PIN_5
#define TS_2_GPIO_Port GPIOA
#define CAN_STB_Pin GPIO_PIN_2
#define CAN_STB_GPIO_Port GPIOB
#define GPIO_1_Pin GPIO_PIN_10
#define GPIO_1_GPIO_Port GPIOB
#define GPIO_2_Pin GPIO_PIN_11
#define GPIO_2_GPIO_Port GPIOB
#define SPI2_CS_Pin GPIO_PIN_8
#define SPI2_CS_GPIO_Port GPIOA
#define EEPROM_CS_Pin GPIO_PIN_9
#define EEPROM_CS_GPIO_Port GPIOA
#define EEPROM_HOLD_Pin GPIO_PIN_6
#define EEPROM_HOLD_GPIO_Port GPIOC
#define EEPROM_WP_Pin GPIO_PIN_7
#define EEPROM_WP_GPIO_Port GPIOC
#define LDO_EN_Pin GPIO_PIN_10
#define LDO_EN_GPIO_Port GPIOA
#define HEART_BEAT_LED_Pin GPIO_PIN_7
#define HEART_BEAT_LED_GPIO_Port GPIOB
#define SF_LED_Pin GPIO_PIN_8
#define SF_LED_GPIO_Port GPIOB
#define PF_LED_Pin GPIO_PIN_9
#define PF_LED_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
