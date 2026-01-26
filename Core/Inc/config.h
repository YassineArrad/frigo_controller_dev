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

#define CONFIG_BASE_ADDR 0x00
#define CONFIG_SIGNATURE '#'

#define CONFIG_DEF_MIN_TEMP 20
#define CONFIG_DEF_MAX_TEMP 80

#define CONFIG_DEF_SEN1_HYH 80
#define CONFIG_DEF_SEN1_HYL 20
#define CONFIG_DEF_SEN1_OFS 0

#define CONFIG_DEF_SEN2_HYH 80
#define CONFIG_DEF_SEN2_HYL 20
#define CONFIG_DEF_SEN2_OFS 0

#define CONFIG_DEF_SEN3_HYH 80
#define CONFIG_DEF_SEN3_HYL 20
#define CONFIG_DEF_SEN3_OFS 0

#define CONFIG_DEF_SEN4_HYH 80
#define CONFIG_DEF_SEN4_HYL 20
#define CONFIG_DEF_SEN4_OFS 0


// TODO: fill out
typedef struct {
    uint8_t signature;
    uint16_t min_temp;
    uint16_t max_temp;
    uint16_t sensor1_hyh;
    uint16_t sensor1_hyl;
    uint16_t sensor1_ofs;
    uint16_t sensor2_hyh;
    uint16_t sensor2_hyl;
	uint16_t sensor2_ofs;
	uint16_t sensor3_hyh;
	uint16_t sensor3_hyl;
	uint16_t sensor3_ofs;
	uint16_t sensor4_hyh;
	uint16_t sensor4_hyl;
	uint16_t sensor4_ofs;

} config_t;

uint8_t config_init(at24cxx_handle_t *handle, at24cxx_t type, at24cxx_address_t address);
uint8_t config_read(at24cxx_handle_t *handle, config_t *buf);
uint8_t config_write(at24cxx_handle_t *handle, config_t *conf);
uint8_t config_deinit(at24cxx_handle_t *handle);

#endif /* INC_CONFIG_H_ */
