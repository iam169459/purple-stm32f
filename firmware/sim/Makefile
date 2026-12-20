CC ?= cc
CFLAGS := -Wall -Wextra -Werror -std=c11 -I.. -include ./sim_stm32.h
SRCS := sim_main.c sim_hw.c ../drivers/st7735.c ../engine/gui.c ../engine/font.c ../engine/ui.c ../engine/icons.c

purple-sim: $(SRCS) sim_stm32.h sim_hw.h
	$(CC) $(CFLAGS) $(SRCS) -o $@

test: purple-sim
	./purple-sim test

demo: purple-sim
	mkdir -p out
	./purple-sim demo out

clean:
	rm -f purple-sim
	rm -rf out

.PHONY: test demo clean
