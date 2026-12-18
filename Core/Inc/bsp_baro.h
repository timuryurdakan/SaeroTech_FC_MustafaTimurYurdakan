/*
 * bsp_baro.h - Barometre (BMP280, I2C1 0x76) surucu arayuzu
 */
#ifndef BSP_BARO_H
#define BSP_BARO_H

#include "stm32f1xx_hal.h"

typedef struct {
    float basinc_hpa;
    float sicaklik_c;
} baro_veri_t;

HAL_StatusTypeDef baro_init(void);
HAL_StatusTypeDef baro_oku(baro_veri_t *v);

#endif
