CC ?= cc
CFLAGS := -Wall -Wextra -Werror -std=c11 -I.. -include ./sim_stm32.h
SIM_CFLAGS := $(CFLAGS) -DSIMULATION -DSIM_KERNEL_ITERATIONS=300
FIRM_SRCS := sim_firmware_main.c sim_hw.c ../src/splash.c ../drivers/input.c ../drivers/led.c ../drivers/st7735.c ../engine/gui.c ../engine/font.c ../engine/icons.c ../engine/kernel.c ../engine/pluginvm.c ../engine/ui.c ../apps/about.c ../apps/dino.c ../apps/files.c ../apps/gpio.c ../apps/manifest.c ../apps/menu.c ../apps/pong.c ../apps/selftest.c ../apps/snake.c

main_sim.o: ../src/main.c
	$(CC) $(SIM_CFLAGS) -Dmain=firmware_main -c $< -o $@

purple-firmware-sim: $(FIRM_SRCS) main_sim.o sim_stm32.h sim_hw.h sim_firmware.h
	$(CC) $(SIM_CFLAGS) $(FIRM_SRCS) main_sim.o -o $@

run: purple-firmware-sim
	mkdir -p out
	./purple-firmware-sim

test: purple-firmware-sim
	mkdir -p out
	./purple-firmware-sim
	test -s out/firmware_boot.ppm
	test -s out/firmware_menu.ppm
	test -s out/firmware_files.ppm
	test -s out/firmware_final.ppm

clean:
	rm -f purple-firmware-sim main_sim.o
	rm -rf out

.PHONY: run test clean
