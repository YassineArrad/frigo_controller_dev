/*
 * tm1650.h
 *
 *  Created on: Jan 21, 2026
 *      Author: Yassin
 */

#ifndef NXT_DRIVERS_TM1650_INC_TM1650_H_
#define NXT_DRIVERS_TM1650_INC_TM1650_H_

#include "gpio.h"
#include "tim.h"

#define TM_MODE_COMMAND 0x48
#define TM_KEY_DATA_READ_COMMAND 0x49
#define TM_DISPLAY_COMMAND(b, d, o) (((b & 0x07) << 4) | ((d & 0x01) << 3) | (o & 0x01))
#define TM_MEMORY_ADDRESS(a) (0x68 | ((a & 0x03) << 1))

#define CLK_UP(x, y) HAL_GPIO_WritePin(x, y, SET)
#define CLK_DN(x, y) HAL_GPIO_WritePin(x, y, RESET)
#define DIO_UP(x, y) HAL_GPIO_WritePin(x, y, SET)
#define DIO_DN(x, y) HAL_GPIO_WritePin(x, y, RESET)

typedef enum {
	OUTPUT = 0,
	INPUT
} Dio_dir_t;

typedef struct {
    GPIO_TypeDef *clk_port;
    GPIO_TypeDef *dio_port;
    uint16_t clk_pin;
    uint16_t dio_pin;
    TIM_HandleTypeDef *timer;
} tm1650_t;

extern const uint8_t tm1650_number[10];

void tm1650_init(tm1650_t *handle);
void setDio(Dio_dir_t io);
void delay_us(uint32_t us);
void tm1650_start();
void tm1650_stop();
void tm1650_send(uint8_t data);
void tm1650_send_command(uint8_t cmd);
void tm1650_send_data(uint8_t address, uint8_t data);
void tm1650_clearDisplay();
void tm1650_setupDisplay(uint8_t intensity, uint8_t mode, uint8_t active);

#endif /* NXT_DRIVERS_TM1650_INC_TM1650_H_ */
