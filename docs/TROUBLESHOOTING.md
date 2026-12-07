# Troubleshooting: board appears dead / LED not blinking

Symptom: after flashing, the PC13 status LED does not blink and the display
stays dark. Work through this list in order.

## 0. Verify power

- With USB plugged in, is the board's always-on PWR LED lit?
- PWR LED dark = bad cable (charge-only), bad port, or no power. Try another
  cable/port first. Nothing else matters until this LED is on.

## 1. Verify DFU mode is entered correctly

1. Set BOOT0 jumper to **1** (toward VDD side).
2. Press RESET (or unplug/replug USB).
3. Run:

       dfu-util -l

- **Nothing listed** on Windows: install a WinUSB driver for the DFU device
  with [Zadig](https://zadig.akeo.ie/) (Options > List All Devices, pick
  "STM32 BOOTLOADER", driver WinUSB, Replace).
- **Nothing listed** on Linux: run with `sudo` or add a udev rule.
- Board not in DFU at all: BOOT0 must be **1 before** RESET, not after.

## 2. Flash the correct file

    dfu-util -a 0 -D purple-stm32f401.bin -v --dfuse-address 0x08000000

On DfuSe bootloaders (all STM32F4 ROM bootloaders) the `--dfuse-address
0x08000000` option is **required** for raw .bin files. Without it dfu-util
aborts with "Only DfuSe file version 1.1a is supported" and nothing is
written - the most common cause of an apparently dead board. Always `-a 0`
(alt 0 = Internal Flash).

Then:

1. Put BOOT0 back to **0**.
2. Do a full power cycle (unplug and replug USB), not just RESET.

- If you flashed while BOOT0 stayed at 1, the ROM bootloader runs again after
  reset and the app never starts - this looks exactly like a dead board.

## 3. Boot stage blinks

The firmware reports its boot progress on the PC13 LED using pure busy-wait
timing (no PLL, no SysTick, no interrupts needed for any stage):

| Pattern | Meaning |
|---|---|
| 3 short blinks | code is executing (HSI, before any clock/interrupt setup) |
| + 1 long blink | clock + SysTick init passed |
| + 2 quick blinks | display initialized and backlight on |
| + 1 quick blink | splash done, SD attempted, entering menu |
| steady heartbeat (~4 Hz) | kernel running, menu on screen |

Where the pattern stops is where the boot hangs:

- stops before 3 blinks: flash/execution problem - go to section 4
- stops after 3 blinks: clock init hang
- stops after the long blink: LCD/SPI path
- stops after the 2 quick blinks: splash/storage/gui
- all stages pass but no heartbeat: kernel loop blocked

## 4. Prove the flash landed: read it back

In DFU mode (BOOT0=1), read the flash back and compare checksums:

    dfu-util -a 0 -U readback.bin --dfuse-address 0x08000000
    head -c 20496 readback.bin | shasum -a 256   # macOS/Linux

Compare against the `purple-<board>.bin` sha256 in `release/README.md`.
- **Identical** -> the flash really contains the firmware; if the LED still
  shows nothing at BOOT0=0, the problem is hardware or BOOT0 - recheck.
- **Different / read fails** -> the download never landed (RDP lock, wrong
  alt interface). Retry with `-v` and watch for errors.

## 5. Check the chip marking

The firmware targets **STM32F401CCU6** or **STM32F411CEU6**. Flashing a
firmware built for the wrong board hard-faults at boot (stack pointer outside
the chip's SRAM) - dark LED, dark display, nothing runs. Read the marking on
the largest black chip and use the matching file from `release/`. Remarked
clone chips exist; if the marking matches but nothing runs, compare a flash
read-back checksum (section 4) to rule out fake silicon.

## 6. Last-resort bring-up firmware

`make fresh` (in `firmware/`) builds a single-file diagnostic that blinks
PC13 three times, then cycles the display red/green/blue/white forever. It
uses no PLL, no interrupts and no drivers - if it works, the board is fine.

## 7. Display dark with backlight on

Backlight glowing but no pixels ever appear means the panel is not receiving
or accepting SPI data. The LED keeps blinking (code runs) - the problem is
between the MCU and the panel:

1. **Swap SDA and SCK** - the single most common mistake. SDA (MOSI) must be
   on PA7, SCK on PA5. If swapped, the screen stays uniformly dark.
2. **RST wire** - if the panel RST is not on PB0 (or floating/low), the panel
   is held in reset: dark screen, backlight on. Test: connect panel RST
   directly to 3.3V - if colors appear, the RST wire/pin was wrong.
3. **CS wire** - must be on PA4, not floating. A floating CS ignores all data.
4. **Panel VCC** - must be 3.3V (not 5V/VIN). Backlight can glow even when the
   panel logic is unpowered.
5. **DC wire** - must be on PB1. DC stuck low makes everything be parsed as
   commands instead of pixel data.
