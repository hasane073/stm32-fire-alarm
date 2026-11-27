# STM32F401RE - Duman/Sicaklik Alarm Sistemi
# Kullanim:
#   ./scripts/fetch_drivers.sh      (bir kere)
#   make                            (simulasyon modu, varsayilan)
#   make SIM=0                      (gercek ADC modu)
#   make test                       (PC uzerinde birim testleri + senaryo)

TARGET  = fire_alarm
BUILD   = build
SIM    ?= 1
DRIVERS ?= Drivers

PREFIX  = arm-none-eabi-
CC      = $(PREFIX)gcc
AS      = $(PREFIX)gcc -x assembler-with-cpp
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

HAL = $(DRIVERS)/stm32f4xx_hal_driver/Src
HAL_SRC = stm32f4xx_hal.c stm32f4xx_hal_cortex.c stm32f4xx_hal_rcc.c \
          stm32f4xx_hal_rcc_ex.c stm32f4xx_hal_gpio.c stm32f4xx_hal_exti.c \
          stm32f4xx_hal_dma.c stm32f4xx_hal_adc.c stm32f4xx_hal_adc_ex.c \
          stm32f4xx_hal_tim.c stm32f4xx_hal_tim_ex.c stm32f4xx_hal_uart.c \
          stm32f4xx_hal_pwr.c stm32f4xx_hal_pwr_ex.c stm32f4xx_hal_flash.c \
          stm32f4xx_hal_flash_ex.c

C_SOURCES = $(wildcard Core/Src/*.c) $(addprefix $(HAL)/,$(HAL_SRC))
ASM_SOURCES = Core/Startup/startup_stm32f401xe.s

CPU   = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS  = -DUSE_HAL_DRIVER -DSTM32F401xE -DSIMULATE_SENSORS=$(SIM)
INCS  = -ICore/Inc \
        -I$(DRIVERS)/stm32f4xx_hal_driver/Inc \
        -I$(DRIVERS)/cmsis_device_f4/Include \
        -I$(DRIVERS)/cmsis_core/CMSIS/Core/Include

CFLAGS  = $(CPU) $(DEFS) $(INCS) -Os -g -Wall -Wextra -std=c11 \
          -ffunction-sections -fdata-sections -MMD -MP
# ST surucu dosyalarindaki zararsiz uyarilari gizle
$(BUILD)/stm32f4xx_hal%.o: CFLAGS += -Wno-unused-parameter
LDFLAGS = $(CPU) -TSTM32F401RETx_FLASH.ld --specs=nano.specs --specs=nosys.specs \
          -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--print-memory-usage

OBJS = $(addprefix $(BUILD)/,$(notdir $(C_SOURCES:.c=.o))) \
       $(addprefix $(BUILD)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) -c $(CFLAGS) $< -o $@
$(BUILD)/%.o: %.s | $(BUILD)
	$(AS) -c $(CPU) $< -o $@
$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@
$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@
$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary -S $< $@
$(BUILD):
	mkdir -p $@

test:
	$(MAKE) -C tests run

clean:
	rm -rf $(BUILD)
	$(MAKE) -C tests clean

-include $(wildcard $(BUILD)/*.d)
.PHONY: all test clean
