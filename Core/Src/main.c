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
typedef enum {
	NORMAL = 0,
	OPENED_DOOR,
	PERIODIC_DEFROST,
	EVENT_DEFROST,
	MAINTENANCE,
} FSM_State_t;

typedef struct {
	uint8_t event_defrost_flag;
	uint8_t periodic_defrost_flag;
	uint8_t long_time_defrost_flag;
	uint8_t high_interiour_temp_flag;
	uint8_t low_interiour_temp_flag;
	uint8_t anti_short_cycle_flag;
	uint8_t long_time_door_open_flag;

	uint32_t defrost_start_time;
	uint32_t last_defrost_time;
	uint32_t anti_short_cycle_start_time;
	uint32_t door_open_start_time;

	FSM_State_t fsm_state;
} System_state_t;

typedef struct {
	uint16_t interiour_temperature;
	uint16_t evap_temperature;

	uint8_t compressor_status;
	uint8_t defrost_fan_status;
	uint8_t door_status;
	uint8_t interiour_fans_status;
	uint8_t interiour_light_status;
} Hardware_state_t;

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

#define DOOR_OPEN 1
#define DOOR_CLOSED 0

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
RTCDateTime date_time;

// States
Hardware_state_t hardware_state;
System_state_t system_state;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
uint8_t isElapsed(uint32_t start_time, uint32_t duration);
uint32_t now();

void startCompressor();
void stopCompressor();
void startDeFrost();
void stopDeFrost();
void startInteriorFans();
void stopInteriorFans();
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void startCompressor() {
	COMP(SET);
	hardware_state.compressor_status = 1;
}

void stopCompressor() {
	COMP(RESET);
	hardware_state.compressor_status = 0;
	system_state.anti_short_cycle_flag = 1;
	system_state.anti_short_cycle_start_time = now();
}

void startDeFrost() {
	DEF1(SET);
	hardware_state.defrost_fan_status = 1;
}

void stopDeFrost() {
	DEF1(RESET);
	hardware_state.defrost_fan_status = 0;
}

void startInteriorFans() {
	FAN1(SET);
	FAN2(SET);
	FAN3(SET);
	FAN4(SET);
	FAN5(SET);
	DEF2(SET);
	hardware_state.interiour_fans_status = 1;
}

void stopInteriorFans() {
	FAN1(RESET);
	FAN2(RESET);
	FAN3(RESET);
	FAN4(RESET);
	FAN5(RESET);
	DEF2(RESET);
	hardware_state.interiour_fans_status = 0;
}

void startLamp() {
	LAMP(SET);
	hardware_state.interiour_light_status = 1;
}

void stopLamp() {
	LAMP(RESET);
	hardware_state.interiour_light_status = 0;
}

uint8_t isElapsed(uint32_t start_time, uint32_t duration) {
	uint32_t current_time = now();
	if(current_time - start_time >= duration) {
		return 1;
	}
	return 0;
}

uint32_t now() {
	// update time
	uint8_t err = PCF8563_GetDateTime(&date_time);
	if(err) {
	  Error_Handler();
	}
	return (date_time.Hour * date_time.Minute * date_time.Second);
}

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
//	uint8_t display_counter = 0;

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
  FAN5(RESET);
  FAN4(RESET);
  FAN3(RESET);
  FAN2(RESET);
  FAN1(RESET);
  COMP(RESET);
  DEF1(RESET);
  DEF2(RESET);
  LAMP(RESET);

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
	config.evap_min_temp = CONFIG_DEF_EVAP_MIN_TEMP;
	config.defrost_interval = CONFIG_DEF_DEFROST_INTERVAL;
	config.defrost_duration = CONFIG_DEF_DEFROST_DURATION;
	config.defrost_timeout = CONFIG_DEF_DEFROST_TIMEOUT;
	config.anti_short_cycle_delay = CONFIG_DEF_ANTI_SHORT_CYCLE_DELAY;
	config.door_open_alarm_delay = CONFIG_DEF_DOOR_OPEN_ALARM_DELAY;
    config.sensor1_ofs = CONFIG_DEF_SEN1_OFS;
    config.sensor2_ofs = CONFIG_DEF_SEN2_OFS;
    config.sensor3_ofs = CONFIG_DEF_SEN3_OFS;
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

    // TODO: add more validation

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

  // RTC

  res = PCF8563_Init(&hi2c1);
  if(res) {
	  Error_Handler();
  }
  // PCF8563_SetDateTime(&date_time);
  res = PCF8563_GetDateTime(&date_time);
  if(res) {
	  Error_Handler();
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  // Temperature reading
	  if(adc_done_flag == 1) {
		  if(adc_samples_count < 10) {
			  adc_samples_count++;
			  // fill accumulator array
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_accumulator[i] += ADC_DMA_RAW[i];
			  }
		  } else {
			  // fill values array
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_result[i] = NTC_ADC2Temperature((uint16_t)adc_accumulator[i] / 10);
			  }
			  // clear accumulator array
			  for(uint8_t i = 0; i < 4; i++) {
				  adc_accumulator[i] = 0;
			  }
			  // update hardware state
			  hardware_state.interiour_temperature = ((adc_result[0] + adc_result[1] + adc_result[2]) / 3);
			  hardware_state.evap_temperature = adc_result[3];
			  // reset counter
			  adc_samples_count = 0;
		  }
		  // drop conversion flag
		  adc_done_flag = 0;
		  // start new conversion
		  HAL_ADC_Start_DMA(&hadc1, ADC_DMA_RAW, 4);
	  }

	  // set flags

	  // Door opened
	  if(IN1() == DOOR_OPEN && hardware_state.door_status == DOOR_CLOSED) {
		  system_state.door_open_start_time = now();
		  hardware_state.door_status = DOOR_OPEN;
	  }

	  // Door closed
	  if(hardware_state.door_status == DOOR_OPEN && IN1() == DOOR_CLOSED) {
		  hardware_state.door_status = DOOR_CLOSED;
	  }

	  // Door open timeout
	  if(hardware_state.door_status == DOOR_OPEN
			  && isElapsed(system_state.door_open_start_time, config.door_open_alarm_delay)) {
		  system_state.long_time_door_open_flag = 1;
	  }

	  // Anti short cycle flag reset
	  if(system_state.anti_short_cycle_flag
			  && isElapsed(system_state.anti_short_cycle_start_time, config.anti_short_cycle_delay)) {
		  system_state.anti_short_cycle_flag = 0;
	  }

	  // De-Frost event set
	  if(hardware_state.evap_temperature <= config.evap_min_temp
			  && system_state.fsm_state == EVENT_DEFROST
			  && system_state.event_defrost_flag == 0) {
		  system_state.event_defrost_flag = 1;
	  }

	  // De-Frost event reset
	  if(system_state.event_defrost_flag
			  && system_state.fsm_state == EVENT_DEFROST
			  && hardware_state.evap_temperature >= config.evap_min_temp) {
		  system_state.event_defrost_flag = 0;
	  }

	  // De-Frost event timeout
	  if(system_state.event_defrost_flag
			  && system_state.fsm_state == EVENT_DEFROST
			  && isElapsed(system_state.defrost_start_time, config.defrost_timeout)
	  	  	  && hardware_state.evap_temperature <= config.evap_min_temp) {
		  system_state.long_time_defrost_flag = 1;
	  }

	  // Periodic De-Frost set
	  if(system_state.periodic_defrost_flag == 0
			  && isElapsed(system_state.last_defrost_time, config.defrost_interval)) {
		  system_state.periodic_defrost_flag = 1;
	  }

	  // Periodic De-Frost reset
	  if(system_state.periodic_defrost_flag
			  && system_state.fsm_state == PERIODIC_DEFROST
			  && isElapsed(system_state.defrost_start_time, config.defrost_duration)) {
		  system_state.periodic_defrost_flag = 0;
		  system_state.last_defrost_time = now();
	  }

	  // switch states

	  if(system_state.event_defrost_flag
			  && system_state.fsm_state != MAINTENANCE
			  && system_state.fsm_state != OPENED_DOOR) {
		  system_state.fsm_state = EVENT_DEFROST;
	  }

	  if(system_state.periodic_defrost_flag
			  && system_state.fsm_state != MAINTENANCE
			  && system_state.fsm_state != OPENED_DOOR
			  && system_state.fsm_state != EVENT_DEFROST
			  ) {
		  system_state.fsm_state = PERIODIC_DEFROST;
	  }

	  if(hardware_state.door_status == DOOR_OPEN
			  && system_state.fsm_state != MAINTENANCE) {
		  system_state.fsm_state = OPENED_DOOR;
	  }


	  switch (system_state.fsm_state) {
		case NORMAL:
			stopLamp();
			startInteriorFans();
			if(hardware_state.interiour_temperature >= config.max_temp) {
				startCompressor();
			}
			if(hardware_state.interiour_temperature <= config.min_temp) {
				stopCompressor();
			}
			break;
		case OPENED_DOOR:
			startLamp();
			stopCompressor();
			stopInteriorFans();
			stopDeFrost();
			break;
		case PERIODIC_DEFROST:
			stopLamp();
			stopCompressor();
			startInteriorFans();
			startDeFrost();
			system_state.defrost_start_time = now();
			break;
		case EVENT_DEFROST:
			stopLamp();
			stopCompressor();
			startInteriorFans();
			startDeFrost();
			system_state.defrost_start_time = now();
			break;
		case MAINTENANCE:
			stopLamp();
			stopCompressor();
			stopInteriorFans();
			stopDeFrost();
			break;
		default:
			break;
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
