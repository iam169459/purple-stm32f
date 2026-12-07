# Troubleshooting: board appears dead / LED not blinking

Symptom: after DFU flashing, the PC13 status LED does not blink (neither the
3-blink boot burst nor the `ledtest.bin` heartbeat), display dark, backlight
dark. Work through this list in order.

## 0. Verify power

- With USB plugged in, is the board's always-on PWR LED lit (red/green)?
- PWR LED dark = bad cable (charge-only), bad port, or no power. Try another
  cable/port first. Nothing else matters until this LED is on.

## 1. Verify DFU mode is entered correctly

1. Set BOOT0 jumper to **1** (toward VDD side).
2. Press RESET (or unplug/replug USB).
3. Run:

       dfu-util -l

Expected output contains:

    Found DFU: [0483:df11] ver=2200, dev=0x0411, ...
    alt=0, @Internal Flash /0x08000000/04*016Ka,242*01Kg
    alt=1, @Option Bytes ...
    alt=2, ... (system memory on some bootloader versions)

- **Nothing listed** on Windows: install a WinUSB driver for the DFU device
  with [Zadig](https://zadig.akeo.ie/) (Options > List All Devices, pick
  "STM32 BOOTLOADER", driver WinUSB, Replace).
- **Nothing listed** on Linux: run with `sudo` or add a udev rule
  (`SUBSYSTEM=="usb", ATTRS{idVendor}=="0483", ATTRS{idProduct}=="df11", MODE="0666"`).
- Board not in DFU at all: BOOT0 must be **1 before** RESET, not after.

## 2. Verify the download actually lands

    dfu-util -a 0 -D ledtest.bin -v --dfuse-address 0x08000000

Expect `File contains 484 bytes` and `Download to device ... done`, with no
error lines.

On DfuSe bootloaders (all STM32F4 ROM bootloaders) the `--dfuse-address
0x08000000` option is **required** for raw .bin files. Without it dfu-util
aborts with "Only DfuSe file version 1.1a is supported" and nothing is
written - the most common cause of an apparently dead board. Then:

1. Put BOOT0 back to **0**.
2. Press RESET (a full unplug/replug is even safer).

- If you flashed while BOOT0 stayed at 1, the ROM bootloader runs again after
  reset and the app never starts - this looks exactly like a dead board.
- If `dfu-util` selected the wrong alt interface (`-a 1` or higher), the write
  went to option/system memory instead of flash. Always `-a 0`.

## 2b. Prove the flash landed: read it back

After a successful download, read the flash back through DFU and compare:

    dfu-util -a 0 -U readback.bin --dfuse-address 0x08000000
    fc /b ledtest.bin readback.bin        (Windows)
    cmp ledtest.bin readback.bin          (Linux/mac)

- **Identical** -> the flash really contains the firmware. If the LED still
  does not blink after BOOT0=0 + RESET, the problem is hardware (LED pin,
  board variant) - report the chip marking and board name.
- **Different / read fails** -> the download never landed (RDP lock, wrong
  alt interface, fake/failing flash). Try again with `-v` and watch for
  errors during erase/write.

## 2. Boot stage blinks (full purple firmware)

The full firmware reports its boot progress on the status LED using pure
busy-wait timing (no PLL, no SysTick, no interrupts needed for any stage):

| Pattern | Meaning |
|---|---|
| 3 short blinks | code is executing (HSI, before any clock/interrupt setup) |
| + 1 long blink | clock + SysTick init passed |
| + 2 quick blinks | display initialized and backlight on |
| + 1 quick blink | splash done, SD attempted, entering menu |
| steady heartbeat (~4 Hz) | kernel running, menu on screen |

Where the pattern stops is where the boot hangs:

- stops before 3 blinks: flash/execution problem - see 3c-1
- stops after 3 blinks: clock init hang
- stops after the long blink: LCD/SPI path
- stops after the 2 quick blinks: splash/storage/gui
- all stages pass but no heartbeat: kernel loop blocked

## 3. ledtest.bin decision tree

`make ledtest` builds a 484-byte firmware that only toggles PC13 with a
busy-wait loop (no clock, interrupt, or display code - nothing that can hang).

| Result | Meaning | Next step |
|---|---|---|
| LED blinks ~2 Hz | flashing works, board works | re-flash latest `release/purple-<board>.bin` |
| LED dark, steps 0-2 all pass | status LED is not on PC13 on this board, or board fault | flash `pinprobe-<board>.bin` (next section) |
| `dfu-util` sees no device | DFU mode / driver / cable issue | step 1 |

## 3b. pinprobe.bin - prove the CPU runs without assuming the LED pin

`make pinprobe` builds a firmware that toggles PC13 **and** PB2 (display
backlight), PB0/PB1 (RST/DC), PA4 (CS) and PA0 at ~2 Hz. Flash it the same
way as ledtest:

    dfu-util -a 0 -D pinprobe-<board>.bin -v --dfuse-address 0x08000000

Then BOOT0=0, power cycle, and watch:

- **Display backlight wire flickers** (or any LED on those pins): the CPU is
  provably running your code. The PC13 LED is simply not the board's user
  LED (or is absent) - proceed to display bring-up; the firmware is fine.
- **Nothing on any pin changes**: code is not running despite a successful
  download and read-back. Verify the chip marking on the largest black chip
  (must read STM32F401CCU6 or STM32F411CEU6) - remarked/fake chips exist.

## 3c. allpins.bin - last-resort bring-up firmware

`make allpins` builds a firmware that configures **every** GPIO pin of
ports A, B and C as push-pull output (except PA13/PA14 = SWD) and toggles
all of them at ~2 Hz. It runs on HSI 16 MHz with no PLL, no SysTick and no
interrupts, so it removes every clock/peripheral assumption. If ANY led,
wire, or the display backlight is connected to any pin, it flickers.

    dfu-util -a 0 -D allpins-<board>.bin -v --dfuse-address 0x08000000

Then BOOT0=0 and a full power cycle (unplug and replug USB). Watch the whole
board. If nothing on the board changes at all while `dfu-util -l` shows a DFU
device at the same time, the board is still in the bootloader: BOOT0 is
effectively high at reset (jumper missing/misplaced, or BOOT0 net pulled up).
User code has never run in that case - which also explains why every
earlier test looked dead.

### 3c-1. Prove what is in flash right now (checksum read-back)

Set BOOT0=1, power cycle (the DFU device must appear in `dfu-util -l`), then:

    dfu-util -a 0 -U dump.bin --dfuse-address 0x08000000
    head -c 612 dump.bin | shasum -a 256

Compare against the sha256 of `allpins-stm32f401.bin` in `release/README.md`
(currently `6c5be3fc...`). If it matches, the board you are reading contains
our firmware byte-for-byte - and since `dfu-util -l` shows nothing at
BOOT0=0, that same board must be executing it. At that point a silent board
means the observation path (LED / backlight / display) is the problem, not
the firmware.

If `dfu-util -l` shows NO device even at BOOT0=1, the board is not
responding at all anymore: check power, the NRST pin (a wire accidentally
resting on NRST holds the chip in reset - no DFU, no blink), and that you
are connected to the same board you are watching.

## 3d. uartblink.bin - prove execution through a serial terminal

`make uartblink` = allpins (every pin toggling) PLUS continuous `PURPLE`
lines on USART2 PA2 at 115200 8N1. If you have a USB-UART adapter
(TX of adapter goes to PA2, GND to GND - adapter RX is its input):

    screen /dev/tty.usbserial-* 115200

`PURPLE` scrolling = execution proven with zero reliance on LEDs or the
display. Exit screen with Ctrl-A then K.

## 3e. fresh.bin - from-scratch display bring-up

`make fresh` builds a single self-contained file (`fresh/fresh.c`) with no
dependency on any driver, startup code or kernel: raw register writes only,
HSI 16 MHz (no PLL), no interrupts. It blinks the PC13 LED 3 times at boot,
then cycles the whole display red -> green -> blue -> white forever, toggling
PC13 on every color change.

    dfu-util -a 0 -D fresh-<board>.bin -v --dfuse-address 0x08000000

Then BOOT0=0, full power cycle, and watch for at least 5 seconds (each fill
takes under a second at 2 MHz SPI).

- **3 boot blinks, then color cycling**: everything works; move on to the
  full firmware.
- **3 boot blinks, dark display**: the CPU runs, the display wiring or panel
  variant is wrong - check every wire, try `INVOFF` vs `INVON`, try swapping
  BL to 3.3 V directly.
- **No boot blinks**: code is not executing at all - back to section 3c-1
  (checksum read-back) and check NRST/BOOT0/who is being watched.

## 4. Verify the files you downloaded

sha256 checksums of the release artifacts are in `release/README.md`.
A truncated or HTML-instead-of-binary download will not run.

## 5. Read protection (rare)

If the board was previously locked with RDP, DFU shows the device but flash
reads/writes fail. `dfu-util` will error during download. Unlock requires an
ST-Link (`STM32_Programmer_CLI -c port=swd -rdu`) - with DFU alone this cannot
be fixed from the firmware side.

## 6. Wrong MCU variant

This firmware targets the **STM32F411CEU6** (default) or **STM32F401CCU6**
(`make BOARD=stm32f401`). Check the marking on the largest chip:

- F411 firmware on an F401 board: hard-faults instantly (stack at 0x20020000
  is outside the F401's 64K SRAM) - dark LED, dark display, nothing runs.
  Flash `release/purple-stm32f401.bin` instead.
- F401/F103/other variants are not covered by the default build - report the
  exact chip marking.
