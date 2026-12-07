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

- `purple-<board>.bin` - **the firmware**. Raw flash image:
  `dfu-util -a 0 -D purple-<board>.bin --dfuse-address 0x08000000`
- `purple-<board>.hex` - Intel HEX for alternate flashers
- `purple-<board>.elf` - ELF with symbols for debugging

Everything else lives in `diagnostics/` and is only for hardware debugging
(see docs/TROUBLESHOOTING.md):

- `diagnostics/ledtest-<board>.bin` - minimal PC13 blink test
- `diagnostics/pinprobe-<board>.bin` - toggles PC13 + PB2 (display BL) + PB0/PB1/PA4/PA0;
  if the display backlight wire flickers, the CPU is provably running
- `diagnostics/allpins-<board>.bin` - last-resort bring-up firmware: toggles every GPIO
  pin of ports A/B/C (except SWD) with no PLL/interrupts
- `diagnostics/uartblink-<board>.bin` - allpins + continuous `PURPLE` lines on USART2 PA2
  at 115200 8N1: proves execution through a serial terminal
- `diagnostics/fresh-<board>.bin` - from-scratch bring-up firmware: 3 PC13 boot blinks,
  then the display cycles red/green/blue/white forever

Apps: FILES, GPIO, DINO, SNAKE, PONG, TEST (hardware self-test), ABOUT.
Built-in games run without an SD card; `.dfp` plugins run from SD.
If panel colors are inverted, rebuild with `make PANEL_INVERT=1`.

## Checksums (sha256)

```
5018da2288a5d709f7200986569404f6147c51638b164056c19b953c2f98b62b  diagnostics/ledtest-stm32f401.bin
51b4c16e909e76985bcf17ae7c1f10f591a8b23f58b29c38c3c5b8fa01084e66  diagnostics/pinprobe-stm32f401.bin
6c5be3fcb566f6ce844df4e6c56cad003567aa2bea9f3933efa9fbcc14b1494a  diagnostics/allpins-stm32f401.bin
c72d431cc2e5dfb63bf2cdadb9ae2e5ce6651f6aad69b75f076b2fac9ecfe249  diagnostics/uartblink-stm32f401.bin
e5deadffd0536e193b5db9f6f47899c40f3668bfd3f16b6562ed005dd775a1fb  diagnostics/fresh-stm32f401.bin
e0d7bea0a46f928f6f1253826871040753ad61896abe3706b1e8f31aece93567  diagnostics/ledtest-stm32f411.bin
cfee543cf34f6f6d508b8ea6f5c32ba3ac39cf9e36fe88b3252f30ae363ba935  diagnostics/pinprobe-stm32f411.bin
23740db9d3181bfb59c8d3d4f46ca7083c34fefcdb4dfa42d6800489a183a6c3  diagnostics/allpins-stm32f411.bin
185cdd57933561fbbb5c32aaa35051ca4827d6c8029508edd1804745d3cc0b22  diagnostics/uartblink-stm32f411.bin
0d32a8d9bf466cfe0d8f1a7cc27530c182f713b91f317c4323430aeb8fb32854  diagnostics/fresh-stm32f411.bin
7f4e19587c27142b5c5d88869ee8dd3bfaf0a81241158699040cc190dae261e3  purple-stm32f401.bin
1af3dc502d8da950417bbf7c5607eeb964b30b24a99bc2e7b4e2d9e8bceb5854  purple-stm32f411.bin
46cc3b14b5ebafa12fa38c9c0932f7d700484b96b5c3d50472e2f5980da2a3c5  purple-stm32f401.hex
20771d15707af6734aa9bd9d35b5809adf618348b6b63e1e353026f7fe8b4b16  purple-stm32f411.hex
b852cb5f84bd991d4f8fc35f06973b9ba5b45bbaa58bef02475500e387de14a6  purple-stm32f401.elf
6e9704c23006b35851bdf79b58392a67c8b7e75bbeee3b9ad254418f20c5e1d1  purple-stm32f411.elf
```
