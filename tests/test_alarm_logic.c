/**
 * @file    test_alarm_logic.c
 * @brief   Karar mantiginin PC uzerinde birim testleri (gcc ile derlenir).
 */
#include <stdio.h>
#include <stdlib.h>
#include "alarm_logic.h"
#include "sensor_conv.h"
#include "app_config.h"

static int s_fail = 0, s_pass = 0;

#define CHECK(cond, msg) do { \
    if (cond) { s_pass++; } \
    else { s_fail++; printf("  FAIL: %s  (%s:%d)\n", msg, __FILE__, __LINE__); } \
} while (0)

/* Ham degerler */
#define SMOKE_CLEAN   400U    /*  9.7 %  */
#define SMOKE_HIGH   1800U    /* 43.9 %  */
#define SMOKE_HYST    1500U   /* 36.6 %  : esik alti ama histerezis bandinda */
#define SMOKE_LOW     500U    /* 12.2 %  */
#define TEMP_ROOM     310U    /* 24.9 C  */
#define TEMP_HIGH     750U    /* 60.4 C  */

static SystemState_t step(AlarmCtx_t *c, uint16_t smoke, uint16_t temp)
{
    SensorData_t d;
    Sensor_ConvertSmoke(smoke, true, &d.smoke);
    Sensor_ConvertTemp(temp, true, &d.temp);
    return Alarm_Update(c, &d);
}

static void test_conversion(void)
{
    printf("[1] Donusum ve hat kontrolu\n");
    SensorChannel_t ch;

    Sensor_ConvertTemp(TEMP_ROOM, true, &ch);
    CHECK(ch.status == SENS_OK && ch.value >= 245 && ch.value <= 255, "310 raw ~ 25 C");

    Sensor_ConvertTemp(0, true, &ch);
    CHECK(ch.status == SENS_OPEN, "raw 0 -> OPEN");

    Sensor_ConvertTemp(4095, true, &ch);
    CHECK(ch.status == SENS_SHORT, "raw 4095 -> SHORT");

    Sensor_ConvertTemp(2000, true, &ch);   /* ~161 C : LM35 icin imkansiz */
    CHECK(ch.status == SENS_RANGE, "161 C -> RANGE");

    Sensor_ConvertSmoke(SMOKE_HIGH, false, &ch);
    CHECK(ch.status == SENS_READ_ERR, "ADC hatasi -> READ_ERR");

    Sensor_ConvertSmoke(SMOKE_HIGH, true, &ch);
    CHECK(ch.status == SENS_OK && ch.value >= SMOKE_THRESHOLD_PERMILLE, "1800 raw esik ustu");
}

static void test_three_consecutive(void)
{
    printf("[2] Art arda 3 asim kurali\n");
    AlarmCtx_t c; Alarm_Init(&c);

    CHECK(step(&c, SMOKE_HIGH, TEMP_ROOM) == SYS_NORMAL, "1. asim -> NORMAL");
    CHECK(step(&c, SMOKE_HIGH, TEMP_ROOM) == SYS_NORMAL, "2. asim -> NORMAL");
    CHECK(step(&c, SMOKE_HIGH, TEMP_ROOM) == SYS_ALARM,  "3. asim -> ALARM");
    CHECK(c.alarm_cause == SRC_SMOKE, "sebep = SMOKE");
}

static void test_false_alarm_filter(void)
{
    printf("[3] Yanlis alarm filtresi (araya normal olcum girerse sayac sifirlanir)\n");
    AlarmCtx_t c; Alarm_Init(&c);

    step(&c, SMOKE_HIGH,  TEMP_ROOM);
    step(&c, SMOKE_HIGH,  TEMP_ROOM);
    step(&c, SMOKE_CLEAN, TEMP_ROOM);
    CHECK(c.ch[CH_SMOKE].over_cnt == 0, "sayac sifirlandi");
    step(&c, SMOKE_HIGH,  TEMP_ROOM);
    CHECK(step(&c, SMOKE_HIGH, TEMP_ROOM) == SYS_NORMAL, "2+2 asim alarm uretmez");
}

static void test_alarm_latch_and_reset(void)
{
    printf("[4] Alarm kilidi ve buton reset\n");
    AlarmCtx_t c; Alarm_Init(&c);

    for (int i = 0; i < 3; i++) { step(&c, SMOKE_HIGH, TEMP_ROOM); }
    CHECK(c.state == SYS_ALARM, "alarm olustu");

    CHECK(Alarm_RequestReset(&c) == RESET_REJECTED, "duman suruyor -> reset RED");
    CHECK(c.state == SYS_ALARM, "ALARM'da kaldi");

    /* Deger esigin altina ama histerezis bandina indi: hala reddedilmeli */
    step(&c, SMOKE_HYST, TEMP_ROOM);
    CHECK(c.state == SYS_ALARM, "kosul bitse de buton beklenir (latch)");
    CHECK(Alarm_RequestReset(&c) == RESET_REJECTED, "histerezis bandinda reset RED");

    step(&c, SMOKE_LOW, TEMP_ROOM);
    CHECK(Alarm_RequestReset(&c) == RESET_ACCEPTED, "normal deger -> reset KABUL");
    CHECK(c.state == SYS_NORMAL, "NORMAL'e dondu");

    CHECK(Alarm_RequestReset(&c) == RESET_NOT_NEEDED, "alarm yokken reset gereksiz");

    /* Reset sonrasi yeniden 3 asim gerekmeli */
    step(&c, SMOKE_HIGH, TEMP_ROOM);
    CHECK(c.state == SYS_NORMAL, "reset sonrasi 1 asim alarm uretmez");
}

static void test_fault(void)
{
    printf("[5] Sensor hatasi (FAULT)\n");
    AlarmCtx_t c; Alarm_Init(&c);

    CHECK(step(&c, SMOKE_CLEAN, 0) == SYS_NORMAL, "1 gecersiz olcum -> henuz FAULT degil");
    CHECK(step(&c, SMOKE_CLEAN, 0) == SYS_FAULT,  "2 gecersiz olcum -> FAULT");
    CHECK(c.fault_flags == SRC_TEMP, "hata kaynagi TEMP");

    CHECK(step(&c, SMOKE_CLEAN, TEMP_ROOM) == SYS_FAULT,  "1 gecerli -> hala FAULT");
    CHECK(step(&c, SMOKE_CLEAN, TEMP_ROOM) == SYS_NORMAL, "2 gecerli -> NORMAL");
}

static void test_alarm_priority_over_fault(void)
{
    printf("[6] Oncelik: bir sensor arizaliyken digeri alarm verebilmeli\n");
    AlarmCtx_t c; Alarm_Init(&c);

    step(&c, SMOKE_CLEAN, 0);
    step(&c, SMOKE_CLEAN, 0);
    CHECK(c.state == SYS_FAULT, "TEMP arizali -> FAULT");

    for (int i = 0; i < 3; i++) { step(&c, SMOKE_HIGH, 0); }
    CHECK(c.state == SYS_ALARM, "duman alarmi FAULT'u bastirir");
    CHECK(c.fault_flags == SRC_TEMP, "hata bilgisi kaybolmadi");

    for (int i = 0; i < 2; i++) { step(&c, SMOKE_LOW, 0); }
    CHECK(Alarm_RequestReset(&c) == RESET_ACCEPTED, "duman bitti -> reset KABUL");
    CHECK(c.state == SYS_FAULT, "reset sonrasi ariza devam -> FAULT");
}

static void test_temp_alarm(void)
{
    printf("[7] Sicaklik alarmi\n");
    AlarmCtx_t c; Alarm_Init(&c);
    for (int i = 0; i < 3; i++) { step(&c, SMOKE_CLEAN, TEMP_HIGH); }
    CHECK(c.state == SYS_ALARM && c.alarm_cause == SRC_TEMP, "TEMP alarmi");
}

int main(void)
{
    test_conversion();
    test_three_consecutive();
    test_false_alarm_filter();
    test_alarm_latch_and_reset();
    test_fault();
    test_alarm_priority_over_fault();
    test_temp_alarm();

    printf("\nSonuc: %d basarili, %d basarisiz\n", s_pass, s_fail);
    return (s_fail == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
