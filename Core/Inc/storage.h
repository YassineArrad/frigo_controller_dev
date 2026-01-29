/*
 * storage.h
 *
 *  Created on: Jan 26, 2026
 *      Author: Yassin
 */

#ifndef INC_STORAGE_H_
#define INC_STORAGE_H_

#include "wq25xx.h"

typedef struct {
	SPIF_HandleTypeDef *hspif;
	SPI_HandleTypeDef *hspi;
	GPIO_TypeDef *cs_port;
	uint16_t cs_pin;
} storage_t;

uint8_t storage_init(storage_t *handle);
uint8_t storage_save(storage_t *handle, void *record);
uint8_t storage_reset();

#endif /* INC_STORAGE_H_ */
