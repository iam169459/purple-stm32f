# purple-stm32f

A Flipper Zero-style handheld multi-tool on the WeAct Purple **STM32F411CEU6** board:
1.8" ST7735 TFT, 4 buttons, SD card with user-run plugin scripts.

```
 4 buttons  --->  input driver ---> events ---> kernel (app stack) ---> apps
 ST7735 LCD  <---  gui (1bpp fb)  <-------------------------/
 SD (SPI)    <---  fat16/32 reader ---> files app + .dfp plugin VM
```

- Architecture + roadmap: [docs/PLAN.md](docs/PLAN.md)
- Wiring/pinout: [docs/HARDWARE.md](docs/HARDWARE.md)
- UI screenshots (host-rendered from the real framebuffer code): [docs/screenshots/](docs/screenshots/)

## Build

```sh
sudo apt install gcc-arm-none-eabi
cd firmware && make                     # STM32F411CEU6
cd firmware && make BOARD=stm32f401     # STM32F401CCU6
# firmware/build/board-<board>/purple.bin
```

Flashing a build for the wrong board hard-faults at boot (the F411 stack sits
outside the F401's 64K RAM) - match your chip's marking.

If the panel shows inverted colors (common on black-tab ST7735 variants):

```sh
cd firmware && make clean && make PANEL_INVERT=1
```

After flashing, run **TEST** from the main menu to verify RAM, display,
SD card and all 4 buttons on-device.

Host-side plugin VM tests + screen previews (renders the real GUI code to PNG):

```sh
cd firmware/tests && make -f Makefile.host run
cc -std=c11 -I. -Itools/preview tools/preview.c engine/gui.c engine/ui.c \
   engine/font.c engine/icons.c -o tools/preview/preview
cd tools/preview && ./preview
```

Full bring-up debugging: [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md)

## LED blink test (isolate flash vs hardware)

If the board seems dead after flashing, build and flash the minimal test
firmware - it only toggles PC13 with a busy-wait loop (no clock, interrupt or
display code at all):

```
cd firmware && make ledtest                 # f411
cd firmware && make BOARD=stm32f401 ledtest # f401
# flash build/board-<board>/ledtest.bin via DFU, BOOT0 back to 0, RESET
```

- LED blinks ~2 Hz: flashing works, the main firmware is the problem - re-flash
  the latest `release/purple.bin` and report what `dfu-util` prints.
- LED stays dark: flash `make pinprobe` (toggles PC13 + the display pins) or
  `make allpins` (toggles every pin of A/B/C, no PLL/interrupts) the same way.
  If nothing on the board changes at all, see docs/TROUBLESHOOTING.md section 3c
  (BOOT0 stuck in the bootloader is the most common cause) and verify the chip
  marking on the largest black chip.

## Games (built-in, no SD card needed)

The firmware ships with three games in the main menu - they work even with the
SD card lost or removed:

- **DINO** - endless runner. UP to jump the cacti, speed ramps up, OK retries.
- **SNAKE** - grid snake. OK turns clockwise, UP/DOWN set vertical direction.
- **PONG** - first to 5 vs the CPU. UP/DOWN move the paddle.

## Flash

DFU (no ST-Link needed): hold **BOOT0**, press **RESET**, release BOOT0 - the
WeAct board's built-in bootloader appears as a USB DFU device. Then:

```
dfu-util -a 0 -D firmware/build/board-<board>/purple.bin --dfuse-address 0x08000000
# BOOT0 back to 0, then RESET to boot the firmware
```

`--dfuse-address` is required: the ST ROM bootloader is a DfuSe device and
refuses raw binaries without it (dfu-util errors with "Only DfuSe file
version 1.1a is supported").

ST-Link alternative: `st-flash write firmware/build/purple.bin 0x8000000`

## Plugins

Drop `.dfp` text scripts on the SD card (see `firmware/sd/` for working examples:
`hello`, `blink`, `wave`, `banner`, `rain`, `bounce`, `pulse`), open FILES, press OK:

```
label top
backlight 1
delay 100
backlight 0
delay 400
goto top
```

Commands: `clear`, `text x y "s"`, `pixel x y`, `rect x0 y0 x1 y1`, `line x1 y1 x2 y2`,
`flush`, `delay ms`, `backlight 0|1`, `gpio_write Pn v`, `gpio_read Pn`,
`if $r == n goto label`, `label name`, `goto name`, `end`.
