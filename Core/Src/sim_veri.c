/*
 * sim_veri.c - Sahte ucus verisi
 *
 * Paket 2'deki ucus profili: 10 Hz, 147 ornek (~14.7 s).
 *   0-9 rampa, 10-17 motor (~7 g), tepe ~136 m (ornek 64), sonra inis.
 *   Ornek 32 ve 48-49'da bilerek eklenmis anlik yanlis dusus var.
 * Barometre gibi davranmasi icin irtifa, standart atmosfer formulunun
 * tersiyle basinca cevrilerek verilir.
 */
#include "sim_veri.h"
#include <math.h>

static const float irtifa_m[] = {
      -0.1f,    0.1f,    0.0f,   -0.3f,   -0.3f,   -0.3f,   -0.0f,   -0.2f,    0.1f,    0.0f,  /* 0-9 */
       0.9f,    2.0f,    3.4f,    5.9f,    8.8f,   12.7f,   16.8f,   21.3f,   26.4f,   30.8f,  /* 10-19 */
      35.4f,   40.0f,   44.0f,   48.4f,   52.6f,   56.8f,   60.3f,   64.0f,   67.6f,   71.7f,  /* 20-29 */
      75.3f,   78.6f,   69.9f,   85.3f,   88.2f,   91.0f,   94.2f,   97.2f,   99.7f,  102.1f,  /* 30-39 */
     104.7f,  107.1f,  109.5f,  111.9f,  113.9f,  116.2f,  118.3f,  119.9f,  114.7f,  116.7f,  /* 40-49 */
     124.8f,  126.3f,  127.9f,  128.8f,  130.2f,  131.6f,  132.3f,  133.3f,  134.2f,  134.8f,  /* 50-59 */
     135.1f,  135.4f,  135.8f,  136.2f,  136.4f,  136.3f,  136.4f,  136.2f,  136.4f,  135.9f,  /* 60-69 */
     135.5f,  135.3f,  134.5f,  133.6f,  132.9f,  132.3f,  130.9f,  130.1f,  128.9f,  127.6f,  /* 70-79 */
     126.4f,  124.6f,  123.0f,  121.5f,  119.6f,  118.0f,  116.1f,  114.0f,  111.5f,  109.3f,  /* 80-89 */
     106.7f,  104.4f,  102.3f,   99.7f,   97.2f,   94.2f,   91.6f,   89.3f,   86.9f,   84.2f,  /* 90-99 */
      81.3f,   79.2f,   76.6f,   73.7f,   71.2f,   69.1f,   66.2f,   63.8f,   60.9f,   58.8f,  /* 100-109 */
      55.8f,   53.7f,   50.8f,   48.1f,   46.0f,   43.2f,   40.6f,   38.3f,   35.4f,   32.8f,  /* 110-119 */
      30.3f,   27.6f,   25.2f,   22.8f,   20.1f,   17.6f,   15.1f,   12.5f,    9.6f,    7.2f,  /* 120-129 */
       5.0f,    2.2f,    0.0f,   -0.2f,   -0.2f,    0.2f,    0.0f,    0.2f,    0.1f,    0.0f,  /* 130-139 */
      -0.0f,   -0.0f,    0.1f,    0.3f,    0.0f,    0.2f,   -0.2f,  /* 140-146 */
};
static const float ivme_g_tablo[] = {
     0.97f,  0.96f,  0.99f,  1.00f,  0.99f,  0.96f,  1.03f,  0.97f,  1.04f,  0.99f,  /* 0-9 */
     7.07f,  7.10f,  7.08f,  7.15f,  7.12f,  7.10f,  7.07f,  7.09f, -0.01f,  0.01f,  /* 10-19 */
    -0.02f,  0.02f,  0.01f,  0.04f, -0.02f, -0.04f,  0.03f, -0.00f,  0.02f,  0.01f,  /* 20-29 */
    -0.02f,  0.01f, -0.00f,  0.04f,  0.02f,  0.02f,  0.05f, -0.02f,  0.02f, -0.00f,  /* 30-39 */
    -0.04f,  0.03f, -0.03f,  0.04f, -0.01f,  0.04f,  0.04f, -0.01f,  0.04f, -0.03f,  /* 40-49 */
    -0.03f, -0.00f, -0.02f, -0.01f,  0.01f,  0.02f,  0.01f, -0.04f,  0.03f,  0.03f,  /* 50-59 */
    -0.01f,  0.01f, -0.04f, -0.03f, -0.04f, -0.03f, -0.01f,  0.04f, -0.04f, -0.02f,  /* 60-69 */
    -0.04f,  0.05f, -0.00f, -0.04f, -0.02f, -0.03f,  0.05f, -0.04f, -0.05f,  0.05f,  /* 70-79 */
     0.02f, -0.01f,  0.03f,  0.03f, -0.03f,  0.05f,  0.03f,  0.02f,  0.00f, -0.05f,  /* 80-89 */
    -0.02f,  0.02f,  0.99f,  1.05f,  0.99f,  0.97f,  0.97f,  1.04f,  1.00f,  1.03f,  /* 90-99 */
     1.02f,  1.03f,  1.00f,  1.03f,  1.03f,  0.99f,  1.04f,  0.97f,  0.97f,  1.03f,  /* 100-109 */
     1.03f,  1.02f,  1.00f,  0.95f,  1.01f,  1.04f,  1.04f,  0.97f,  0.98f,  1.01f,  /* 110-119 */
     0.99f,  1.04f,  1.00f,  1.04f,  1.04f,  1.00f,  0.95f,  0.97f,  1.03f,  1.00f,  /* 120-129 */
     1.01f,  1.00f,  1.03f,  1.01f,  0.98f,  1.00f,  1.03f,  0.99f,  1.00f,  1.02f,  /* 130-139 */
     1.00f,  1.04f,  1.04f,  0.98f,  1.04f,  0.96f,  0.99f,  /* 140-146 */
};

#define SIM_ORNEK_SAYISI (sizeof(irtifa_m) / sizeof(irtifa_m[0]))
#define SIM_P0_HPA       1013.25f

static uint32_t sim_indeks = 0;      /* bir sonraki ornek */
static uint32_t son_indeks = 0;      /* en son verilen ornek */

HAL_StatusTypeDef sim_baro_oku(baro_veri_t *v)
{
    if (v == NULL) {
        return HAL_ERROR;
    }
    son_indeks = sim_indeks;
    if (sim_indeks < SIM_ORNEK_SAYISI - 1U) {
        sim_indeks++;
    }
    /* irtifadan basinc: P = P0 * (1 - h/44330)^5.255 */
    v->basinc_hpa = SIM_P0_HPA * powf(1.0f - irtifa_m[son_indeks] / 44330.0f, 5.255f);
    v->sicaklik_c = 20.0f;
    return HAL_OK;
}

HAL_StatusTypeDef sim_imu_oku(float *ivme_g)
{
    if (ivme_g == NULL) {
        return HAL_ERROR;
    }
    *ivme_g = ivme_g_tablo[son_indeks];
    return HAL_OK;
}
