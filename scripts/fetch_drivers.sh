#!/usr/bin/env bash
# ST HAL surucu ve CMSIS dosyalarini Drivers/ altina indirir (Makefile derlemesi icin).
# STM32CubeIDE kullaniyorsan bu adima gerek yok; CubeIDE kendi Drivers klasorunu olusturur.
set -e
cd "$(dirname "$0")/.."
mkdir -p Drivers && cd Drivers
[ -d stm32f4xx_hal_driver ] || git clone --depth 1 https://github.com/STMicroelectronics/stm32f4xx_hal_driver.git
[ -d cmsis_device_f4 ]      || git clone --depth 1 https://github.com/STMicroelectronics/cmsis_device_f4.git
[ -d cmsis_core ]           || git clone --depth 1 https://github.com/STMicroelectronics/cmsis_core.git
echo "Suruculer hazir."
