# PURPLE release artifacts

Build both boards with `make release-artifacts` (f411) and
`make BOARD=stm32f401 release-artifacts`.

## Which file for which board?

Read the marking on the largest chip on your board:

- **STM32F411CEU6** (512K flash / 128K RAM) → `*-stm32f411.*`
- **STM32F401CCU6** (256K flash / 64K RAM) → `*-stm32f401.*`

Flashing a firmware built for the wrong board hard-faults at boot (stack
outside the chip's SRAM) - dark LED, dark display, nothing runs.

## Files per board

- `purple-<board>.bin` - raw flash image: `dfu-util -a 0 -D purple-<board>.bin`
  or `st-flash write purple-<board>.bin 0x8000000`
- `purple-<board>.hex` - Intel HEX for alternate flashers
- `purple-<board>.elf` - ELF with symbols for debugging
- `ledtest-<board>.bin` - minimal PC13 blink test (see docs/TROUBLESHOOTING.md)
- `pinprobe-<board>.bin` - toggles PC13 + PB2 (display BL) + PB0/PB1/PA4/PA0;
  if the display backlight wire flickers, the CPU is provably running
- `allpins-<board>.bin` - last-resort bring-up firmware: toggles every GPIO
  pin of ports A/B/C (except SWD) with no PLL/interrupts (see docs/TROUBLESHOOTING.md)
- `uartblink-<board>.bin` - allpins + continuous `PURPLE` lines on USART2 PA2
  at 115200 8N1: proves execution through a serial terminal
- `fresh-<board>.bin` - from-scratch bring-up firmware: 3 PC13 boot blinks,
  then the display cycles red/green/blue/white forever (see docs/TROUBLESHOOTING.md)

Apps: FILES, GPIO, DINO, SNAKE, PONG, TEST (hardware self-test), ABOUT.
Built-in games run without an SD card; `.dfp` plugins run from SD.
If panel colors are inverted, rebuild with `make PANEL_INVERT=1`.

## Checksums (sha256)

```
5018da2288a5d709f7200986569404f6147c51638b164056c19b953c2f98b62b  ledtest-stm32f401.bin
51b4c16e909e76985bcf17ae7c1f10f591a8b23f58b29c38c3c5b8fa01084e66  pinprobe-stm32f401.bin
6c5be3fcb566f6ce844df4e6c56cad003567aa2bea9f3933efa9fbcc14b1494a  allpins-stm32f401.bin
c72d431cc2e5dfb63bf2cdadb9ae2e5ce6651f6aad69b75f076b2fac9ecfe249  uartblink-stm32f401.bin
e5deadffd0536e193b5db9f6f47899c40f3668bfd3f16b6562ed005dd775a1fb  fresh-stm32f401.bin
e0d7bea0a46f928f6f1253826871040753ad61896abe3706b1e8f31aece93567  ledtest-stm32f411.bin
cfee543cf34f6f6d508b8ea6f5c32ba3ac39cf9e36fe88b3252f30ae363ba935  pinprobe-stm32f411.bin
23740db9d3181bfb59c8d3d4f46ca7083c34fefcdb4dfa42d6800489a183a6c3  allpins-stm32f411.bin
185cdd57933561fbbb5c32aaa35051ca4827d6c8029508edd1804745d3cc0b22  uartblink-stm32f411.bin
0d32a8d9bf466cfe0d8f1a7cc27530c182f713b91f317c4323430aeb8fb32854  fresh-stm32f411.bin
d894281cd370b61482f1ac7381d34d1e9daf19362e5c096eb5f2757b24132c3b  purple-stm32f401.bin
d488010c8ecd7fa621df803026c04f79fb4ac4f0d41f100591fa5a2beb85351a  purple-stm32f411.bin
4905472588097b167844b01bb8289c26e15855a74f6b37fc06a8192892b2c2ee  purple-stm32f401.hex
9c55d5b03803257a81b7bab1f106adaea94045066136022ae321cb8ce87692c5  purple-stm32f411.hex
a2611a5f912d8e863337f1d6ffedab627c60826be4222b6a4c0ed3c46d5a79d8  purple-stm32f401.elf
71455b5e4728af7f4753bdf47f45443d8aca8abcf055281021fb6f10a5fa7bed  purple-stm32f411.elf
```
