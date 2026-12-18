/*
 * bsp_baro.c - Barometre surucusu
 * Uygulama kodu sensore HAL ile degil, bu fonksiyonlarla ulasir.
 */
#include "bsp_baro.h"
#include "config.h"

#if SENSOR_SIM
#include "sim_veri.h"
#else
#include "i2c.h"
#define BMP280_ADRES      (0x76U << 1)
#define BMP280_REG_ID     0xD0U
#define BMP280_ID         0x58U
#endif

HAL_StatusTypeDef baro_init(void)
{
#if SENSOR_SIM
    return HAL_OK;
#else
    /* Sensor hatta var mi: kimlik registerini oku */
    uint8_t id = 0;
    HAL_StatusTypeDef s = HAL_I2C_Mem_Read(&hi2c1, BMP280_ADRES, BMP280_REG_ID,
                                           I2C_MEMADD_SIZE_8BIT, &id, 1, 10);
    if (s != HAL_OK) {
        return s;
    }
    return (id == BMP280_ID) ? HAL_OK : HAL_ERROR;
#endif
}

HAL_StatusTypeDef baro_oku(baro_veri_t *v)
{
#if SENSOR_SIM
    return sim_baro_oku(v);
#else
    /* TODO: BMP280 ham basinc/sicaklik registerlarini HAL_I2C_Mem_Read ile
     * okuyup datasheet'teki kalibrasyon formuluyle cevirmek. Kartta gercek
     * sensor olmadigi icin henuz yazilmadi; HAL_ERROR donunce FSM guvenli
     * davranir (bkz. freertos.c). */
    (void)v;
    return HAL_ERROR;
#endif
}
