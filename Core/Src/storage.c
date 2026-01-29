/*
 * storage.c
 *
 *  Created on: Jan 26, 2026
 *      Author: Yassin
 */

#include <storage.h>

uint8_t storage_init(storage_t *handle) {
	return SPIF_Init(handle->hspif, handle->hspi, handle->cs_port, handle->cs_pin);
}

uint8_t storage_save(storage_t *handle, void *record) {
	return 0;
}

uint8_t storage_reset() {
	return 0;
}

