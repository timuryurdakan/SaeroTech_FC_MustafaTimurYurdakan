/*
 * flight_fsm.h - Ucus durum makinesi (Paket 2'den karta tasindi)
 */
#ifndef FLIGHT_FSM_H
#define FLIGHT_FSM_H

#include <stdint.h>

typedef enum {
    RAMPA = 0,
    YUKSELME,
    APOGEE,
    INIS,
    INDI
} durum_t;

/* FSM'i baslangic durumuna (RAMPA) getirir. */
void fsm_baslat(void);

/* Her yeni olcumde (10 Hz) bir kez cagrilir. */
void fsm_adim(uint32_t zaman_ms, float irtifa_m, float ivme_g);

durum_t fsm_durum(void);
const char *fsm_durum_adi(durum_t d);

/* Basinctan irtifa (standart atmosfer). */
float hesapla_irtifa(float basinc_hpa);

#endif
