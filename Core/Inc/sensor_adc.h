/**
 * @file    sensor_adc.h
 * @brief   ADC uzerinden sensor okuma (HAL katmani).
 */
#ifndef SENSOR_ADC_H
#define SENSOR_ADC_H

#include <stdbool.h>
#include "sensor_conv.h"

/**
 * Iki kanali okur, ortalamasini alir, fiziksel degere cevirir.
 * @param out   Sonuc
 * @return      false -> en az bir kanalda ADC hatasi (status = SENS_READ_ERR)
 */
bool SensorADC_Acquire(SensorData_t *out);

#endif /* SENSOR_ADC_H */
