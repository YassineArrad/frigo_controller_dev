/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32l4xx_hal.h"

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

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED1_Pin GPIO_PIN_13
#define LED1_GPIO_Port GPIOC
#define OUT9_Pin GPIO_PIN_0
#define OUT9_GPIO_Port GPIOC
#define NTC3_Pin GPIO_PIN_0
#define NTC3_GPIO_Port GPIOA
#define NTC4_Pin GPIO_PIN_1
#define NTC4_GPIO_Port GPIOA
#define CAN1_CS_Pin GPIO_PIN_2
#define CAN1_CS_GPIO_Port GPIOA
#define CAN1_RST_Pin GPIO_PIN_4
#define CAN1_RST_GPIO_Port GPIOA
#define CAN1_INT_Pin GPIO_PIN_4
#define CAN1_INT_GPIO_Port GPIOC
#define FLASH_CS_Pin GPIO_PIN_5
#define FLASH_CS_GPIO_Port GPIOC
#define NTC1_Pin GPIO_PIN_0
#define NTC1_GPIO_Port GPIOB
#define NTC2_Pin GPIO_PIN_1
#define NTC2_GPIO_Port GPIOB
#define FLASH_RST_Pin GPIO_PIN_2
#define FLASH_RST_GPIO_Port GPIOB
#define DET_12V_Pin GPIO_PIN_10
#define DET_12V_GPIO_Port GPIOB
#define BTN3_Pin GPIO_PIN_12
#define BTN3_GPIO_Port GPIOB
#define BTN2_Pin GPIO_PIN_6
#define BTN2_GPIO_Port GPIOC
#define BTN1_Pin GPIO_PIN_7
#define BTN1_GPIO_Port GPIOC
#define TM_CLK_Pin GPIO_PIN_8
#define TM_CLK_GPIO_Port GPIOC
#define TM_DATA_Pin GPIO_PIN_9
#define TM_DATA_GPIO_Port GPIOC
#define IN1_Pin GPIO_PIN_15
#define IN1_GPIO_Port GPIOA
#define IN2_Pin GPIO_PIN_10
#define IN2_GPIO_Port GPIOC
#define OUT1_Pin GPIO_PIN_11
#define OUT1_GPIO_Port GPIOC
#define OUT2_Pin GPIO_PIN_12
#define OUT2_GPIO_Port GPIOC
#define OUT3_Pin GPIO_PIN_2
#define OUT3_GPIO_Port GPIOD
#define OUT4_Pin GPIO_PIN_3
#define OUT4_GPIO_Port GPIOB
#define OUT5_Pin GPIO_PIN_4
#define OUT5_GPIO_Port GPIOB
#define OUT6_Pin GPIO_PIN_5
#define OUT6_GPIO_Port GPIOB
#define OUT7_Pin GPIO_PIN_8
#define OUT7_GPIO_Port GPIOB
#define OUT8_Pin GPIO_PIN_9
#define OUT8_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
