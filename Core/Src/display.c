/*
 * display.c
 *
 *  Created on: Jan 22, 2026
 *      Author: Yassin
 */

#include "display.h"

void displayInit(tm1650_t *tm) {
	tm1650_init(tm);
	tm1650_setupDisplay(7, 0, 1);
	tm1650_clearDisplay();
}

void displayNumber(uint16_t number, uint8_t dot_pos) {
	tm1650_send_data(0, tm1650_number[(int)(number / 1000) % 10] | (dot_pos == 4 ? 0x80 : 0));
	tm1650_send_data(1, tm1650_number[(int)(number / 100) % 10] | (dot_pos == 3 ? 0x80 : 0));
	tm1650_send_data(2, tm1650_number[(int)(number / 10) % 10] | (dot_pos == 2 ? 0x80 : 0));
	tm1650_send_data(3, tm1650_number[number % 10] | (dot_pos == 1 ? 0x80 : 0));
}

void displayInt(uint16_t number) {
	if(number > 9999) number %= 10000;
	displayNumber(number, 0);
}

void displayFloat(float number, uint8_t decimal) {
	if(number > 9999.0) number = 0.0;
	if(decimal > 3) decimal = 3;

	uint16_t intNumber;
	if(decimal > 0) {
		int power = 1;
		for(uint8_t i = 0; i < decimal; i++) {
			power *= 10;
		}
		intNumber = (uint16_t) ((uint32_t)(number * power) % 10000);
	} else {
		intNumber = (uint16_t) number;
	}
	displayNumber(intNumber, decimal+1);
}
