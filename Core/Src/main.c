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
#include "ntc_table.h"
#include "wq25xx.h"
#include "at24cxxx_interface.h"
#include "at24cxxx.h"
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

#define NTC_BETA                3950
#define NTC_ROOM_TEMP           10000
#define NTC_DIVIDER_RESISTANCE  10000.0f
#define MAX_ADC_VALUE           4095
#define SAMPLE_NUMBER           5

/* constants of Steinhart-Hart equation */
#define A 0.0008736528f
#define B 0.0002538930f
#define C 0.0000001816f

#define CLK_UP HAL_GPIO_WritePin(TM_CLK_GPIO_Port, TM_CLK_Pin, SET)
#define CLK_DN HAL_GPIO_WritePin(TM_CLK_GPIO_Port, TM_CLK_Pin, RESET)
#define DIO_UP HAL_GPIO_WritePin(TM_DATA_GPIO_Port, TM_DATA_Pin, SET)
#define DIO_DN HAL_GPIO_WritePin(TM_DATA_GPIO_Port, TM_DATA_Pin, RESET)

#define TM16XX_CMD_DATA_AUTO 0x40
#define TM16XX_CMD_DATA_READ 0x42     // command to read data used on two wire interfaces of TM1637
#define TM16XX_CMD_DATA_FIXED 0x44
#define TM16XX_CMD_DISPLAY 0x80
#define TM16XX_CMD_ADDRESS 0xC0

#define TM1650_DISPMODE_4x8 0x01
#define TM1650_DISPMODE_4x7 0x09

#define TM1650_CMD_MODE  0x48
#define TM1650_CMD_DATA_READ  0x4F		// 0x4F is compatible with FD650 FD650B, TM1650 datasheet mentions both 0x49 and 0x4F, see pull request #19
#define TM1650_CMD_ADDRESS  0x68

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
CAN_TxHeaderTypeDef TxHeader;
uint8_t TxData[8];
uint32_t TxMailbox;

CAN_RxHeaderTypeDef RxHeader;
uint8_t RxData[8];

CAN_FilterTypeDef canFilterConfig;

uint8_t datacheck = 0;
uint8_t eepromFlag = 0;
uint8_t inputs[5] = {0};
uint32_t ADC_VAL[4] = {0};
uint8_t isADCDone = 0;
uint8_t count = 0;

SPIF_HandleTypeDef hwq25xx;

static at24cxx_handle_t gs_handle;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

uint8_t eeprom_init(at24cxx_t type, at24cxx_address_t address) {
	uint8_t res;

	DRIVER_AT24CXX_LINK_INIT(&gs_handle, at24cxx_handle_t);
	DRIVER_AT24CXX_LINK_IIC_INIT(&gs_handle, at24cxx_interface_iic_init);
	DRIVER_AT24CXX_LINK_IIC_DEINIT(&gs_handle, at24cxx_interface_iic_deinit);
	DRIVER_AT24CXX_LINK_IIC_READ(&gs_handle, at24cxx_interface_iic_read);
	DRIVER_AT24CXX_LINK_IIC_WRITE(&gs_handle, at24cxx_interface_iic_write);
	DRIVER_AT24CXX_LINK_IIC_READ_ADDRESS16(&gs_handle, at24cxx_interface_iic_read_address16);
	DRIVER_AT24CXX_LINK_IIC_WRITE_ADDRESS16(&gs_handle, at24cxx_interface_iic_write_address16);
	DRIVER_AT24CXX_LINK_DELAY_MS(&gs_handle, at24cxx_interface_delay_ms);
	DRIVER_AT24CXX_LINK_DEBUG_PRINT(&gs_handle, at24cxx_interface_debug_print);

	/* set chip type */
	res = at24cxx_set_type(&gs_handle, type);
	if (res != 0)
	{
		at24cxx_interface_debug_print("at24cxx: set type failed.\n");

		return 1;
	}

	/* set addr pin */
	res = at24cxx_set_addr_pin(&gs_handle, address);
	if (res != 0)
	{
		at24cxx_interface_debug_print("at24cxx: set address pin failed.\n");

		return 1;
	}

	/* at24cxx init */
	res = at24cxx_init(&gs_handle);
	if (res != 0)
	{
		at24cxx_interface_debug_print("at24cxx: init failed.\n");

		return 1;
	}

	return 0;
}

uint8_t eeprom_read(uint32_t address, uint8_t *buf, uint16_t len) {
	return at24cxx_read(&gs_handle, address, buf, len);
}

uint8_t eeprom_write(uint32_t address, uint8_t *buf, uint16_t len) {
	return at24cxx_write(&gs_handle, address, buf, len);
}

uint8_t eeprom_deinit() {
	return at24cxx_deinit(&gs_handle);
}

void setDio(uint8_t io) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if(io == 1) {
    /*Configure GPIO pin : tm_dio_Pin */
    GPIO_InitStruct.Pin = TM_DATA_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(TM_DATA_GPIO_Port, &GPIO_InitStruct);
  } else {
    /*Configure GPIO pin : tm_dio_Pin */
	GPIO_InitStruct.Pin = TM_DATA_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(TM_DATA_GPIO_Port, &GPIO_InitStruct);
  }
}

void delay_us(uint32_t us) {
	uint32_t start = TIM6->CNT;
	uint32_t duration = us * 64;
	while(TIM6->CNT - start < duration);
}

void tm_start() {
	DIO_UP;
	CLK_UP;
	delay_us(100);
	DIO_DN;
	CLK_DN;
	delay_us(100);
}

void tm_stop() {
	DIO_DN;
	CLK_DN;
	delay_us(100);
	CLK_UP;
	DIO_UP;
	delay_us(100);
}

void tm_send(uint8_t data) {
	for(uint8_t i = 0; i < 8; i++) {
		CLK_DN;
		delay_us(100);
		data & 0x80 ? DIO_UP : DIO_DN;
		delay_us(100);
		data <<= 1;
		CLK_UP;
		delay_us(100);
	}
	delay_us(200);

	CLK_DN;
	setDio(1);
	delay_us(100);
	CLK_UP;
	delay_us(100);
	uint8_t ack = HAL_GPIO_ReadPin(TM_DATA_GPIO_Port, TM_DATA_Pin);
	if (ack == 0)
	  DIO_DN;
	setDio(0);
}

void tm_send_command(uint8_t cmd) {
	tm_start();
	tm_send(cmd);
	tm_stop();
}

void tm_send_data(uint8_t address, uint8_t data) {
	tm_send_command(TM16XX_CMD_DATA_FIXED);							// use fixed addressing for data
	tm_start();
	tm_send(TM1650_CMD_ADDRESS | address<<1);						// address command + address
	tm_send(data);
	tm_stop();
}

void clearDisplay() {
	for (uint8_t i = 0; i < 1; i++) {
		tm_send_data(i, 0);
	}
}

void setupDisplay(uint8_t active, uint8_t intensity) {
	if(intensity <= 0 || intensity > 7) intensity = 7;
	tm_start();
	tm_send(TM1650_CMD_MODE);
	tm_send( (intensity << 4) | (active ? 0x01 : 0x00));
	tm_stop();
}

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

  // start timer
  HAL_TIM_Base_Start(&htim6);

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

//  tm_start();
//  tm_send(TM1650_CMD_MODE);
//  tm_send(0x71);
//  tm_stop();
//
//  tm_start();
//  tm_send(TM1650_CMD_ADDRESS);
//  tm_send(0x03);
//  tm_stop();

//  clearDisplay();
//  setupDisplay(1, 7);
//  tm_send_command(0x71);
//  tm_send_data(0, 2);
//  tm_send_data(1, 3);
//  tm_send_data(2, 4);
//  tm_send_data(3, 5);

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


  res = HAL_CAN_ConfigFilter(&hcan1, &canFilterConfig);
  if (res != 0) {
	  Error_Handler();
  }

  res = HAL_CAN_Start(&hcan1);
  if (res != 0) {
	  Error_Handler();
  }

  res = HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
  if (res != 0) {
	  Error_Handler();
  }


  res = HAL_ADC_Start_DMA(&hadc1, ADC_VAL, 4);
  if (res != 0) {
	  Error_Handler();
  }

  uint8_t adc_count = 0;
  uint32_t adc_measure[4] = {0};
  uint16_t adc_res[4] = {0};


  res = SPIF_Init(&hwq25xx, &hspi2, FLASH_CS_GPIO_Port, FLASH_CS_Pin);
  if (res != 0) {
	  Error_Handler();
  }

  res = eeprom_init(AT24C08, AT24CXX_ADDRESS_A011);
  if (res != 0) {
	  Error_Handler();
  }

//  uint8_t writeBuf[2] = {0xAA, 0xBB};
  uint8_t readBuf[8] = {0};

//  res = eeprom_write(0, writeBuf, 2);
//  if(res != 0) {
//	  Error_Handler();
//  }

  res = eeprom_read(0, readBuf, 8);
  if(res != 0) {
	  Error_Handler();
  }


  // working test
  // start condition -> device address (\w R/W bit set to 0) -> word address byte -> data values
  // device address A0
  // word address 00
  // data values AA BB

//  HAL_I2C_Mem_Write(&hi2c1, 0xA0, 0x02, I2C_MEMADD_SIZE_8BIT, writeBuf, 2, 100);
//  HAL_I2C_Mem_Read(&hi2c1, 0xA0, 0x02, I2C_MEMADD_SIZE_8BIT, readBuf, 2, 100);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if(datacheck == 1) {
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

		  HAL_Delay(500);
	  }

	  if(eepromFlag == 1) {
		  eepromFlag = 0;

		  TxData[0] = readBuf[0];
		  TxData[1] = readBuf[1];

		  res = HAL_CAN_AddTxMessage(&hcan1, &TxHeader, TxData, &TxMailbox);
		  if(res != HAL_OK) {
			  Error_Handler();
		  }

	  }

	  if(isADCDone == 1) {
		  if(adc_count < 10) {
			  adc_count++;
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_measure[i] += ADC_VAL[i];
			  }
		  } else {
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_res[i] = calc_temperature(adc_measure[i]);
			  }
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_measure[i] = 0;
			  }

			  adc_count = 0;
		  }
		  isADCDone = 0;
		  HAL_ADC_Start_DMA(&hadc1, ADC_VAL, 4);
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
  isADCDone = 1;
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) != HAL_OK)
  {
    Error_Handler();
  }
  if (RxHeader.StdId == 0x103)
  {
	  datacheck = RxData[0];
  }
  if(RxHeader.StdId == 0x104 && RxHeader.RTR == CAN_RTR_REMOTE)
  {
	  eepromFlag = RxData[0];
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
