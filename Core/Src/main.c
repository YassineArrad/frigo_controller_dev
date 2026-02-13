/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "can.h"
#include "dma.h"
#include "i2c.h"
#include "usart.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "math.h"
#include "ntc.h"
//#include "pcf8563.h"

#include "time.h"
#include "config.h"
#include "storage.h"
#include "display.h"
//#define MAX_STATES 8
//#include "fsm.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

//typedef struct {
//	uint8_t event_defrost_flag;
//	uint8_t periodic_defrost_flag;
//	uint8_t long_time_defrost_flag;
//	uint8_t high_interiour_temp_flag;
//	uint8_t low_interiour_temp_flag;
//	uint8_t anti_short_cycle_flag;
//	uint8_t long_time_door_open_flag;
//
//
//} System_state_t;

typedef struct {
	uint16_t interiour_temperature;
	uint16_t evap_temperature;

	uint32_t defrost_start_time;
	uint32_t last_defrost_time;
	uint32_t anti_short_cycle_start_time;
	uint32_t door_open_start_time;

	uint8_t compressor_status;
	uint8_t defrost_fan_status;
	uint8_t door_status;
	uint8_t interiour_fans_status;
	uint8_t interiour_light_status;

	uint8_t event_defrost_flag;
	uint8_t periodic_defrost_flag;
//	uint8_t long_time_defrost_flag;
//	uint8_t high_interiour_temp_flag;
//	uint8_t low_interiour_temp_flag;
	uint8_t anti_short_cycle_flag;
//	uint8_t long_time_door_open_flag;
} Hardware_state_t;

typedef enum {
	S_NORMAL = 0,
	S_OPEN_DOOR,
	S_EVENT_DEFROST,
	S_PERIODIC_DEFROST,
	S_MAINTENANCE,
	S_ALARM,
	S_ERROR,
	S_IDLE,
} StateID;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define FAN5(x) HAL_GPIO_WritePin(OUT1_GPIO_Port, OUT1_Pin, x)
#define FAN4(x) HAL_GPIO_WritePin(OUT2_GPIO_Port, OUT2_Pin, x)
#define FAN3(x) HAL_GPIO_WritePin(OUT3_GPIO_Port, OUT3_Pin, x)
#define FAN2(x) HAL_GPIO_WritePin(OUT4_GPIO_Port, OUT4_Pin, x)
#define FAN1(x) HAL_GPIO_WritePin(OUT5_GPIO_Port, OUT5_Pin, x)
#define COMP(x) HAL_GPIO_WritePin(OUT6_GPIO_Port, OUT6_Pin, x)
#define DEF1(x) HAL_GPIO_WritePin(OUT7_GPIO_Port, OUT7_Pin, x)
#define DEF2(x) HAL_GPIO_WritePin(OUT8_GPIO_Port, OUT8_Pin, x)
#define LAMP(x) HAL_GPIO_WritePin(OUT9_GPIO_Port, OUT9_Pin, x)

#define LED1(x) HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, x)

#define IN1() 	HAL_GPIO_ReadPin(IN1_GPIO_Port, IN1_Pin)
#define IN2() 	HAL_GPIO_ReadPin(IN2_GPIO_Port, IN2_Pin)

#define BTN_R() HAL_GPIO_ReadPin(BTN1_GPIO_Port, BTN1_Pin)
#define BTN_L() HAL_GPIO_ReadPin(BTN2_GPIO_Port, BTN2_Pin)
#define BTN_K() HAL_GPIO_ReadPin(BTN3_GPIO_Port, BTN3_Pin)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// CAN params
CAN_TxHeaderTypeDef TxHeader;
uint8_t TxData[8];
uint32_t TxMailbox;
CAN_RxHeaderTypeDef RxHeader;
uint8_t RxData[8];
CAN_FilterTypeDef canFilterConfig;

// RTC
//RTCDateTime date_time;
DateTime dt;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_CAN1_Init();
  MX_I2C1_Init();
  MX_LPUART1_UART_Init();
  MX_USART1_UART_Init();
  MX_SPI1_Init();
  MX_SPI2_Init();
  MX_TIM6_Init();
  /* USER CODE BEGIN 2 */

  uint8_t res = 0;

  res = time_init(&dt);
  if(res) {
	  Error_Handler();
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 16;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) != HAL_OK)
  {
    Error_Handler();
  }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
