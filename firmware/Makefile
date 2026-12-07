TARGET  := purple
BOARD   ?= stm32f411
BUILD   := build/board-$(BOARD)
CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJHEX  := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size

MCUFLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
PANEL_INVERT ?= 0
STATUS_LED_ACTIVE_LOW ?= 1
CFLAGS   := $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib \
            -ffunction-sections -fdata-sections -std=c11 -DPANEL_INVERT=$(PANEL_INVERT) \
            -DSTATUS_LED_ACTIVE_LOW=$(STATUS_LED_ACTIVE_LOW) \
            -Iinclude -Isrc
LDFLAGS  := $(MCUFLAGS) -T linker/$(BOARD).ld -nostartfiles -nostdlib -Wl,--gc-sections \
            -Wl,-Map=$(BUILD)/$(TARGET).map

SRCS := $(wildcard src/*.c) $(wildcard drivers/*.c) $(wildcard engine/*.c) $(wildcard apps/*.c)
OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))

.PHONY: all clean size test flags
all: $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex

flags:

$(BUILD)/.flags: flags
	@mkdir -p $(BUILD)
	@echo "$(CFLAGS)" > $@.tmp
	@if ! cmp -s $@ $@.tmp; then mv $@.tmp $@; else rm $@.tmp; fi

$(BUILD)/%.o: %.c $(BUILD)/.flags
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS) linker/stm32f411.ld
	$(CC) $(LDFLAGS) $(OBJS) -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	$(SIZE) $<

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJHEX) -O ihex $< $@

size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

test:
	cd tests && $(MAKE) -f Makefile.host run

.PHONY: ledtest pinprobe allpins uartblink fresh
ledtest: $(BUILD)/ledtest.bin

pinprobe: $(BUILD)/pinprobe.bin

allpins: $(BUILD)/allpins.bin

uartblink: $(BUILD)/uartblink.bin

fresh: $(BUILD)/fresh.bin

$(BUILD)/ledtest.bin: ledtest/ledtest.c src/startup.c linker/$(BOARD).ld
	@mkdir -p $(BUILD)
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -Iinclude -c ledtest/ledtest.c -o $(BUILD)/ledtest_app.o
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -Iinclude -c src/startup.c -o $(BUILD)/ledtest_start.o
	$(CC) $(LDFLAGS) $(BUILD)/ledtest_start.o $(BUILD)/ledtest_app.o -o $(BUILD)/ledtest.elf
	$(OBJCOPY) -O binary $(BUILD)/ledtest.elf $@

$(BUILD)/pinprobe.bin: ledtest/pinprobe.c src/startup.c linker/$(BOARD).ld
	@mkdir -p $(BUILD)
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -Iinclude -c ledtest/pinprobe.c -o $(BUILD)/pinprobe_app.o
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -Iinclude -c src/startup.c -o $(BUILD)/pinprobe_start.o
	$(CC) $(LDFLAGS) $(BUILD)/pinprobe_start.o $(BUILD)/pinprobe_app.o -o $(BUILD)/pinprobe.elf
	$(OBJCOPY) -O binary $(BUILD)/pinprobe.elf $@

$(BUILD)/allpins.bin: ledtest/allpins.c src/startup.c linker/$(BOARD).ld
	@mkdir -p $(BUILD)
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -Iinclude -c ledtest/allpins.c -o $(BUILD)/allpins_app.o
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -Iinclude -c src/startup.c -o $(BUILD)/allpins_start.o
	$(CC) $(LDFLAGS) $(BUILD)/allpins_start.o $(BUILD)/allpins_app.o -o $(BUILD)/allpins.elf
	$(OBJCOPY) -O binary $(BUILD)/allpins.elf $@

$(BUILD)/uartblink.bin: ledtest/uartblink.c src/startup.c linker/$(BOARD).ld
	@mkdir -p $(BUILD)
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -Iinclude -c ledtest/uartblink.c -o $(BUILD)/uartblink_app.o
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -Iinclude -c src/startup.c -o $(BUILD)/uartblink_start.o
	$(CC) $(LDFLAGS) $(BUILD)/uartblink_start.o $(BUILD)/uartblink_app.o -o $(BUILD)/uartblink.elf
	$(OBJCOPY) -O binary $(BUILD)/uartblink.elf $@

$(BUILD)/fresh.bin: fresh/fresh.c linker/$(BOARD).ld
	@mkdir -p $(BUILD)
	$(CC) $(MCUFLAGS) -O2 -Wall -Wextra -Werror -ffreestanding -nostdlib -std=c11 -c fresh/fresh.c -o $(BUILD)/fresh_app.o
	$(CC) $(LDFLAGS) $(BUILD)/fresh_app.o -o $(BUILD)/fresh.elf
	$(OBJCOPY) -O binary $(BUILD)/fresh.elf $@

clean:
	rm -rf $(BUILD)

dfu: $(BUILD)/$(TARGET).bin
	dfu-util -a 0 -D $(BUILD)/$(TARGET).bin --dfuse-address 0x08000000

dfu-ledtest: $(BUILD)/ledtest.bin
	dfu-util -a 0 -D $(BUILD)/ledtest.bin --dfuse-address 0x08000000

release-artifacts: all ledtest pinprobe allpins uartblink fresh
	@mkdir -p ../release
	cp $(BUILD)/$(TARGET).bin ../release/$(TARGET)-$(BOARD).bin
	cp $(BUILD)/$(TARGET).hex ../release/$(TARGET)-$(BOARD).hex
	cp $(BUILD)/$(TARGET).elf ../release/$(TARGET)-$(BOARD).elf
	cp $(BUILD)/ledtest.bin ../release/diagnostics/ledtest-$(BOARD).bin
	cp $(BUILD)/pinprobe.bin ../release/diagnostics/pinprobe-$(BOARD).bin
	cp $(BUILD)/allpins.bin ../release/diagnostics/allpins-$(BOARD).bin
	cp $(BUILD)/uartblink.bin ../release/diagnostics/uartblink-$(BOARD).bin
	cp $(BUILD)/fresh.bin ../release/diagnostics/fresh-$(BOARD).bin
