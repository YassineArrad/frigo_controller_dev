/*
 * time.c
 *
 *  Created on: Feb 11, 2026
 *      Author: Yassin
 */

#include "time.h"
#include "i2c.h"

RTCDateTime RTC_dt;

uint16_t date2days(uint16_t y, uint8_t m, uint8_t d) {
  if (y >= 2000U) y -= 2000U;
  uint16_t days = d;
  for (uint8_t i = 1; i < m; ++i)
//    days += pgm_read_byte(daysInMonth + i - 1);
	  days += daysInMonth[i-1];
  if (m > 2 && y % 4 == 0) ++days;
  return days + 365 * y + (y + 3) / 4 - 1;
}

uint32_t time2ulong(uint16_t days, uint8_t h, uint8_t m, uint8_t s) {
  return ((days * 24UL + h) * 60 + m) * 60 + s;
}

uint32_t unixtime(DateTime *dt) {
  uint32_t t;
  uint16_t days = date2days(dt->yOff, dt->m, dt->d);
  t = time2ulong(days, dt->hh, dt->mm, dt->ss);
  t += SECONDS_FROM_1970_TO_2000; // seconds from 1970 to 2000

  return t;
}

uint8_t time_init(DateTime *dt) {
	  uint8_t res = PCF8563_Init(&hi2c1);
	  if(res) {
		  return res;
	  }
//
//	  RTCDateTime temp_time = {
//			  .Year = 2026,
//			  .Month = 2,
//			  .Day = 13,
//			  .Hour = 16,
//			  .Minute = 47,
//			  .Second = 30,
//	  };
//	  res = PCF8563_SetDateTime(&temp_time);

	  res = PCF8563_GetDateTime(&RTC_dt);
	  if(res) {
		  return res;
	  }

	  if(RTC_dt.Year >= 2000) {
		  dt->yOff = RTC_dt.Year - 2000;
	  } else {
		  dt->yOff = RTC_dt.Year;
	  }
	  dt->m = bcd2dec(RTC_dt.Month);
	  dt->d = bcd2dec(RTC_dt.Day);
	  dt->hh = bcd2dec(RTC_dt.Hour);
	  dt->mm = bcd2dec(RTC_dt.Minute);
	  dt->ss = bcd2dec(RTC_dt.Second);

	  return res;
}

uint8_t isElapsed(uint32_t start_time, uint32_t duration) {
	uint32_t current_time = now();
	if(current_time - start_time >= duration) {
		return 1;
	}
	return 0;
}

uint32_t now(DateTime *dt) {
	// update time
	uint8_t err = PCF8563_GetDateTime(&RTC_dt);
	if(err) {
	  return -1;
	}

	if(RTC_dt.Year >= 2000) {
	  dt->yOff = bcd2dec(RTC_dt.Year) - 2000;
	} else {
	  dt->yOff = bcd2dec(RTC_dt.Year);
	}
	dt->m = bcd2dec(RTC_dt.Month);
	dt->d = bcd2dec(RTC_dt.Day);
	dt->hh = bcd2dec(RTC_dt.Hour);
	dt->mm = bcd2dec(RTC_dt.Minute);
	dt->ss = bcd2dec(RTC_dt.Second);

	return unixtime(dt);
}
