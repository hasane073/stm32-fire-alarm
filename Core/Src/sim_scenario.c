/**
 * @file    sim_scenario.c
 * @brief   Tum gereksinimleri sirayla gosteren dongusel test senaryosu.
 *
 * Referans ham degerler (12 bit, 3.3 V):
 *   Duman  400 ->  %9.7  (temiz hava)     1800 -> %43.9 (esik ustu)
 *          500 -> %12.2  (esik alti, histerezis altinda)
 *   Sicaklik 310 -> 24.9 C (oda)          750 -> 60.4 C (esik ustu)
 *   0 -> hat kopuk (pull-down)
 */
#include "sim_scenario.h"

#define NO_BTN 0xFFU

typedef struct
{
    uint8_t     duration_s;
    uint16_t    smoke_raw;
    uint16_t    temp_raw;
    uint8_t     btn_at;     /* Adim icindeki saniye indeksi, yoksa NO_BTN  */
    const char *label;
} SimStep_t;

static const SimStep_t s_steps[] =
{
    { 5,  400, 310, NO_BTN, "Normal calisma" },
    { 2, 1800, 310, NO_BTN, "Kisa duman sicramasi (2 olcum) -> alarm YOK" },
    { 3,  400, 310, NO_BTN, "Normal" },
    { 5, 1800, 310, NO_BTN, "Surekli duman -> 3. olcumde ALARM" },
    { 2, 1800, 310, 1,      "Duman suruyor + buton -> reset REDDEDILIR" },
    { 3,  500, 310, 2,      "Duman dustu + buton -> reset KABUL" },
    { 3,  400, 310, NO_BTN, "Normal" },
    { 3,  400,   0, NO_BTN, "Sicaklik sensoru koptu -> FAULT" },
    { 3,  400, 310, NO_BTN, "Sensor geri geldi -> NORMAL" },
    { 4,  400, 750, NO_BTN, "Sicaklik yukseliyor -> ALARM" },
    { 2,  400, 310, 1,      "Sicaklik normal + buton -> reset KABUL" },
    { 3,  400, 310, NO_BTN, "Normal" },
};

#define STEP_COUNT (sizeof(s_steps) / sizeof(s_steps[0]))

uint32_t Sim_GetLoopLength(void)
{
    uint32_t total = 0U;
    for (uint32_t i = 0U; i < STEP_COUNT; i++) { total += s_steps[i].duration_s; }
    return total;
}

const char *Sim_GetSample(uint32_t second, uint16_t *smoke_raw,
                          uint16_t *temp_raw, bool *btn_press)
{
    uint32_t t = second % Sim_GetLoopLength();

    for (uint32_t i = 0U; i < STEP_COUNT; i++)
    {
        const SimStep_t *st = &s_steps[i];
        if (t < st->duration_s)
        {
            *smoke_raw = st->smoke_raw;
            *temp_raw  = st->temp_raw;
            *btn_press = (st->btn_at != NO_BTN) && (t == st->btn_at);
            return st->label;
        }
        t -= st->duration_s;
    }

    /* Buraya gelinmez */
    *smoke_raw = 0U; *temp_raw = 0U; *btn_press = false;
    return "?";
}
