/**
 * @file    sensor_conv.c
 * @brief   Ham ADC -> fiziksel deger donusumu ve hata tespiti.
 */
#include "sensor_conv.h"
#include "app_config.h"

/* raw -> milivolt */
static int32_t raw_to_mv(uint16_t raw)
{
    return (int32_t)(((uint32_t)raw * ADC_VREF_MV) / ADC_MAX_RAW);
}

/* Elektriksel hat kontrolu: her iki sensor icin ortak. */
static SensorStatus_t check_line(uint16_t raw, bool read_ok)
{
    if (!read_ok)                    { return SENS_READ_ERR; }
    if (raw <= SENSOR_OPEN_RAW_MAX)  { return SENS_OPEN;     }
    if (raw >= SENSOR_SHORT_RAW_MIN) { return SENS_SHORT;    }
    return SENS_OK;
}

void Sensor_ConvertSmoke(uint16_t raw, bool read_ok, SensorChannel_t *out)
{
    out->raw    = raw;
    out->status = check_line(raw, read_ok);
    /* Olcek: 0..4095 -> 0..1000 (0.1 % birimi) */
    out->value  = (int32_t)(((uint32_t)raw * 1000U) / ADC_MAX_RAW);
}

void Sensor_ConvertTemp(uint16_t raw, bool read_ok, SensorChannel_t *out)
{
    out->raw    = raw;
    out->status = check_line(raw, read_ok);
    /* LM35: 10 mV/degC  ->  1 mV = 0.1 degC, yani deger dogrudan mV'dir. */
    out->value  = raw_to_mv(raw);

    if ((out->status == SENS_OK) && (out->value > TEMP_VALID_MAX_DECI_C))
    {
        out->status = SENS_RANGE;
    }
}

const char *Sensor_StatusStr(SensorStatus_t status)
{
    switch (status)
    {
        case SENS_OK:       return "OK";
        case SENS_OPEN:     return "OPEN";
        case SENS_SHORT:    return "SHORT";
        case SENS_RANGE:    return "RANGE";
        case SENS_READ_ERR: return "READ_ERR";
        default:            return "?";
    }
}
