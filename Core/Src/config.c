/*
 * config.c
 *
 *  Created on: Jan 26, 2026
 *      Author: Yassin
 */

#include <config.h>

uint8_t config_init(at24cxx_handle_t *handle, at24cxx_t type, at24cxx_address_t address) {
    DRIVER_AT24CXX_LINK_INIT(handle, at24cxx_handle_t);
	DRIVER_AT24CXX_LINK_IIC_INIT(handle, at24cxx_interface_iic_init);
	DRIVER_AT24CXX_LINK_IIC_DEINIT(handle, at24cxx_interface_iic_deinit);
	DRIVER_AT24CXX_LINK_IIC_READ(handle, at24cxx_interface_iic_read);
	DRIVER_AT24CXX_LINK_IIC_WRITE(handle, at24cxx_interface_iic_write);
	DRIVER_AT24CXX_LINK_IIC_READ_ADDRESS16(handle, at24cxx_interface_iic_read_address16);
	DRIVER_AT24CXX_LINK_IIC_WRITE_ADDRESS16(handle, at24cxx_interface_iic_write_address16);
	DRIVER_AT24CXX_LINK_DELAY_MS(handle, at24cxx_interface_delay_ms);
	DRIVER_AT24CXX_LINK_DEBUG_PRINT(handle, at24cxx_interface_debug_print);

    uint8_t res = 0;

    /* set chip type */
	res = at24cxx_set_type(handle, type);
	if (res != 0)
	{
		at24cxx_interface_debug_print("at24cxx: set type failed.\n");

		return 1;
	}

	/* set addr pin */
	res = at24cxx_set_addr_pin(handle, address);
	if (res != 0)
	{
		at24cxx_interface_debug_print("at24cxx: set address pin failed.\n");

		return 1;
	}

	/* at24cxx init */
	res = at24cxx_init(handle);
	if (res != 0)
	{
		at24cxx_interface_debug_print("at24cxx: init failed.\n");

		return 1;
	}

	return 0;
}

uint8_t config_read(at24cxx_handle_t *handle, config_t *buf) {
    return at24cxx_read(handle, CONFIG_BASE_ADDR, (uint8_t*)buf, sizeof(config_t));
}

uint8_t config_write(at24cxx_handle_t *handle, config_t *conf) {
    return at24cxx_write(handle, CONFIG_BASE_ADDR, (uint8_t*)conf, sizeof(config_t));
}

uint8_t config_deinit(at24cxx_handle_t *handle) {
	return at24cxx_deinit(handle);
}
