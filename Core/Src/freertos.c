/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "queue.h"
#include "bsp_baro.h"
#include "bsp_imu.h"
#include "flight_fsm.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* Sensor gorevinden telemetri gorevine giden tek olcum */
typedef struct {
    uint32_t zaman_ms;
    float    irtifa_m;
    float    ivme_g;
    durum_t  durum;
    uint8_t  hata;      /* 1: son sensor okumasi basarisiz */
} telemetri_t;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SENSOR_PERIYOT_MS     100U   /* 10 Hz */
#define TELEMETRI_PERIYOT_MS  1000U  /* 1 Hz  */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
/* Iki gorev arasindaki tek iletisim yolu bu kuyruk. Boyu 1: sensor
 * gorevi xQueueOverwrite ile hep en guncel olcumu yazar, telemetri gorevi
 * xQueuePeek ile okur. Ayni degiskene iki gorev aynanda dokunmaz. */
static QueueHandle_t telemetriKuyrugu;

/* Debug icin: kart USART2'ye bagli degilken de son telemetri satiri
 * ve sayaclar debugger (SWD) ile bellekten okunabilsin. */
volatile char     son_telemetri[64];
volatile uint32_t sensor_tur_sayisi;
volatile uint32_t telemetri_tur_sayisi;
volatile uint32_t sensor_hata_sayisi;
volatile uint32_t bos_heap_bayt;

/* USER CODE END Variables */
/* Definitions for sensorTask */
osThreadId_t sensorTaskHandle;
const osThreadAttr_t sensorTask_attributes = {
  .name = "sensorTask",
  .stack_size = 192 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for telemetriTask */
osThreadId_t telemetriTaskHandle;
const osThreadAttr_t telemetriTask_attributes = {
  .name = "telemetriTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartSensorTask(void *argument);
void StartTelemetriTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  telemetriKuyrugu = xQueueCreate(1, sizeof(telemetri_t));
  if (telemetriKuyrugu == NULL) {
    Error_Handler();
  }
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of sensorTask */
  sensorTaskHandle = osThreadNew(StartSensorTask, NULL, &sensorTask_attributes);

  /* creation of telemetriTask */
  telemetriTaskHandle = osThreadNew(StartTelemetriTask, NULL, &telemetriTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartSensorTask */
/**
  * @brief  Function implementing the sensorTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartSensorTask */
void StartSensorTask(void *argument)
{
  /* USER CODE BEGIN StartSensorTask */
  /* Oncelik: osPriorityHigh. Sensor okuma ve FSM zaman kritik: apogee
   * gec algilanirsa parasut gec acilir. Telemetri gorevi calisirken
   * bu gorevin zamani gelirse zamanlayici telemetriyi keser ve hemen
   * bunu calistirir, boylece 10 Hz periyodu kaymaz. */
  telemetri_t paket;
  baro_veri_t baro;
  float ivme = 0.0f;
  TickType_t son_uyanma = xTaskGetTickCount();

  (void)baro_init();
  fsm_baslat();

  for(;;)
  {
    /* vTaskDelayUntil: bir onceki uyanmadan tam 100 ms sonra uyan.
     * osDelay(100) kullansaydik islem suresi her tura eklenir, periyot
     * 100 ms + islem suresi olurdu. */
    vTaskDelayUntil(&son_uyanma, pdMS_TO_TICKS(SENSOR_PERIYOT_MS));

    paket.zaman_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    paket.hata = 0;

    if (baro_oku(&baro) == HAL_OK && imu_ivme_oku(&ivme) == HAL_OK) {
      paket.irtifa_m = hesapla_irtifa(baro.basinc_hpa);
      paket.ivme_g = ivme;
      fsm_adim(paket.zaman_ms, paket.irtifa_m, paket.ivme_g);
    } else {
      /* Fail-safe: bozuk veriyle FSM'i ilerletme, durumu koru. */
      paket.hata = 1;
      paket.irtifa_m = 0.0f;
      paket.ivme_g = 0.0f;
      sensor_hata_sayisi++;
    }
    paket.durum = fsm_durum();

    xQueueOverwrite(telemetriKuyrugu, &paket);
    sensor_tur_sayisi++;
  }
  /* USER CODE END StartSensorTask */
}

/* USER CODE BEGIN Header_StartTelemetriTask */
/**
* @brief Function implementing the telemetriTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTelemetriTask */
void StartTelemetriTask(void *argument)
{
  /* USER CODE BEGIN StartTelemetriTask */
  /* Oncelik: osPriorityNormal. Telemetri bir saniye gecikse ucus
   * etkilenmez; bu yuzden sensor gorevinden dusuk tutuldu. printf ve
   * UART gonderimi yavas oldugu icin yuksek oncelikte olsaydi sensor
   * gorevini geciktirebilirdi. */
  telemetri_t paket;
  char satir[64];
  TickType_t son_uyanma = xTaskGetTickCount();

  for(;;)
  {
    vTaskDelayUntil(&son_uyanma, pdMS_TO_TICKS(TELEMETRI_PERIYOT_MS));

    /* Kuyruktaki en guncel olcumu al (silmeden bak). */
    if (xQueuePeek(telemetriKuyrugu, &paket, 0) != pdPASS) {
      continue;   /* henuz olcum yok */
    }

    /* Float printf flash'i asmasin diye irtifa 0.1 m hassasiyetle
     * tamsayi olarak yazdiriliyor. */
    int32_t dm = (int32_t)(paket.irtifa_m * 10.0f + (paket.irtifa_m >= 0.0f ? 0.5f : -0.5f));
    int32_t mutlak = (dm < 0) ? -dm : dm;
    snprintf(satir, sizeof(satir), "Telemetri: irtifa=%s%ld.%ld, durum=%s%s\r\n",
             (dm < 0) ? "-" : "", (long)(mutlak / 10), (long)(mutlak % 10),
             fsm_durum_adi(paket.durum), paket.hata ? " (SENSOR HATASI)" : "");

    printf("%s", satir);
    for (size_t i = 0; i < sizeof(satir); i++) {
      son_telemetri[i] = satir[i];
    }
    HAL_GPIO_TogglePin(LED_STATUS_GPIO_Port, LED_STATUS_Pin);
    bos_heap_bayt = (uint32_t)xPortGetFreeHeapSize();
    telemetri_tur_sayisi++;
  }
  /* USER CODE END StartTelemetriTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

