# PURPLE release artifacts

Build with `make release-artifacts` (f411) and
`make BOARD=stm32f401 release-artifacts` (f401) in `firmware/`.

## Which file for which board?

Read the marking on the largest chip on your board:

- **STM32F401CCU6** (256K flash / 64K RAM) -> `purple-stm32f401.*`
- **STM32F411CEU6** (512K flash / 128K RAM) -> `purple-stm32f411.*`

Flashing a firmware built for the wrong board hard-faults at boot (stack
outside the chip's SRAM) - dark LED, dark display, nothing runs.

## Files

- `purple-<board>.bin` - **the firmware**. Raw flash image:
  `dfu-util -a 0 -D purple-<board>.bin --dfuse-address 0x08000000`
- `purple-<board>.hex` - Intel HEX for alternate flashers
- `purple-<board>.elf` - ELF with symbols for debugging

Apps: FILES, GPIO, DINO, SNAKE, PONG, TEST (hardware self-test), ABOUT.
Built-in games run without an SD card; `.dfp` plugins run from SD.
If panel colors are inverted, rebuild with `make PANEL_INVERT=1`.

## Checksums (sha256)

```
7f4e19587c27142b5c5d88869ee8dd3bfaf0a81241158699040cc190dae261e3  purple-stm32f401.bin
1af3dc502d8da950417bbf7c5607eeb964b30b24a99bc2e7b4e2d9e8bceb5854  purple-stm32f411.bin
46cc3b14b5ebafa12fa38c9c0932f7d700484b96b5c3d50472e2f5980da2a3c5  purple-stm32f401.hex
20771d15707af6734aa9bd9d35b5809adf618348b6b63e1e353026f7fe8b4b16  purple-stm32f411.hex
b852cb5f84bd991d4f8fc35f06973b9ba5b45bbaa58bef02475500e387de14a6  purple-stm32f401.elf
6e9704c23006b35851bdf79b58392a67c8b7e75bbeee3b9ad254418f20c5e1d1  purple-stm32f411.elf
```
