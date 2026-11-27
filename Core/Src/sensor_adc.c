/**
 * @file    sensor_adc.c
 * @brief   ADC1 ile tek kanal, yazilim tetiklemeli, polling okuma.
 *
 * Iki kanal sirayla okunur: kanal secilir -> donusum baslatilir -> beklenir.
 * 1 saniyelik periyotta bu yontem fazlasiyla yeterlidir; DMA + scan modu
 * yuksek ornekleme hizlari icin gelistirme olarak dokumanda belirtilmistir.
 */
#include "main.h"
#include "sensor_adc.h"
#include "app_config.h"

static bool read_channel_avg(uint32_t channel, uint16_t *result)
{
    ADC_ChannelConfTypeDef cfg = {0};
    cfg.Channel      = channel;
    cfg.Rank         = 1;
    cfg.SamplingTime = ADC_SAMPLETIME_480CYCLES; /* Yuksek empedansli kaynak */

    if (HAL_ADC_ConfigChannel(&hadc1, &cfg) != HAL_OK) { return false; }

    uint32_t sum = 0U;
    for (uint32_t i = 0U; i < ADC_OVERSAMPLE_COUNT; i++)
    {
        if (HAL_ADC_Start(&hadc1) != HAL_OK) { return false; }
        if (HAL_ADC_PollForConversion(&hadc1, ADC_POLL_TIMEOUT_MS) != HAL_OK)
        {
            (void)HAL_ADC_Stop(&hadc1);
            return false;
        }
        sum += HAL_ADC_GetValue(&hadc1);
        (void)HAL_ADC_Stop(&hadc1);
    }

    *result = (uint16_t)(sum / ADC_OVERSAMPLE_COUNT);
    return true;
}

bool SensorADC_Acquire(SensorData_t *out)
{
    uint16_t smoke_raw = 0U, temp_raw = 0U;
    bool smoke_ok = read_channel_avg(SMOKE_ADC_CHANNEL, &smoke_raw);
    bool temp_ok  = read_channel_avg(TEMP_ADC_CHANNEL,  &temp_raw);

    Sensor_ConvertSmoke(smoke_raw, smoke_ok, &out->smoke);
    Sensor_ConvertTemp(temp_raw,   temp_ok,  &out->temp);

    return smoke_ok && temp_ok;
}
