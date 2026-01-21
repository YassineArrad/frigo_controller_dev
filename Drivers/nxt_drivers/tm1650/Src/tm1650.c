/*
 * tm1650.c
 *
 *  Created on: Jan 7, 2026
 *      Author: Yassin
 */

#include "tm1650.h"

const uint8_t tm1650_number[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};

tm1650_t *tm;

void tm1650_init(tm1650_t *handle) {
	tm = handle;

	// start timer
	HAL_TIM_Base_Start(handle->timer);
}

void setDio(Dio_dir_t io) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if(io == INPUT) {
    /*Configure GPIO pin : tm1650_dio_Pin */
    GPIO_InitStruct.Pin = tm->dio_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(tm->dio_port, &GPIO_InitStruct);
  } else {
    /*Configure GPIO pin : tm1650_dio_Pin */
	GPIO_InitStruct.Pin = tm->dio_pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(tm->dio_port, &GPIO_InitStruct);
  }
}

void delay_us(uint32_t us) {
	uint32_t start = TIM6->CNT;
	uint32_t duration = us * 64;
	while(TIM6->CNT - start < duration);
}

void tm1650_start() {
	DIO_UP(tm->dio_port, tm->dio_pin);
//	delay_us(1);
	CLK_UP(tm->clk_port, tm->clk_pin);
	delay_us(1);
	DIO_DN(tm->dio_port, tm->dio_pin);
//	delay_us(1);
	CLK_DN(tm->clk_port, tm->clk_pin);
	delay_us(1);
}

void tm1650_stop() {
	CLK_DN(tm->clk_port, tm->clk_pin);
//	delay_us(1);
	DIO_DN(tm->dio_port, tm->dio_pin);
	delay_us(1);
	CLK_UP(tm->clk_port, tm->clk_pin);
//	delay_us(1);
	DIO_UP(tm->dio_port, tm->dio_pin);
	delay_us(1);
}

void tm1650_send(uint8_t data) {
	// data
	for(uint8_t i = 0; i < 8; i++) {
		CLK_DN(tm->clk_port, tm->clk_pin);
		delay_us(1);
		data & 0x80 ? DIO_UP(tm->dio_port, tm->dio_pin) : DIO_DN(tm->dio_port, tm->dio_pin);
//		delay_us(5);
		data <<= 1;
		CLK_UP(tm->clk_port, tm->clk_pin);
		delay_us(1);
	}

	// ack
	CLK_DN(tm->clk_port, tm->clk_pin);
	setDio(1);
	delay_us(1);
	CLK_UP(tm->clk_port, tm->clk_pin);
	delay_us(1);
	uint8_t ack = HAL_GPIO_ReadPin(TM_DATA_GPIO_Port, TM_DATA_Pin);
	setDio(0);
	if(ack == 0) DIO_DN(tm->dio_port, tm->dio_pin);
}

void tm1650_send_command(uint8_t cmd) {
	tm1650_start();
	tm1650_send(cmd);
	tm1650_stop();
}

void tm1650_send_data(uint8_t address, uint8_t data) {
	tm1650_send_command(TM_DISPLAY_COMMAND(7, 0, 1));
	tm1650_start();
	tm1650_send(TM_MEMORY_ADDRESS(address));
	tm1650_send(data);
	tm1650_stop();
}

void tm1650_clearDisplay() {
	for (uint8_t i = 0; i < 4; i++) {
		tm1650_start();
		tm1650_send(TM_MEMORY_ADDRESS(i));
		tm1650_send(0);
		tm1650_stop();
	}
}

void tm1650_setupDisplay(uint8_t intensity, uint8_t mode, uint8_t active) {
	if(intensity <= 0 || intensity > 7) intensity = 7;
	tm1650_start();
	tm1650_send(TM_MODE_COMMAND);
	tm1650_send(TM_DISPLAY_COMMAND(intensity, mode, active));
	tm1650_stop();
}

