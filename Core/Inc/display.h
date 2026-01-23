/*
 * display.h
 *
 *  Created on: Jan 22, 2026
 *      Author: Yassin
 */

#ifndef INC_DISPLAY_H_
#define INC_DISPLAY_H_

#include "tm1650.h"

void displayInit(tm1650_t *tm);
void displayNumber(uint16_t number, uint8_t dot_pos);
void displayInt(uint16_t number);
void displayFloat(float number, uint8_t decimal);

#endif /* INC_DISPLAY_H_ */
