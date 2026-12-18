# SaeroTech_FC_MustafaTimurYurdakan

SaeroTech Yazılım eğitimi, **Paket 3 (Ders 6): FreeRTOS ve Git/GitHub** ödevi.
Kart üzerinde FreeRTOS ile çalışan iki görevli küçük bir uçuş bilgisayarı:

| Görev | Periyot | Öncelik | Ne yapar |
|---|---|---|---|
| `sensorTask` | 10 Hz (`vTaskDelayUntil`, 100 ms) | `osPriorityHigh` | Barometre ve IMU'yu okur, irtifayı hesaplar, uçuş FSM'ini (Paket 2) bir adım ilerletir, sonucu kuyruğa yazar |
| `telemetriTask` | 1 Hz (`vTaskDelayUntil`, 1000 ms) | `osPriorityNormal` | Kuyruktaki en güncel ölçümü alıp USART2'den `Telemetri: irtifa=..., durum=...` yazar, durum LED'ini yakıp söndürür |

İki görev yalnızca **kuyruk** (`telemetriKuyrugu`, boyu 1, `xQueueOverwrite` / `xQueuePeek`) üzerinden haberleşir.
Sensör görevinin önceliği yüksektir, çünkü apogee'nin geç algılanması paraşütün geç açılması demektir; telemetri bir saniye gecikirse uçuş etkilenmez.

## Seçilen yol

Ödevdeki (A) seçeneği: STM32CubeIDE ile gerçek kart.

Kulübün verdiği kart PDF'teki STM32F401 değil, **STM32F103C6T6** (Blue Pill: Cortex-M3, 32 KB flash, 10 KB RAM).
Eğitmen bu kartın kullanılabileceğini onayladı. Bu yüzden şablondan şu farklar var:

| PDF (F401) | Bu proje (F103C6) | Neden |
|---|---|---|
| HSI → PLL → 84 MHz | HSI → PLL → **64 MHz** | F103'te HSI/2 × 16 en fazla 64 MHz |
| SD kart SPI2 (PB13/14/15) | **SPI1 (PA5/PA6/PA7)** | F103C6'da SPI2 yok |
| HAL zaman tabanı TIM4 | **TIM3** | F103C6'da TIM4 yok |

## Pin haritası

| Birim | Pinler | Bağlıymış gibi sensör | Ayar |
|---|---|---|---|
| USART1 | PA9 (TX), PA10 (RX) | GNSS (NMEA) | 9600 baud, 8N1, RX kesmesi açık |
| I2C1 | PB6 (SCL), PB7 (SDA) | BMP280 (0x76), MPU6050 (0x68) | Fast Mode 400 kHz |
| SPI1 | PA5 (SCK), PA6 (MISO), PA7 (MOSI) | SD kart | Full-Duplex Master, 250 kbit/s (≤ 400 kHz) |
| GPIO çıkış | PB12 | SD kart CS (`SD_CS`) | Push-Pull, başlangıç HIGH |
| USART2 | PA2 (TX), PA3 (RX) | Telemetri / `printf` | 115200 baud |
| ADC1 IN0 | PA0 | Batarya gerilimi | 12 bit, tek kanal |
| GPIO çıkış | PB0 | Pyro kanalı D5 (`PYRO_D5`) | Push-Pull, **başlangıç LOW** (fail-safe) |
| GPIO giriş (EXTI) | PA1 | ARM anahtarı (`ARM_IN`) | Pull-Down, EXTI1 yükselen kenar |
| GPIO çıkış | PC13 | Durum LED'i (`LED_STATUS`) | Push-Pull |
| SWD | PA13, PA14 | ST-Link | Serial Wire |

## Sensör / sim katmanı

`Core/Inc/config.h`:

```c
#define SENSOR_SIM 1   // 1: sim veri, 0: gerçek sensör
```

Uygulama sensöre HAL ile değil `bsp_baro.c` / `bsp_imu.c` fonksiyonlarıyla ulaşır.
`SENSOR_SIM 1` iken veri `sim_veri.c`'den gelir: Paket 2'deki 147 örneklik uçuş profili (tepe ~136 m, bilerek eklenmiş gürültüyle).
`SENSOR_SIM 0` ile proje başka hiçbir satır değişmeden derlenir. Gerçek BMP280/MPU6050 okuma kodu henüz yazılmadı, bu durumda `HAL_ERROR` döner ve sensör görevi FSM'i ilerletmeden güvenli davranır.

## Derleme ve yükleme

1. STM32CubeIDE 1.18.1'de **File → Import → Existing Projects into Workspace** ile bu klasörü açın.
2. **Project → Build Project** (Debug yapılandırması `-Os` ile derlenir; `-O0` ile 32 KB flash'a sığmıyor).
3. ST-Link'i bağlayıp **Run** ile yükleyin.
4. USART2'yi (PA2) bir USB-TTL dönüştürücüyle bilgisayara bağlayıp 115200 baud seri terminalden okuyun.

Komut satırından yükleme:

```bash
STM32_Programmer_CLI -c port=SWD mode=UR -w Debug/SaeroTech_FC_MustafaTimurYurdakan.elf -v -rst
```

## Kartta görülen sonuç

USART2 dönüştürücüsü olmadan da kontrol edebilmek için son telemetri satırı ve sayaçlar RAM'de tutuluyor ve SWD ile okunabiliyor (`son_telemetri`, `sensor_tur_sayisi`, `telemetri_tur_sayisi`).
Kartta ölçülen değerler:

- 17. saniye civarında `sensor_tur_sayisi = 367`, `telemetri_tur_sayisi = 36`. Oran yaklaşık 10:1, yani 10 Hz ve 1 Hz periyotları tutuyor.
- Son satır: `Telemetri: irtifa=-0.2, durum=INDI`. FSM uçuşu RAMPA → YUKSELME → APOGEE → INIS → INDI olarak tamamladı.
- PB0 (`PYRO_D5`) apogee'den sonra HIGH'a geçti, `sensor_hata_sayisi = 0`, boş FreeRTOS heap'i 1448 bayt.

## Bellek

| | Kullanılan | Toplam |
|---|---|---|
| Flash | ~26 KB | 32 KB |
| RAM (FreeRTOS heap 3.5 KB dahil) | ~9.5 KB | 10 KB |

## Klasörler

- `Core/Src/freertos.c`: görevler ve kuyruk
- `Core/Src/flight_fsm.c`: uçuş durum makinesi ve irtifa hesabı
- `Core/Src/bsp_baro.c`, `bsp_imu.c`: sensör sürücü katmanı
- `Core/Src/sim_veri.c`: sahte uçuş verisi
- `Core/Src/main.c`: `_write` ile `printf` → USART2 yönlendirmesi
- `SaeroTech_FC_MustafaTimurYurdakan.ioc`: CubeMX yapılandırması
