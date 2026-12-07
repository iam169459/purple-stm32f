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
c414b0d281a9d3efede02cfa07ad503a8db3069c0d1de0e8eaa7cc789584fba4  purple-stm32f401.bin
91b0339b2f4acbfe17654a99a4b2a0e2b823e619791196e5d53cd73457dae1e4  purple-stm32f411.bin
8df0b2d3490ea57277df06493f0adb103f6aa648e1b8b886361f5e5a07c0a383  purple-stm32f401.hex
59ab6f443139a5c5c95a5dd02a8f423ccaeb738b5328cf2fcd4c4086f04e535e  purple-stm32f411.hex
b646b29f512be5187d791cf8e6c75e9b5c1e3127262af8f9aec395cf8c3964d7  purple-stm32f401.elf
309da90220edd6e2a48580946f71eec6416ea7ddc473bb2adf76b2d38207b4b0  purple-stm32f411.elf
```
