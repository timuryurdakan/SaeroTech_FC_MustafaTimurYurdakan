/*
 * bsp_imu.h - IMU (MPU6050, I2C1 0x68) surucu arayuzu
 */
#ifndef BSP_IMU_H
#define BSP_IMU_H

#include "stm32f1xx_hal.h"

/* Dikey eksendeki ivme, g cinsinden */
HAL_StatusTypeDef imu_ivme_oku(float *ivme_g);

#endif
