/**
 * @file    status_format.h
 * @brief   UART'a gonderilecek durum satirini olusturur (HAL'den bagimsiz).
 */
#ifndef STATUS_FORMAT_H
#define STATUS_FORMAT_H

#include <stddef.h>
#include <stdint.h>
#include "sensor_conv.h"
#include "alarm_logic.h"

int Status_Format(char *buf, size_t len, uint32_t uptime_s,
                  const SensorData_t *data, const AlarmCtx_t *ctx);

#endif /* STATUS_FORMAT_H */
