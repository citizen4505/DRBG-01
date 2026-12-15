# Makefile – překlad firmwaru DRBG-01 pro STM32F103C8T6
#
#   make          přeložit → build/drbg01.elf, .bin, .hex
#   make flash    nahrát do čipu přes ST-Link (program st-flash)
#   make clean    smazat build/
#
# Potřeba: arm-none-eabi-gcc, st-flash (Ubuntu: sudo apt install gcc-arm-none-eabi stlink-tools)

NAZEV   = drbg01
BUILD   = build
ZDROJE  = $(wildcard src/*.c)
OBJEKTY = $(patsubst src/%.c,$(BUILD)/%.o,$(ZDROJE))

CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

CPU     = -mcpu=cortex-m3 -mthumb
CFLAGS  = $(CPU) -std=c11 -Os -g3 -Wall -Wextra \
          -ffunction-sections -fdata-sections -MMD -MP
LDFLAGS = $(CPU) -T stm32f103c8.ld -nostartfiles \
          --specs=nano.specs --specs=nosys.specs \
          -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(NAZEV).map

all: $(BUILD)/$(NAZEV).bin $(BUILD)/$(NAZEV).hex
	$(SIZE) $(BUILD)/$(NAZEV).elf

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(NAZEV).elf: $(OBJEKTY) stm32f103c8.ld
	$(CC) $(LDFLAGS) $(OBJEKTY) -o $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD):
	mkdir -p $(BUILD)

flash: $(BUILD)/$(NAZEV).bin
	st-flash --reset write $< 0x08000000

clean:
	rm -rf $(BUILD)

-include $(OBJEKTY:.o=.d)

.PHONY: all flash clean
