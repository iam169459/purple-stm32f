# PURPLE v0.1.0 release artifacts

Built from this commit with `make` (arm-none-eabi-gcc, -O2, -Werror clean).

- `purple.bin` - raw flash image: `st-flash write purple.bin 0x8000000`
  or `dfu-util -a 0 -D purple.bin` (hold BOOT0, reset)
- `purple.hex` - Intel HEX for alternate flashers
- `purple.elf` - ELF with symbols for debugging

Apps: FILES, GPIO, DINO, SNAKE, PONG, TEST (hardware self-test), ABOUT.
Built-in games run without an SD card; `.dfp` plugins run from SD.
If panel colors are inverted, rebuild with `make PANEL_INVERT=1`.

## Checksums (sha256)

```
91b0339b2f4acbfe17654a99a4b2a0e2b823e619791196e5d53cd73457dae1e4  purple.bin
e0d7bea0a46f928f6f1253826871040753ad61896abe3706b1e8f31aece93567  ledtest.bin
59ab6f443139a5c5c95a5dd02a8f423ccaeb738b5328cf2fcd4c4086f04e535e  purple.hex
309da90220edd6e2a48580946f71eec6416ea7ddc473bb2adf76b2d38207b4b0  purple.elf
```

`ledtest.bin` is the minimal PC13 blink test - see docs/TROUBLESHOOTING.md
if the board appears dead after flashing.
