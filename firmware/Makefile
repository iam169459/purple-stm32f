TARGET  := purple
BUILD   := build
CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size

MCUFLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
CFLAGS   := $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib \
            -ffunction-sections -fdata-sections -std=c11 \
            -Iinclude -Isrc
LDFLAGS  := $(MCUFLAGS) -T linker/stm32f411.ld -nostartfiles -nostdlib -Wl,--gc-sections \
            -Wl,-Map=$(BUILD)/$(TARGET).map

SRCS := $(wildcard src/*.c) $(wildcard drivers/*.c) $(wildcard engine/*.c) $(wildcard apps/*.c)
OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))

.PHONY: all clean size test
all: $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS) linker/stm32f411.ld
	$(CC) $(LDFLAGS) $(OBJS) -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	$(SIZE) $<

size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

test:
	cd tests && $(MAKE) -f Makefile.host run

clean:
	rm -rf $(BUILD)
