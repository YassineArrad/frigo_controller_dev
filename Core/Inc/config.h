/*
 * config.h
 *
 *  Created on: Jan 26, 2026
 *      Author: Yassin
 */

#ifndef INC_CONFIG_H_
#define INC_CONFIG_H_

#include "at24cxxx_interface.h"
#include "at24cxxx.h"

#define CONFIG_BASE_ADDR					0x00
#define CONFIG_SIGNATURE					'/'

#define CONFIG_DEF_MIN_TEMP					240 				// 2.0 degC
#define CONFIG_DEF_MAX_TEMP					300 				// 8.0 degC

#define CONFIG_DEF_EVAP_MIN_TEMP			230				// 0.0 degC
#define CONFIG_DEF_DEFROST_INTERVAL			(5 * 60) // (3 * 60 * 60)	// 3h
#define CONFIG_DEF_DEFROST_DURATION			60 // (5 * 60)		// 5min
#define CONFIG_DEF_DEFROST_TIMEOUT			60 // (10 * 60)		// 10min
#define CONFIG_DEF_ANTI_SHORT_CYCLE_DELAY	30 // (3 * 60)		// 3min

#define CONFIG_DEF_DOOR_OPEN_ALARM_DELAY	30 // (5 * 60)		// 5min

#define CONFIG_DEF_SEN1_OFS 				0				// 0.0 degC
#define CONFIG_DEF_SEN2_OFS 				0				// 0.0 degC
#define CONFIG_DEF_SEN3_OFS 				0				// 0.0 degC
#define CONFIG_DEF_SEN4_OFS 				0				// 0.0 degC


// TODO: fill out
typedef struct {
    uint8_t signature;

    // internal params
    uint16_t min_temp;
    uint16_t max_temp;

    // compressor params
	uint32_t anti_short_cycle_delay;	// example 180s (if compressor was ON wait 180s before compressor start)

    // evaporator params
    uint16_t evap_min_temp;
	uint32_t defrost_interval;			// example 3h (every 3h do a de-frost cycle)
	uint32_t defrost_duration;			// example 5min (de-frost cycle is 5min)
	uint32_t defrost_timeout;			// example 10min (alarm if the temperature <= evap_min_temp more than 10min)

	// door params
	uint32_t door_open_alarm_delay;		// example 5min (door stays open 5min start alarm)

    // sensors params
    int sensor1_ofs;
	int sensor2_ofs;
	int sensor3_ofs;
	int sensor4_ofs;

} config_t;

uint8_t config_init(at24cxx_handle_t *handle, at24cxx_t type, at24cxx_address_t address);
uint8_t config_read(at24cxx_handle_t *handle, config_t *buf);
uint8_t config_write(at24cxx_handle_t *handle, config_t *conf);
uint8_t config_deinit(at24cxx_handle_t *handle);

#endif /* INC_CONFIG_H_ */
