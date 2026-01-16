/*
 * wq25xx_config.h
 *
 *  Created on: Jan 16, 2026
 *      Author: Yassin
 */

#ifndef NXT_DRIVERS_WQ25XX_INC_WQ25XX_CONFIG_H_
#define NXT_DRIVERS_WQ25XX_INC_WQ25XX_CONFIG_H_

#ifdef __cplusplus
 extern "C" {
#endif

#define SPIF_DEBUG_DISABLE                    0
#define SPIF_DEBUG_MIN                        1
#define SPIF_DEBUG_FULL                       2

#define SPIF_PLATFORM_HAL                     0
#define SPIF_PLATFORM_HAL_DMA                 1

#define SPIF_RTOS_DISABLE                     0
#define SPIF_RTOS_CMSIS_V1                    1
#define SPIF_RTOS_CMSIS_V2                    2
#define SPIF_RTOS_THREADX                     3

/*---------- SPIF_DEBUG  -----------*/
#define SPIF_DEBUG      SPIF_DEBUG_DISABLE

/*---------- SPIF_PLATFORM  -----------*/
#define SPIF_PLATFORM      SPIF_PLATFORM_HAL

/*---------- SPIF_RTOS  -----------*/
#define SPIF_RTOS      SPIF_RTOS_DISABLE

#ifdef __cplusplus
}
#endif

#endif /* NXT_DRIVERS_WQ25XX_INC_WQ25XX_CONFIG_H_ */
