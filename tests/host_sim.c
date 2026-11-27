/**
 * @file    host_sim.c
 * @brief   Firmware'in ana dongusunu PC'de calistirir; UART'a gidecek
 *          satirlari stdout'a basar. Donanim olmadan sistemi gostermek icin.
 *
 * Kullanim:  ./host_sim [saniye]   (varsayilan: senaryonun 1 turu)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alarm_logic.h"
#include "sensor_conv.h"
#include "status_format.h"
#include "sim_scenario.h"

static const char *outputs(SystemState_t s, uint32_t t)
{
    switch (s)
    {
        case SYS_ALARM: return "LED=ON    BUZZER=ON ";
        case SYS_FAULT: return (t & 1U) ? "LED=BLINK BUZZER=OFF" : "LED=blink BUZZER=OFF";
        default:        return "LED=OFF   BUZZER=OFF";
    }
}

int main(int argc, char **argv)
{
    uint32_t duration = (argc > 1) ? (uint32_t)atoi(argv[1]) : Sim_GetLoopLength();
    AlarmCtx_t   ctx;
    SensorData_t data;
    char line[200];
    const char *last_label = NULL;

    Alarm_Init(&ctx);
    printf("=== STM32 Duman/Sicaklik Alarm Sistemi (PC simulasyonu) ===\n");

    for (uint32_t t = 1; t <= duration; t++)
    {
        uint16_t sr, tr; bool btn;
        const char *label = Sim_GetSample(t - 1U, &sr, &tr, &btn);
        if (label != last_label) { printf("\n--- %s ---\n", label); last_label = label; }

        Sensor_ConvertSmoke(sr, true, &data.smoke);
        Sensor_ConvertTemp(tr,  true, &data.temp);

        SystemState_t prev = ctx.state;
        Alarm_Update(&ctx, &data);
        Status_Format(line, sizeof(line), t, &data, &ctx);
        line[strcspn(line, "\r")] = '\0';
        printf("%s  [%s]\n", line, outputs(ctx.state, t));
        if (ctx.state != prev)
        {
            printf(">>> DURUM DEGISTI: %s -> %s\n", Alarm_StateStr(prev), Alarm_StateStr(ctx.state));
        }

        if (btn)
        {
            prev = ctx.state;
            ResetResult_t r = Alarm_RequestReset(&ctx);
            printf(">>> RESET [SIM]: %s | STATE=%s\n", Alarm_ResetStr(r), Alarm_StateStr(ctx.state));
            if (ctx.state != prev)
            {
                printf(">>> DURUM DEGISTI: %s -> %s\n", Alarm_StateStr(prev), Alarm_StateStr(ctx.state));
            }
        }
    }
    return 0;
}
