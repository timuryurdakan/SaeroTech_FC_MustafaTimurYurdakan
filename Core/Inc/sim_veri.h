/*
 * sim_veri.h - Sensor yokken kullanilan sahte ucus verisi (SIL)
 */
#ifndef SIM_VERI_H
#define SIM_VERI_H

#include "stm32f1xx_hal.h"
#include "bsp_baro.h"

/* Her cagrida ucus verisinin bir sonraki ornegini (10 Hz) dondurur.
 * Veri bitince son ornekte (yerde) kalir. */
HAL_StatusTypeDef sim_baro_oku(baro_veri_t *v);

/* sim_baro_oku'nun son dondurdugu ornege ait ivme (g). */
HAL_StatusTypeDef sim_imu_oku(float *ivme_g);

#endif
