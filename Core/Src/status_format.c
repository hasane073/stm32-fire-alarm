/**
 * @file    status_format.c
 * @brief   Ornek cikti:
 *  [t=  12s] SMOKE raw=1800  43.9% OK  | TEMP raw= 310  24.9C OK  | cnt S:2/3 T:0/3 | STATE=NORMAL
 *
 * Float yerine tamsayi (0.1 birim) kullanildigi icin newlib-nano ile
 * "-u _printf_float" gerekmez.
 */
#include "status_format.h"
#include "app_config.h"
#include <stdio.h>

static const char *src_str(uint8_t mask)
{
    switch (mask & (SRC_SMOKE | SRC_TEMP))
    {
        case SRC_SMOKE:            return "SMOKE";
        case SRC_TEMP:             return "TEMP";
        case SRC_SMOKE | SRC_TEMP: return "SMOKE+TEMP";
        default:                   return "-";
    }
}

static unsigned clamp_cnt(uint8_t c)
{
    return (c > ALARM_CONFIRM_COUNT) ? ALARM_CONFIRM_COUNT : c;
}

int Status_Format(char *buf, size_t len, uint32_t uptime_s,
                  const SensorData_t *d, const AlarmCtx_t *c)
{
    int32_t sv = d->smoke.value;
    int32_t tv = d->temp.value;

    return snprintf(buf, len,
        "[t=%4lus] SMOKE raw=%4u %3ld.%01ld%% %-8s| TEMP raw=%4u %3ld.%01ldC %-8s"
        "| cnt S:%u/%u T:%u/%u | STATE=%-6s cause=%s fault=%s\r\n",
        (unsigned long)uptime_s,
        d->smoke.raw, (long)(sv / 10), (long)(sv % 10),
        Sensor_StatusStr(d->smoke.status),
        d->temp.raw, (long)(tv / 10), (long)(tv % 10),
        Sensor_StatusStr(d->temp.status),
        clamp_cnt(c->ch[CH_SMOKE].over_cnt), ALARM_CONFIRM_COUNT,
        clamp_cnt(c->ch[CH_TEMP].over_cnt),  ALARM_CONFIRM_COUNT,
        Alarm_StateStr(c->state),
        src_str(c->alarm_cause),
        src_str(c->fault_flags));
}
