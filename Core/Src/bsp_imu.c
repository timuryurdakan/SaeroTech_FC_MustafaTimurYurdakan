/*
 * bsp_imu.c - IMU surucusu
 */
#include "bsp_imu.h"
#include "config.h"

#if SENSOR_SIM
#include "sim_veri.h"
#endif

HAL_StatusTypeDef imu_ivme_oku(float *ivme_g)
{
#if SENSOR_SIM
    return sim_imu_oku(ivme_g);
#else
    /* TODO: MPU6050 ACCEL_ZOUT registerini (0x3F) I2C ile oku, g'ye cevir. */
    (void)ivme_g;
    return HAL_ERROR;
#endif
}
