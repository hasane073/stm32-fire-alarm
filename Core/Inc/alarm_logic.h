/**
 * @file    alarm_logic.h
 * @brief   Sistem durum makinesi: NORMAL / ALARM / FAULT.
 *
 * HAL'den bagimsizdir. Her olcum periyodunda Alarm_Update() cagrilir,
 * buton basildiginda Alarm_RequestReset() cagrilir.
 */
#ifndef ALARM_LOGIC_H
#define ALARM_LOGIC_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_conv.h"

typedef enum
{
    SYS_NORMAL = 0,
    SYS_ALARM,
    SYS_FAULT
} SystemState_t;

typedef enum
{
    RESET_NOT_NEEDED = 0,   /* Zaten alarm yok                              */
    RESET_ACCEPTED,         /* Kosullar normal, alarm temizlendi            */
    RESET_REJECTED          /* Kosul devam ediyor, ALARM'da kalindi         */
} ResetResult_t;

/* Bit maskeleri (alarm sebebi ve hata kaynagi icin) */
#define SRC_SMOKE   0x01U
#define SRC_TEMP    0x02U

typedef enum { CH_SMOKE = 0, CH_TEMP = 1, CH_COUNT = 2 } ChannelId_t;

/* Kanal basina izlenen durum */
typedef struct
{
    uint8_t over_cnt;   /* Art arda esik asim sayisi                        */
    uint8_t bad_cnt;    /* Art arda gecersiz olcum sayisi                   */
    uint8_t good_cnt;   /* Hata sonrasi art arda gecerli olcum sayisi       */
    bool    fault;      /* Onaylanmis sensor hatasi                         */
    bool    cond;       /* Alarm kosulu su an aktif mi (histerezisli)       */
} ChannelEval_t;

typedef struct
{
    SystemState_t state;
    bool          alarm_latched;    /* Alarm kilitli (buton bekler)         */
    uint8_t       alarm_cause;      /* SRC_SMOKE | SRC_TEMP                 */
    uint8_t       fault_flags;      /* SRC_SMOKE | SRC_TEMP                 */
    ChannelEval_t ch[CH_COUNT];
} AlarmCtx_t;

void          Alarm_Init(AlarmCtx_t *ctx);
SystemState_t Alarm_Update(AlarmCtx_t *ctx, const SensorData_t *data);
ResetResult_t Alarm_RequestReset(AlarmCtx_t *ctx);
const char   *Alarm_StateStr(SystemState_t s);
const char   *Alarm_ResetStr(ResetResult_t r);

#endif /* ALARM_LOGIC_H */
