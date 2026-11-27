# STM32 Duman ve Sıcaklık Alarm Sistemi

STM32F401RE (NUCLEO-F401RE) üzerinde, analog duman ve sıcaklık sensörlerini ADC ile okuyup sistemin **NORMAL / ALARM / FAULT** durumunu belirleyen, STM32 HAL ile yazılmış gömülü C yazılımı.

Donanım olmadan da çalışır: `SIMULATE_SENSORS=1` modunda sensör verileri yazılımda üretilir. Karar mantığı donanımdan bağımsız yazıldığı için **PC üzerinde birim testleri** ve **senaryo simülasyonu** da çalıştırılabilir.

---

## 1. Gereksinim Karşılama Tablosu

| Gereksinim | Nerede / Nasıl |
|---|---|
| Analog verilerin ADC ile okunması | `sensor_adc.c`: ADC1, PA0 (duman) ve PA1 (sıcaklık), 12 bit, kanal başına 8 örnek ortalaması |
| Timer ile her 1 sn güncelleme | `MX_TIM2_Init()`: 84 MHz / 8400 / 10000 = **1 Hz** kesme |
| Eşik değerlerine göre değerlendirme | `alarm_logic.c`, eşikler `app_config.h` içinde |
| Normal / Alarm / Hata durumları | `SystemState_t` durum makinesi |
| 3 ardışık ölçümde alarm (yanlış alarm önleme) | Kanal başına `over_cnt`; araya tek bir normal ölçüm girerse sayaç sıfırlanır |
| Alarmda LED ve buzzer (GPIO) | PA5 LED, PB0 buzzer → `update_outputs()` |
| Bağlantı kopukluğu / geçersiz veride hata | `sensor_conv.c`: OPEN, SHORT, RANGE, READ_ERR tespiti; 2 ardışık geçersiz ölçümde FAULT |
| UART ile değer ve durum gönderimi | USART2 115200 8N1 (ST-LINK sanal COM portu), her saniye 1 satır |
| Buton ile alarm reset, koşul sürerse alarmda kal | PC13 EXTI + debounce → `Alarm_RequestReset()`; koşul sürüyorsa `REJECTED` |

---

## 2. Donanım ve Pin Atamaları

| Pin | Görev | Ayar |
|---|---|---|
| PA0 | Duman sensörü (MQ-2 AO, gerilim bölücü ile 0–3.3 V) | ADC1_IN0, analog |
| PA1 | Sıcaklık sensörü (LM35, 10 mV/°C) | ADC1_IN1, analog |
| PA5 | Alarm LED'i (kart üstü LD2) | GPIO çıkış, push-pull |
| PB0 | Aktif buzzer (NPN transistör üzerinden) | GPIO çıkış, push-pull |
| PC13 | Reset butonu (kart üstü B1, aktif düşük) | EXTI düşen kenar |
| PA2 / PA3 | UART TX / RX | USART2, AF7 |

> **Hat kopukluğu tespiti için:** her iki analog hatta toprağa **100 kΩ pull-down** direnci önerilir. Sensör koparsa giriş 0 V'a çekilir ve yazılım bunu `OPEN` olarak algılar.

---

## 3. Çevre Birimi Konfigürasyonu

| Birim | Ayar |
|---|---|
| **Saat** | HSI 16 MHz → PLL (M=16, N=336, P=4) → SYSCLK **84 MHz**; APB1 42 MHz, APB2 84 MHz |
| **ADC1** | 12 bit, tek dönüşüm, yazılım tetikleme, sağa hizalı, ADC saati PCLK2/4 = 21 MHz, örnekleme süresi 480 çevrim |
| **TIM2** | PSC = 8399, ARR = 9999, yukarı sayım, güncelleme kesmesi (NVIC öncelik 1) |
| **USART2** | 115200 baud, 8 bit, parite yok, 1 stop bit |
| **EXTI15_10** | PC13 düşen kenar, NVIC öncelik 2, yazılımda 50 ms debounce |

Tüm konfigürasyonlar `main.c` içindeki `MX_*_Init()` fonksiyonlarında ve `stm32f4xx_hal_msp.c` dosyasında bulunur. STM32CubeMX ile aynı ayarlar girilerek `.ioc` dosyası üretilebilir.

---

## 4. Eşik Değerleri

| Parametre | Değer | Açıklama |
|---|---|---|
| Duman eşiği | **%40.0** (ADC tam ölçeğe göre) | ≥ eşik → aşım |
| Duman histerezisi | %5.0 | Reset için değer **%35.0** altına inmeli |
| Sıcaklık eşiği | **57.0 °C** | Sabit ısı dedektörlerinin tipik tetik bölgesi |
| Sıcaklık histerezisi | 2.0 °C | Reset için değer **55.0 °C** altına inmeli |
| Geçerli sıcaklık üst sınırı | 125 °C | Üstü fiziksel olarak geçersiz (`RANGE`) |
| Hat kopuk | raw ≤ 20 | `OPEN` |
| Kısa devre | raw ≥ 4075 | `SHORT` |
| Alarm onayı | 3 ardışık ölçüm | |
| Hata onayı / hatadan çıkış | 2 / 2 ardışık ölçüm | |

Tüm değerler `Core/Inc/app_config.h` dosyasında tek yerde toplanmıştır.

---

## 5. Çalışma Mantığı

### 5.1 Genel akış

```
TIM2 kesmesi (1 Hz) ──► sample_flag = 1
Buton EXTI kesmesi  ──► button_flag = 1   (50 ms debounce)

Ana döngü:
  sample_flag varsa:
     1. ADC'den iki kanalı oku (8 örnek ortalaması)
     2. Ham değeri fiziksel değere çevir + hat kontrolü
     3. Alarm_Update()  → durum makinesi
     4. LED / buzzer güncelle
     5. UART'a durum satırı gönder
  button_flag varsa:
     Alarm_RequestReset() → ACCEPTED / REJECTED / NOT_NEEDED
```

Kesme rutinlerinde yalnızca bayrak kaldırılır; ADC okuma ve UART gönderimi gibi uzun süren işler ana döngüde yapılır. Böylece kesme gecikmesi kısa kalır.

### 5.2 Durum makinesi

```mermaid
stateDiagram-v2
    [*] --> NORMAL
    NORMAL --> ALARM : Bir sensörde 3 ardışık eşik aşımı
    NORMAL --> FAULT : Bir sensörde 2 ardışık geçersiz veri
    FAULT --> NORMAL : 2 ardışık geçerli veri
    FAULT --> ALARM : Sağlam sensörde 3 ardışık aşım
    ALARM --> ALARM : Buton + koşul sürüyor (REJECTED)
    ALARM --> NORMAL : Buton + koşul bitti (ACCEPTED)
    ALARM --> FAULT : Buton + koşul bitti, ama sensör arızası sürüyor
```

**Öncelik: ALARM > FAULT > NORMAL.** Sensörlerden biri arızalıyken diğeri gerçek bir yangın görürse alarm bastırılmaz. Arıza bilgisi kaybolmaz; `fault=` alanında raporlanmaya devam eder.

### 5.3 Yanlış alarm önleme
Her kanal için bir ardışık aşım sayacı tutulur. Eşik aşılırsa sayaç artar, **tek bir normal ölçüm sayacı sıfırlar**. Sayaç 3'e ulaşınca alarm oluşur. Böylece anlık gürültü veya kısa süreli sıçramalar alarm üretmez (simülasyonda t=6–7 sn).

### 5.4 Alarm kilidi ve reset
Alarm oluşunca **kilitlenir (latch)**. Koşul ortadan kalksa bile operatör butona basana kadar ALARM'da kalır. Butona basıldığında:
- Herhangi bir sensörde alarm koşulu sürüyorsa (histerezis bandı dahil) → **REJECTED**, sistem ALARM'da kalır.
- Koşullar normale döndüyse → **ACCEPTED**, sayaçlar sıfırlanır ve sistem NORMAL'e (veya arıza varsa FAULT'a) geçer.

Histerezis sayesinde eşiğin hemen altındaki bir değerde reset yapılıp alarmın tekrar tekrar açılıp kapanması önlenir.

### 5.5 Hata tespiti
| Durum | Koşul | Muhtemel sebep |
|---|---|---|
| `OPEN` | raw ≤ 20 | Kablo koptu, pull-down girişi 0 V'a çekti |
| `SHORT` | raw ≥ 4075 | Sinyal hattı VCC'ye kısa devre |
| `RANGE` | Sıcaklık > 125 °C | Sensör arızası / fiziksel olarak imkânsız değer |
| `READ_ERR` | HAL hata veya timeout | ADC okuma hatası |

Tek bir geçersiz ölçüm hemen FAULT üretmez (2 ardışık gerekir). Bu da konnektör temassızlığı gibi anlık bozulmaları filtreler.

### 5.6 Çıkışlar
| Durum | LED (PA5) | Buzzer (PB0) |
|---|---|---|
| NORMAL | Sönük | Kapalı |
| ALARM | Sürekli yanık | Açık |
| FAULT | 1 Hz yanıp söner | Kapalı |

### 5.7 UART çıktı formatı
```
[t=  13s] SMOKE raw=1800  43.9% OK      | TEMP raw= 310  24.9C OK      | cnt S:3/3 T:0/3 | STATE=ALARM  cause=SMOKE fault=-
>>> DURUM DEGISTI: NORMAL -> ALARM
>>> RESET [BUTON]: REJECTED (alarm kosulu devam ediyor) | STATE=ALARM
```
Senaryonun tam çıktısı: [`docs/ornek_uart_cikti.txt`](docs/ornek_uart_cikti.txt)

---

## 6. Yazılım Mimarisi

Kod iki katmana ayrılmıştır. Karar mantığı HAL'e bağımlı olmadığı için PC'de test edilebilir.

```
Core/
├── Inc/app_config.h          Eşikler, sayaçlar, pin atamaları (tek ayar noktası)
├── Src/alarm_logic.c         Durum makinesi (HAL'den bağımsız)
├── Src/sensor_conv.c         Ham ADC → °C / %, hat kontrolü (HAL'den bağımsız)
├── Src/status_format.c       UART satırı oluşturma (HAL'den bağımsız)
├── Src/sim_scenario.c        Simülasyon senaryosu (HAL'den bağımsız)
├── Src/sensor_adc.c          ADC okuma (HAL)
├── Src/main.c                Başlatma, ana döngü, callback'ler, MX_*_Init (HAL)
├── Src/stm32f4xx_it.c        Kesme vektörleri
└── Src/stm32f4xx_hal_msp.c   Pin / saat / NVIC ayarları
tests/
├── test_alarm_logic.c        32 adet birim testi
└── host_sim.c                Firmware döngüsünün PC simülasyonu
```

Float yerine **0.1 birimli tamsayılar** kullanılır (57.0 °C → 570). Böylece `printf` float desteğine gerek kalmaz ve kod FPU olmayan STM32'lere de taşınabilir.

---

## 7. Derleme ve Çalıştırma

### PC'de test (donanım gerekmez)
```bash
make test
```
Birim testlerini çalıştırır (`Sonuc: 32 basarili, 0 basarisiz`) ve senaryoyu ekrana basar.

### Firmware (arm-none-eabi-gcc)
```bash
./scripts/fetch_drivers.sh     # ST HAL ve CMSIS dosyalarını indirir (bir kere)
make                           # Simülasyon modu  -> build/fire_alarm.elf/.hex/.bin
make SIM=0                     # Gerçek ADC modu
```
Kullanım: RAM ~2.3 KB, Flash ~13 KB.

### STM32CubeIDE
1. NUCLEO-F401RE için yeni bir STM32 projesi oluştur.
2. `Core/` klasöründeki dosyaları projeye kopyala.
3. Simülasyon/gerçek mod seçimi için `app_config.h` içindeki `SIMULATE_SENSORS` değerini değiştir.
4. Derle, yükle. Seri terminali 115200 baud ile aç.

### Simülasyon senaryosu (38 sn'lik döngü)
1. Normal çalışma
2. 2 ölçümlük kısa duman sıçraması → **alarm yok** (filtre çalışıyor)
3. Sürekli duman → 3. ölçümde **ALARM**
4. Duman sürerken buton → **reset reddedilir**
5. Duman düştükten sonra buton → **reset kabul**
6. Sıcaklık sensörü kopar → **FAULT**, geri gelince **NORMAL**
7. Sıcaklık 60 °C → **ALARM**, normale dönünce buton → **reset kabul**

Simülasyon modunda kart üzerindeki fiziksel buton da çalışmaya devam eder.

---

## 8. Geliştirilebilecek Noktalar
- ADC'yi **scan + DMA** moduna almak (yüksek örnekleme hızlarında CPU yükünü düşürür)
- Buzzer için ayrı bir **"sustur" (silence)** butonu: alarm sürerken sesi kapatıp LED'i yanık bırakmak
- **Watchdog (IWDG)** ile yazılım kilitlenmesine karşı koruma
- Eşik değerlerini UART komutlarıyla çalışma anında değiştirip **Flash'a kaydetmek**
- MQ-2 için ısınma süresi ve temiz hava kalibrasyonu ile ppm hesabı
- Sıcaklıkta ani değişim oranı (ROR, °C/dk) tabanlı alarm
