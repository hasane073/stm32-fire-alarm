/**
 * @file    main.c
 * @brief   STM32 Duman + Sicaklik Alarm Sistemi
 *
 * Hedef  : NUCLEO-F401RE (STM32F401RET6), 84 MHz
 * Akis   :
 *   TIM2 (1 Hz) kesmesi  -> s_sample_flag = 1
 *   B1 buton EXTI kesmesi -> s_button_flag = 1 (debounce ile)
 *   Ana dongu bayraklari isler: ADC okuma, karar, GPIO, UART.
 *
 * Kesme icinde agir is yapilmaz (ADC polling, UART gonderimi ana donguda).
 */
#include "main.h"
#include "app_config.h"
#include "sensor_conv.h"
#include "sensor_adc.h"
#include "alarm_logic.h"
#include "status_format.h"
#include "sim_scenario.h"
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------------- */
/* Cevre birimi handle'lari                                                  */
/* ------------------------------------------------------------------------- */
ADC_HandleTypeDef  hadc1;
TIM_HandleTypeDef  htim2;
UART_HandleTypeDef huart2;

/* ------------------------------------------------------------------------- */
/* Kesme <-> ana dongu bayraklari                                            */
/* ------------------------------------------------------------------------- */
static volatile uint8_t  s_sample_flag   = 0U;
static volatile uint8_t  s_button_flag   = 0U;
static volatile uint32_t s_last_btn_tick = 0U;

static AlarmCtx_t   s_alarm;
static SensorData_t s_data;
static uint32_t     s_uptime_s = 0U;

/* ------------------------------------------------------------------------- */
static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART2_UART_Init(void);

static void uart_send(const char *s);
static void update_outputs(SystemState_t state);
static void handle_reset_request(const char *source);

/* ========================================================================= */
int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_ADC1_Init();
    MX_USART2_UART_Init();
    MX_TIM2_Init();

    Alarm_Init(&s_alarm);
    update_outputs(SYS_NORMAL);

    uart_send("\r\n=== STM32 Duman/Sicaklik Alarm Sistemi ===\r\n");
#if SIMULATE_SENSORS
    uart_send("Mod: SIMULASYON (sensor verileri yazilimda uretiliyor)\r\n");
#else
    uart_send("Mod: GERCEK ADC (PA0=duman, PA1=sicaklik)\r\n");
#endif

    if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK) { Error_Handler(); }

    char line[200];

    while (1)
    {
        /* ---------------- 1 saniyelik olcum ---------------- */
        if (s_sample_flag)
        {
            s_sample_flag = 0U;
            s_uptime_s++;

#if SIMULATE_SENSORS
            uint16_t smoke_raw, temp_raw;
            bool     sim_btn;
            const char *label = Sim_GetSample(s_uptime_s - 1U, &smoke_raw,
                                              &temp_raw, &sim_btn);
            Sensor_ConvertSmoke(smoke_raw, true, &s_data.smoke);
            Sensor_ConvertTemp(temp_raw,   true, &s_data.temp);
#else
            (void)SensorADC_Acquire(&s_data);
#endif

            SystemState_t prev  = s_alarm.state;
            SystemState_t state = Alarm_Update(&s_alarm, &s_data);
            update_outputs(state);

            (void)Status_Format(line, sizeof(line), s_uptime_s, &s_data, &s_alarm);
            uart_send(line);

            if (state != prev)
            {
                snprintf(line, sizeof(line), ">>> DURUM DEGISTI: %s -> %s\r\n",
                         Alarm_StateStr(prev), Alarm_StateStr(state));
                uart_send(line);
            }

#if SIMULATE_SENSORS
            (void)label;
            if (sim_btn) { handle_reset_request("SIM"); }
#endif
        }

        /* ---------------- Fiziksel buton ---------------- */
        if (s_button_flag)
        {
            s_button_flag = 0U;
            /* Debounce sonrasi pin hala basili mi (aktif dusuk)? */
            if (HAL_GPIO_ReadPin(BUTTON_GPIO_Port, BUTTON_Pin) == GPIO_PIN_RESET)
            {
                handle_reset_request("BUTON");
            }
        }
    }
}

/* ========================================================================= */
/* Yardimci fonksiyonlar                                                     */
/* ========================================================================= */
static void uart_send(const char *s)
{
    (void)HAL_UART_Transmit(&huart2, (const uint8_t *)s, (uint16_t)strlen(s), 100U);
}

/**
 * NORMAL : LED kapali, buzzer kapali
 * ALARM  : LED surekli yanik, buzzer acik
 * FAULT  : LED 1 Hz yanip soner, buzzer kapali
 */
static void update_outputs(SystemState_t state)
{
    switch (state)
    {
        case SYS_ALARM:
            HAL_GPIO_WritePin(LED_GPIO_Port,    LED_Pin,    GPIO_PIN_SET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);
            break;

        case SYS_FAULT:
            /* Calisma suresinin tek/cift olmasina gore -> 1 saniye yanik / 1 saniye sonuk */
            HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin,
                              (s_uptime_s & 1U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
            break;

        case SYS_NORMAL:
        default:
            HAL_GPIO_WritePin(LED_GPIO_Port,    LED_Pin,    GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
            break;
    }
}

static void handle_reset_request(const char *source)
{
    char msg[96];
    SystemState_t prev = s_alarm.state;
    ResetResult_t r    = Alarm_RequestReset(&s_alarm);

    update_outputs(s_alarm.state);
    snprintf(msg, sizeof(msg), ">>> RESET [%s]: %s | STATE=%s\r\n",
             source, Alarm_ResetStr(r), Alarm_StateStr(s_alarm.state));
    uart_send(msg);

    if (s_alarm.state != prev)
    {
        snprintf(msg, sizeof(msg), ">>> DURUM DEGISTI: %s -> %s\r\n",
                 Alarm_StateStr(prev), Alarm_StateStr(s_alarm.state));
        uart_send(msg);
    }
}

/* ========================================================================= */
/* HAL callback'leri (kesme baglaminda calisir -> kisa tutulur)              */
/* ========================================================================= */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        s_sample_flag = 1U;
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BUTTON_Pin)
    {
        uint32_t now = HAL_GetTick();
        if ((now - s_last_btn_tick) >= BUTTON_DEBOUNCE_MS)
        {
            s_last_btn_tick = now;
            s_button_flag   = 1U;
        }
    }
}

/* ========================================================================= */
/* Cevre birimi konfigurasyonlari                                            */
/* ========================================================================= */

/**
 * Saat: HSI 16 MHz -> PLL -> SYSCLK 84 MHz
 *   PLLM=16, PLLN=336, PLLP=4 -> 84 MHz ; PLLQ=7
 *   AHB=84 MHz, APB1=42 MHz (TIM2 saati x2 = 84 MHz), APB2=84 MHz
 */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState            = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM            = 16;
    osc.PLL.PLLN            = 336;
    osc.PLL.PLLP            = RCC_PLLP_DIV4;
    osc.PLL.PLLQ            = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) { Error_Handler(); }

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                         RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) { Error_Handler(); }
}

/**
 * ADC1: 12 bit, tek donusum, yazilim tetikleme, saga hizali.
 * ADC saati = PCLK2/4 = 21 MHz (F401 limiti 36 MHz).
 * Kanal secimi her okumada sensor_adc.c icinde yapilir.
 */
static void MX_ADC1_Init(void)
{
    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode          = DISABLE;
    hadc1.Init.ContinuousConvMode    = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = 1;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) { Error_Handler(); }
}

/**
 * TIM2: 1 Hz guncelleme kesmesi.
 *   Timer saati 84 MHz / (PSC+1 = 8400) = 10 kHz
 *   10 kHz / (ARR+1 = 10000) = 1 Hz  -> 1000 ms
 */
static void MX_TIM2_Init(void)
{
    TIM_ClockConfigTypeDef  src = {0};
    TIM_MasterConfigTypeDef mst = {0};

    htim2.Instance               = TIM2;
    htim2.Init.Prescaler         = 8400U - 1U;
    htim2.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2.Init.Period            = (SAMPLE_PERIOD_MS * 10U) - 1U;
    htim2.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_Base_Init(&htim2) != HAL_OK) { Error_Handler(); }

    src.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&htim2, &src) != HAL_OK) { Error_Handler(); }

    mst.MasterOutputTrigger = TIM_TRGO_RESET;
    mst.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &mst) != HAL_OK) { Error_Handler(); }
}

/** USART2: 115200 8N1, PA2=TX, PA3=RX (ST-LINK sanal COM portu) */
static void MX_USART2_UART_Init(void)
{
    huart2.Instance          = USART2;
    huart2.Init.BaudRate     = UART_BAUDRATE;
    huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2.Init.StopBits     = UART_STOPBITS_1;
    huart2.Init.Parity       = UART_PARITY_NONE;
    huart2.Init.Mode         = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK) { Error_Handler(); }
}

/**
 * GPIO:
 *   PA5  -> LED (cikis, push-pull)
 *   PB0  -> Buzzer (cikis, push-pull, NPN transistor surer)
 *   PC13 -> Buton (EXTI dusen kenar; Nucleo'da harici pull-up var)
 */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    HAL_GPIO_WritePin(LED_GPIO_Port,    LED_Pin,    GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);

    g.Pin   = LED_Pin;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_GPIO_Port, &g);

    g.Pin = BUZZER_Pin;
    HAL_GPIO_Init(BUZZER_GPIO_Port, &g);

    g.Pin  = BUTTON_Pin;
    g.Mode = GPIO_MODE_IT_FALLING;
    g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(BUTTON_GPIO_Port, &g);

    HAL_NVIC_SetPriority(BUTTON_EXTI_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(BUTTON_EXTI_IRQn);
}

void Error_Handler(void)
{
    __disable_irq();
    /* Guvenli durum: buzzer kapali, LED yanik */
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_GPIO_Port,    LED_Pin,    GPIO_PIN_SET);
    while (1) { }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file; (void)line;
}
#endif
