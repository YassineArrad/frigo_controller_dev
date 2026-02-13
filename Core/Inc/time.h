/*
 * time.h
 *
 *  Created on: Feb 11, 2026
 *      Author: Yassin
 */

#ifndef INC_TIME_H_
#define INC_TIME_H_

#include <stdint.h>
#include "pcf8563.h"

#define SECONDS_PER_DAY 86400
#define SECONDS_FROM_1970_TO_2000 946684800

static const uint8_t daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30};

typedef struct {
	uint8_t yOff;
	uint8_t m;
	uint8_t d;
	uint8_t hh;
	uint8_t mm;
	uint8_t ss;
} DateTime;

uint8_t time_init(DateTime *dt);
uint8_t isElapsed(uint32_t start_time, uint32_t duration);
uint32_t now();

//static uint16_t date2days(uint16_t y, uint8_t m, uint8_t d);
//static uint32_t time2ulong(uint16_t days, uint8_t h, uint8_t m, uint8_t s);
//static uint32_t unixtime(DateTime *dt);

#endif /* INC_TIME_H_ */
