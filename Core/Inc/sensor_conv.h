/**
 * @file    sensor_conv.h
 * @brief   Ham ADC degerini fiziksel degere cevirme ve gecerlilik kontrolu.
 *
 * Bu modul HAL'e bagimli DEGILDIR; PC uzerinde birim testi yapilabilir.
 */
#ifndef SENSOR_CONV_H
#define SENSOR_CONV_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    SENS_OK = 0,        /* Gecerli veri                                     */
    SENS_OPEN,          /* Hat kopuk (raw ~ 0)                              */
    SENS_SHORT,         /* VCC'ye kisa devre (raw ~ 4095)                   */
    SENS_RANGE,         /* Fiziksel olarak imkansiz deger                   */
    SENS_READ_ERR       /* ADC okuma hatasi / timeout                       */
} SensorStatus_t;

typedef struct
{
    uint16_t       raw;     /* Ortalama alinmis ham ADC degeri (0..4095)   */
    int32_t        value;   /* Duman: 0.1 %, Sicaklik: 0.1 degC             */
    SensorStatus_t status;
} SensorChannel_t;

typedef struct
{
    SensorChannel_t smoke;
    SensorChannel_t temp;
} SensorData_t;

void        Sensor_ConvertSmoke(uint16_t raw, bool read_ok, SensorChannel_t *out);
void        Sensor_ConvertTemp(uint16_t raw, bool read_ok, SensorChannel_t *out);
const char *Sensor_StatusStr(SensorStatus_t status);

static inline bool Sensor_IsValid(const SensorChannel_t *ch)
{
    return (ch->status == SENS_OK);
}

#endif /* SENSOR_CONV_H */
