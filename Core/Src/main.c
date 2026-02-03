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
#include "pcf8563.h"

#include "config.h"
#include "storage.h"
#include "display.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define OUT1(x) HAL_GPIO_WritePin(OUT1_GPIO_Port, OUT1_Pin, x)
#define OUT2(x) HAL_GPIO_WritePin(OUT2_GPIO_Port, OUT2_Pin, x)
#define OUT3(x) HAL_GPIO_WritePin(OUT3_GPIO_Port, OUT3_Pin, x)
#define OUT4(x) HAL_GPIO_WritePin(OUT4_GPIO_Port, OUT4_Pin, x)
#define OUT5(x) HAL_GPIO_WritePin(OUT5_GPIO_Port, OUT5_Pin, x)
#define OUT6(x) HAL_GPIO_WritePin(OUT6_GPIO_Port, OUT6_Pin, x)
#define OUT7(x) HAL_GPIO_WritePin(OUT7_GPIO_Port, OUT7_Pin, x)
#define OUT8(x) HAL_GPIO_WritePin(OUT8_GPIO_Port, OUT8_Pin, x)
#define OUT9(x) HAL_GPIO_WritePin(OUT9_GPIO_Port, OUT9_Pin, x)

#define LED1(x) HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, x)

#define IN1() HAL_GPIO_ReadPin(IN1_GPIO_Port, IN1_Pin)
#define IN2() HAL_GPIO_ReadPin(IN2_GPIO_Port, IN2_Pin)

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

// flags
uint8_t can103_flag = 0;
uint8_t can104_flag = 0;
uint8_t adc_done_flag = 0;

// ADC parameters
uint8_t inputs[5] = {0};
uint32_t ADC_DMA_RAW[4] = {0};

// flash handle
SPIF_HandleTypeDef hwq25xx;
storage_t hstorage;

// EEPROM handle
static at24cxx_handle_t hat24cxx;

// display handle
tm1650_t hdisplay;

// RTC
RTCDateTime vrtc;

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
	uint8_t adc_samples_count = 0;
	uint16_t adc_result[4] = {0};
	uint32_t adc_accumulator[4] = {0};
	uint8_t display_counter = 0;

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

  // turn off all output
  OUT1(RESET);
  OUT2(RESET);
  OUT3(RESET);
  OUT4(RESET);
  OUT5(RESET);
  OUT6(RESET);
  OUT7(RESET);
  OUT8(RESET);
  OUT9(RESET);

  LED1(RESET);

  TxHeader.IDE = CAN_ID_STD;
  TxHeader.StdId = 0x446;
  TxHeader.RTR = CAN_RTR_DATA;
  TxHeader.DLC = 2;

  canFilterConfig.FilterActivation = CAN_FILTER_ENABLE;
  canFilterConfig.FilterBank = 10;
  canFilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  canFilterConfig.FilterIdHigh = 0x107 << 5;
  canFilterConfig.FilterIdLow = 0;
  canFilterConfig.FilterMaskIdHigh = 0x100 << 5;
  canFilterConfig.FilterMaskIdLow = 0;
  canFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
  canFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
  canFilterConfig.SlaveStartFilterBank = 0;

  uint8_t res = 0;

  // RTC

  RTCDateTime date_time;
  res = PCF8563_Init(&hi2c1);
  if(res) {
	  Error_Handler();
  }
//  PCF8563_SetDateTime(&date_time);
  res = PCF8563_GetDateTime(&date_time);
  if(res) {
	  Error_Handler();
  }

  // CAN

  res = HAL_CAN_ConfigFilter(&hcan1, &canFilterConfig);
  if (res) {
	  Error_Handler();
  }

  res = HAL_CAN_Start(&hcan1);
  if (res) {
	  Error_Handler();
  }

  res = HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
  if (res) {
	  Error_Handler();
  }

  // ADC
  res = HAL_ADC_Start_DMA(&hadc1, ADC_DMA_RAW, 4);
  if (res) {
	  Error_Handler();
  }

  hstorage.hspif = &hwq25xx;
  hstorage.hspi = &hspi2;
  hstorage.cs_port = FLASH_CS_GPIO_Port;
  hstorage.cs_pin = FLASH_CS_Pin;
  res = storage_init(&hstorage);
  if(res) {
	  Error_Handler();
  }

  // EEPROM
  res = config_init(&hat24cxx, AT24C08, AT24CXX_ADDRESS_A011);
  if(res) {
    Error_Handler();
  }

  config_t config = {0};

  res = config_read(&hat24cxx, &config);
  if(res) {
    Error_Handler();
  }

  if(config.signature != CONFIG_SIGNATURE) {
    // default configuration
    config.signature = CONFIG_SIGNATURE;
    config.min_temp = CONFIG_DEF_MIN_TEMP;
    config.max_temp = CONFIG_DEF_MAX_TEMP;
    config.sensor1_hyh = CONFIG_DEF_SEN1_HYH;
    config.sensor1_hyl = CONFIG_DEF_SEN1_HYL;
    config.sensor1_ofs = CONFIG_DEF_SEN1_OFS;
    config.sensor2_hyh = CONFIG_DEF_SEN2_HYH;
    config.sensor2_hyl = CONFIG_DEF_SEN2_HYL;
    config.sensor2_ofs = CONFIG_DEF_SEN2_OFS;
    config.sensor3_hyh = CONFIG_DEF_SEN3_HYH;
    config.sensor3_hyl = CONFIG_DEF_SEN3_HYL;
    config.sensor3_ofs = CONFIG_DEF_SEN3_OFS;
    config.sensor4_hyh = CONFIG_DEF_SEN4_HYH;
    config.sensor4_hyl = CONFIG_DEF_SEN4_HYL;
    config.sensor4_ofs = CONFIG_DEF_SEN4_OFS;
    res = config_write(&hat24cxx, &config);
    if(res) {
      Error_Handler();
    }
  } else {
    // TODO: make validation function
    // validate configuration
    uint8_t validation = 0;

    if(config.min_temp == 0xff || config.max_temp == 0xff || config.min_temp > config.max_temp) {
      config.min_temp = CONFIG_DEF_MIN_TEMP;
      config.max_temp = CONFIG_DEF_MAX_TEMP;
      validation = 1;
    }

    if(config.sensor1_hyl == 0xff || config.sensor1_hyh == 0xff || config.sensor1_hyl > config.sensor1_hyh) {
      config.sensor1_hyh = CONFIG_DEF_SEN1_HYH;
      config.sensor1_hyl = CONFIG_DEF_SEN1_HYL;
      validation = 1;
    }

    if(config.sensor2_hyl == 0xff || config.sensor2_hyh == 0xff || config.sensor2_hyl > config.sensor2_hyh) {
      config.sensor2_hyh = CONFIG_DEF_SEN2_HYH;
      config.sensor2_hyl = CONFIG_DEF_SEN2_HYL;
      validation = 1;
    }

    if(config.sensor3_hyl == 0xff || config.sensor3_hyh == 0xff || config.sensor3_hyl > config.sensor3_hyh) {
      config.sensor3_hyh = CONFIG_DEF_SEN3_HYH;
      config.sensor3_hyl = CONFIG_DEF_SEN3_HYL;
      validation = 1;
    }

    if(config.sensor4_hyl == 0xff || config.sensor4_hyh == 0xff || config.sensor4_hyl > config.sensor4_hyh) {
      config.sensor4_hyh = CONFIG_DEF_SEN4_HYH;
      config.sensor4_hyl = CONFIG_DEF_SEN4_HYL;
      validation = 1;
    }

    if(validation) {
      res = config_write(&hat24cxx, &config);
      if(res) {
        Error_Handler();
      }
    }
  }

  // DISPLAY
  hdisplay.clk_port = TM_CLK_GPIO_Port;
  hdisplay.dio_port = TM_DATA_GPIO_Port;
  hdisplay.clk_pin = TM_CLK_Pin;
  hdisplay.dio_pin = TM_DATA_Pin;
  hdisplay.timer = &htim6;

  displayInit(&hdisplay);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if(can103_flag == 1) {
		  LED1(SET);
		  HAL_Delay(500);
		  LED1(RESET);
		  HAL_Delay(500);
	  } else {
		  inputs[0] = IN1();
		  inputs[1] = IN2();
		  inputs[2] = BTN_L();
		  inputs[3] = BTN_R();
		  inputs[4] = BTN_K();

//		  HAL_Delay(500);
	  }

	  if(can104_flag == 1) {
		  can104_flag = 0;

		  TxData[0] = (uint8_t) (config.min_temp >> 8);
		  TxData[1] = (uint8_t) (config.min_temp);
		  TxData[2] = (uint8_t) (config.max_temp >> 8);
		  TxData[3] = (uint8_t) (config.max_temp);
		  TxHeader.DLC = 4;

		  res = HAL_CAN_AddTxMessage(&hcan1, &TxHeader, TxData, &TxMailbox);
		  if(res != HAL_OK) {
			  Error_Handler();
		  }

	  }

	  if(adc_done_flag == 1) {
		  if(adc_samples_count < 10) {
			  adc_samples_count++;
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_accumulator[i] += ADC_DMA_RAW[i];
			  }
		  } else {
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_result[i] = NTC_ADC2Temperature((uint16_t)adc_accumulator[i] / 10);
			  }
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_accumulator[i] = 0;
			  }

			  adc_samples_count = 0;
		  }
		  adc_done_flag = 0;
		  HAL_ADC_Start_DMA(&hadc1, ADC_DMA_RAW, 4);
	  }

	  if(inputs[2] == 0) {
		  displayFloat((float)(config.min_temp / 10.0), 1);
	  }
	  else if(inputs[3] == 0) {
		  displayFloat((float)(config.max_temp / 10.0), 1);
	  }
	  else {
		  displayInt(display_counter);
		  HAL_Delay(1000);
		  displayFloat((float)(adc_result[display_counter] / 10.0), 1);
		  HAL_Delay(1000);
		  display_counter++;
		  if(display_counter > 3) {
			  display_counter = 0;
		  }
	  }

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
  adc_done_flag = 1;
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) != HAL_OK)
  {
    Error_Handler();
  }
  if (RxHeader.StdId == 0x103)
  {
	  can103_flag = RxData[0];
  }
  if(RxHeader.StdId == 0x104 && RxHeader.RTR == CAN_RTR_REMOTE)
  {
	  can104_flag = 1;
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
