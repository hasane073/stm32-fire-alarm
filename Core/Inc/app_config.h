/**
 * @file    app_config.h
 * @brief   Uygulama genel ayarlari: esik degerleri, sayaclar, pin atamalari.
 *
 * Tum "sihirli sayilar" burada toplanir. Esik degistirmek icin sadece bu
 * dosyayi duzenlemek yeterlidir.
 *
 * Birimler (FPU/printf-float ihtiyacini ortadan kaldirmak icin tamsayi):
 *   - Sicaklik : 0.1 degC  (ornek: 570 -> 57.0 degC)
 *   - Duman    : 0.1 %     (ornek: 400 -> 40.0 %)
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ------------------------------------------------------------------------- */
/* Calisma modu                                                              */
/* ------------------------------------------------------------------------- */
/** 1: Sensor verileri yazilimda simule edilir (donanim gerekmez).
 *  0: Gercek ADC okumalari kullanilir (PA0 = duman, PA1 = sicaklik). */
#ifndef SIMULATE_SENSORS
#define SIMULATE_SENSORS            1
#endif

/* ------------------------------------------------------------------------- */
/* ADC                                                                       */
/* ------------------------------------------------------------------------- */
#define ADC_MAX_RAW                 4095U   /* 12 bit                         */
#define ADC_VREF_MV                 3300U   /* VDDA = 3.3 V                   */
#define ADC_OVERSAMPLE_COUNT        8U      /* Gurultu icin ortalama sayisi   */
#define ADC_POLL_TIMEOUT_MS         10U

/* Hat kopuklugu / kisa devre tespiti.
 * Her iki sensor hattinda 100k pull-down direnci varsayilir:
 *   - Hat koparsa giris 0 V'a cekilir  -> raw <= SENSOR_OPEN_RAW_MAX
 *   - Hat VCC'ye kisa devre olursa    -> raw >= SENSOR_SHORT_RAW_MIN      */
#define SENSOR_OPEN_RAW_MAX         20U
#define SENSOR_SHORT_RAW_MIN        4075U

/* ------------------------------------------------------------------------- */
/* Esik degerleri                                                            */
/* ------------------------------------------------------------------------- */
/* Duman (MQ-2 analog cikisi, 0..3.3 V olcege indirgenmis), 0.1 % birimi    */
#define SMOKE_THRESHOLD_PERMILLE    400     /* %40.0 ve uzeri -> asim         */
#define SMOKE_HYSTERESIS_PERMILLE   50      /* Reset icin %35.0 altina inmeli */

/* Sicaklik (LM35, 10 mV/degC), 0.1 degC birimi                              */
#define TEMP_THRESHOLD_DECI_C       570     /* 57.0 degC (sabit isi dedektoru
                                               A1 sinifina yakin bir deger)  */
#define TEMP_HYSTERESIS_DECI_C      20      /* Reset icin 55.0 degC altina    */
#define TEMP_VALID_MAX_DECI_C       1250    /* 125 degC ustu fiziksel olarak
                                               gecersiz kabul edilir          */

/* ------------------------------------------------------------------------- */
/* Filtre / onay sayaclari                                                   */
/* ------------------------------------------------------------------------- */
#define ALARM_CONFIRM_COUNT         3U      /* Art arda 3 asim -> ALARM       */
#define FAULT_CONFIRM_COUNT         2U      /* Art arda 2 gecersiz -> HATA    */
#define FAULT_RECOVER_COUNT         2U      /* Art arda 2 gecerli -> hata biter*/

/* ------------------------------------------------------------------------- */
/* Zamanlama                                                                 */
/* ------------------------------------------------------------------------- */
#define SAMPLE_PERIOD_MS            1000U   /* TIM2 periyodu                  */
#define BUTTON_DEBOUNCE_MS          50U

/* ------------------------------------------------------------------------- */
/* Pin atamalari (NUCLEO-F401RE)                                             */
/* ------------------------------------------------------------------------- */
#define LED_GPIO_Port               GPIOA
#define LED_Pin                     GPIO_PIN_5      /* Kart uzerindeki LD2    */
#define BUZZER_GPIO_Port            GPIOB
#define BUZZER_Pin                  GPIO_PIN_0      /* NPN uzerinden aktif buzzer */
#define BUTTON_GPIO_Port            GPIOC
#define BUTTON_Pin                  GPIO_PIN_13     /* B1, aktif dusuk        */
#define BUTTON_EXTI_IRQn            EXTI15_10_IRQn

#define SMOKE_ADC_CHANNEL           ADC_CHANNEL_0   /* PA0                    */
#define TEMP_ADC_CHANNEL            ADC_CHANNEL_1   /* PA1                    */

#define UART_BAUDRATE               115200U

#endif /* APP_CONFIG_H */
