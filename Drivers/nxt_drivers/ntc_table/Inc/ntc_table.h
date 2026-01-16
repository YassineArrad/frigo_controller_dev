/*
 * ntc_table.h
 *
 *  Created on: Jan 15, 2026
 *      Author: Yassin
 */

#ifndef NXT_DRIVERS_NTC_TABLE_INC_NTC_TABLE_H_
#define NXT_DRIVERS_NTC_TABLE_INC_NTC_TABLE_H_

#include "pgmspace.h"

// Value when sum of ADC values is more than first value in table
#define TEMPERATURE_UNDER -550
// Value when sum of ADC values is less than last value in table
#define TEMPERATURE_OVER 1550
// Value corresponds to first entry in table
#define TEMPERATURE_TABLE_START -550
// Table step
#define TEMPERATURE_TABLE_STEP 10

// Type of each table item. If sum fits into 16 bits - uint16_t, else - uint32_t
typedef uint16_t temperature_table_entry_type;
// Type of table index. If table has more than 255 items, then uint16_t, else - uint8_t
typedef uint8_t temperature_table_index_type;
// Access method to table entry. Should correspond to temperature_table_entry_type
#define TEMPERATURE_TABLE_READ(i) pgm_read_word(&termo_table[i])

extern const temperature_table_entry_type termo_table[] PROGMEM;

int16_t calc_temperature(temperature_table_entry_type adcsum);

#endif /* NXT_DRIVERS_NTC_TABLE_INC_NTC_TABLE_H_ */
