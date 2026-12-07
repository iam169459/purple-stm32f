# PURPLE v0.1.0 release artifacts

Built from this commit with `make` (arm-none-eabi-gcc, -O2, -Werror clean).

- `purple.bin` - raw flash image: `st-flash write purple.bin 0x8000000`
  or `dfu-util -a 0 -D purple.bin` (hold BOOT0, reset)
- `purple.hex` - Intel HEX for alternate flashers
- `purple.elf` - ELF with symbols for debugging

Apps: FILES, GPIO, DINO, SNAKE, PONG, TEST (hardware self-test), ABOUT.
Built-in games run without an SD card; `.dfp` plugins run from SD.
If panel colors are inverted, rebuild with `make PANEL_INVERT=1`.
