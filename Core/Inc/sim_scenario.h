/**
 * @file    sim_scenario.h
 * @brief   Donanim olmadan test icin sensor senaryosu (HAL'den bagimsiz).
 */
#ifndef SIM_SCENARIO_H
#define SIM_SCENARIO_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @param second      Calisma suresi (saniye)
 * @param smoke_raw   Simule duman ADC degeri
 * @param temp_raw    Simule sicaklik ADC degeri
 * @param btn_press   Bu saniyede buton basimi simule edilsin mi
 * @return            Senaryo adiminin aciklamasi (log icin)
 */
const char *Sim_GetSample(uint32_t second, uint16_t *smoke_raw,
                          uint16_t *temp_raw, bool *btn_press);

uint32_t Sim_GetLoopLength(void);

#endif /* SIM_SCENARIO_H */
