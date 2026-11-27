#ifndef MAIN_H
#define MAIN_H

#include "stm32f4xx_hal.h"

extern ADC_HandleTypeDef  hadc1;
extern TIM_HandleTypeDef  htim2;
extern UART_HandleTypeDef huart2;

void Error_Handler(void);

#endif /* MAIN_H */
