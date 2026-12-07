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
cd firmware && make
# firmware/build/purple.bin
```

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
dfu-util -a 0 -D firmware/build/purple.bin
# then press RESET to boot the firmware
```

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
