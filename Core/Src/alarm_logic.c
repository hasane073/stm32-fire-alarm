/**
 * @file    alarm_logic.c
 * @brief   Alarm / hata karar mantigi.
 *
 * Oncelik sirasi:  ALARM  >  FAULT  >  NORMAL
 *   Yangin alarmi, diger sensor arizali olsa bile maskelenmemelidir
 *   (yangin algilama sistemlerinde genel kabul gormus yaklasim).
 *   Alarm sirasinda olusan hata bilgisi kaybolmaz; fault_flags icinde
 *   tutulur ve UART'tan raporlanir.
 */
#include "alarm_logic.h"
#include "app_config.h"
#include <string.h>

static void sat_inc(uint8_t *c)
{
    if (*c < 0xFFU) { (*c)++; }
}

/**
 * Tek kanali degerlendirir.
 * @return true -> bu kanal icin alarm onaylandi (art arda N asim)
 */
static bool eval_channel(ChannelEval_t *e, const SensorChannel_t *s,
                         int32_t threshold, int32_t hysteresis)
{
    if (!Sensor_IsValid(s))
    {
        /* Gecersiz veri: esik sayaci sifirlanir, hata sayaci artar. */
        e->over_cnt = 0U;
        e->good_cnt = 0U;
        e->cond     = false;       /* Kosul bilinmiyor -> aktif sayilmaz  */
        sat_inc(&e->bad_cnt);
        if (e->bad_cnt >= FAULT_CONFIRM_COUNT) { e->fault = true; }
        return false;
    }

    /* Gecerli veri */
    e->bad_cnt = 0U;
    if (e->fault)
    {
        sat_inc(&e->good_cnt);
        if (e->good_cnt >= FAULT_RECOVER_COUNT)
        {
            e->fault    = false;
            e->good_cnt = 0U;
        }
    }

    /* Art arda asim sayaci: bir tane normal olcum sayaci sifirlar. */
    if (s->value >= threshold) { sat_inc(&e->over_cnt); }
    else                       { e->over_cnt = 0U;      }

    /* Histerezisli "kosul devam ediyor mu" bilgisi (reset karari icin). */
    if (s->value >= threshold)                     { e->cond = true;  }
    else if (s->value < (threshold - hysteresis))  { e->cond = false; }

    return (e->over_cnt >= ALARM_CONFIRM_COUNT);
}

static void refresh_state(AlarmCtx_t *ctx)
{
    ctx->fault_flags = 0U;
    if (ctx->ch[CH_SMOKE].fault) { ctx->fault_flags |= SRC_SMOKE; }
    if (ctx->ch[CH_TEMP].fault)  { ctx->fault_flags |= SRC_TEMP;  }

    if (ctx->alarm_latched)          { ctx->state = SYS_ALARM;  }
    else if (ctx->fault_flags != 0U) { ctx->state = SYS_FAULT;  }
    else                             { ctx->state = SYS_NORMAL; }
}

void Alarm_Init(AlarmCtx_t *ctx)
{
    memset(ctx, 0, sizeof(*ctx));
    ctx->state = SYS_NORMAL;
}

SystemState_t Alarm_Update(AlarmCtx_t *ctx, const SensorData_t *data)
{
    if (eval_channel(&ctx->ch[CH_SMOKE], &data->smoke,
                     SMOKE_THRESHOLD_PERMILLE, SMOKE_HYSTERESIS_PERMILLE))
    {
        ctx->alarm_latched = true;
        ctx->alarm_cause  |= SRC_SMOKE;
    }

    if (eval_channel(&ctx->ch[CH_TEMP], &data->temp,
                     TEMP_THRESHOLD_DECI_C, TEMP_HYSTERESIS_DECI_C))
    {
        ctx->alarm_latched = true;
        ctx->alarm_cause  |= SRC_TEMP;
    }

    refresh_state(ctx);
    return ctx->state;
}

ResetResult_t Alarm_RequestReset(AlarmCtx_t *ctx)
{
    if (!ctx->alarm_latched)
    {
        return RESET_NOT_NEEDED;
    }

    /* Herhangi bir kanalda alarm kosulu suruyorsa reset reddedilir. */
    if (ctx->ch[CH_SMOKE].cond || ctx->ch[CH_TEMP].cond)
    {
        return RESET_REJECTED;
    }

    ctx->alarm_latched = false;
    ctx->alarm_cause   = 0U;
    for (int i = 0; i < CH_COUNT; i++)
    {
        ctx->ch[i].over_cnt = 0U;   /* Yeniden alarm icin yine 3 asim gerekir */
    }
    refresh_state(ctx);
    return RESET_ACCEPTED;
}

const char *Alarm_StateStr(SystemState_t s)
{
    switch (s)
    {
        case SYS_NORMAL: return "NORMAL";
        case SYS_ALARM:  return "ALARM";
        case SYS_FAULT:  return "FAULT";
        default:         return "?";
    }
}

const char *Alarm_ResetStr(ResetResult_t r)
{
    switch (r)
    {
        case RESET_NOT_NEEDED: return "NOT_NEEDED (alarm yok)";
        case RESET_ACCEPTED:   return "ACCEPTED (alarm temizlendi)";
        case RESET_REJECTED:   return "REJECTED (alarm kosulu devam ediyor)";
        default:               return "?";
    }
}
