/*
 * flight_fsm.c - Ucus durum makinesi
 *
 * RAMPA -> YUKSELME -> APOGEE -> INIS -> INDI
 * Paket 2'deki mantigin aynisi; dosyaya yazmak yerine pyro pinini surer.
 */
#include "flight_fsm.h"
#include "main.h"
#include <math.h>

#define KALKIS_IVME_ESIGI_G   3.0f    /* RAMPA -> YUKSELME            */
#define ARM_IRTIFA_M          30.0f   /* apogee kontrolu bu irtifadan sonra */
#define APOGEE_DUSUS_M        2.0f    /* max'tan en az bu kadar asagi  */
#define APOGEE_ARDISIK_N      5       /* ardisik ornek sayisi          */
#define YUKSELME_TIMEOUT_MS   10000U  /* kalkistan sonra zorla APOGEE  */
#define INDI_IRTIFA_M         5.0f
#define INDI_HAREKET_M        0.5f
#define INDI_ARDISIK_N        5
#define P0_HPA                1013.25f

/* static: FSM'in hafizasi bu dosyaya ozel, disaridan degistirilemez. */
static durum_t  durum;
static uint32_t kalkis_zamani_ms;
static float    max_irtifa;
static int      dusuk_sayac;
static int      armed;
static int      pyro_tetiklendi;
static float    onceki_irtifa;
static int      sabit_sayac;

float hesapla_irtifa(float basinc_hpa)
{
    return 44330.0f * (1.0f - powf(basinc_hpa / P0_HPA, 1.0f / 5.255f));
}

void fsm_baslat(void)
{
    durum = RAMPA;
    kalkis_zamani_ms = 0;
    max_irtifa = 0.0f;
    dusuk_sayac = 0;
    armed = 0;
    pyro_tetiklendi = 0;
    onceki_irtifa = 0.0f;
    sabit_sayac = 0;
}

durum_t fsm_durum(void)
{
    return durum;
}

const char *fsm_durum_adi(durum_t d)
{
    switch (d) {
    case RAMPA:    return "RAMPA";
    case YUKSELME: return "YUKSELME";
    case APOGEE:   return "APOGEE";
    case INIS:     return "INIS";
    case INDI:     return "INDI";
    default:       return "BILINMIYOR";
    }
}

/* Pyro sadece bir kez atesler. */
static void pyro_tetikle(void)
{
    if (pyro_tetiklendi) {
        return;
    }
    pyro_tetiklendi = 1;
    HAL_GPIO_WritePin(PYRO_D5_GPIO_Port, PYRO_D5_Pin, GPIO_PIN_SET);
}

static void durum_gec(durum_t yeni)
{
    durum = yeni;
    if (yeni == APOGEE) {
        pyro_tetikle();
    }
}

void fsm_adim(uint32_t zaman_ms, float irtifa, float ivme)
{
    switch (durum) {

    case RAMPA:
        if (ivme > KALKIS_IVME_ESIGI_G) {
            kalkis_zamani_ms = zaman_ms;
            max_irtifa = irtifa;
            dusuk_sayac = 0;
            durum_gec(YUKSELME);
        }
        break;

    case YUKSELME:
        if (!armed && irtifa > ARM_IRTIFA_M) {
            armed = 1;
        }
        if (zaman_ms - kalkis_zamani_ms >= YUKSELME_TIMEOUT_MS) {
            durum_gec(APOGEE);
            break;
        }
        if (irtifa > max_irtifa) {
            max_irtifa = irtifa;
            dusuk_sayac = 0;
        }
        if (armed) {
            if (irtifa < max_irtifa - APOGEE_DUSUS_M) {
                dusuk_sayac++;
            } else {
                dusuk_sayac = 0;
            }
            if (dusuk_sayac >= APOGEE_ARDISIK_N) {
                durum_gec(APOGEE);
            }
        }
        break;

    case APOGEE:
        pyro_tetikle();   /* zaten atesledi; bayrak ikinciyi engeller */
        onceki_irtifa = irtifa;
        sabit_sayac = 0;
        durum_gec(INIS);
        break;

    case INIS:
        if (irtifa < INDI_IRTIFA_M && fabsf(irtifa - onceki_irtifa) < INDI_HAREKET_M) {
            sabit_sayac++;
        } else {
            sabit_sayac = 0;
        }
        onceki_irtifa = irtifa;
        if (sabit_sayac >= INDI_ARDISIK_N) {
            durum_gec(INDI);
        }
        break;

    case INDI:
    default:
        break;
    }
}
