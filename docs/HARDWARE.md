# Hardware wiring — WeAct Purple STM32F411CEU6

MCU: **STM32F411CEU6** (512 KB flash / 128 KB SRAM) or **STM32F401CCU6** (256 KB flash /
64 KB RAM). Cortex-M4 @ 48 MHz, 3.3 V only. Build with `make BOARD=stm32f401` for the
F401 - the linker script places the stack inside the correct SRAM size.

## ST7735 1.8" TFT (SPI1)

| Display pin | MCU pin | Note |
|-------------|---------|------|
| VCC | 3.3V | |
| GND | GND | |
| CS  | PA4  | |
| RESET | PB0 | |
| A0/DC | PB1 | 0 = command, 1 = data |
| SDA/MOSI | PA7 | SPI1 |
| SCK  | PA5 | SPI1 |
| LED/BL | PB2 | high = on |

Matches the common 8-pin ST7735 module wiring (CS/RST/DC/SDA/SCK/LED + power);
the display has no MISO line, so PA6 stays free for the SD card.

## Status LED (PC13)

PC13 drives the board's onboard LED (or an external LED to 3.3V through a
resistor). It is active-low by default (onboard LED sinks current) and blinks
as a heartbeat: one toggle every ~264 ms while the firmware runs.

If your LED is wired active-high (pin -> resistor -> LED -> GND), build with:

    make STATUS_LED_ACTIVE_LOW=0

## SD card (shared SPI1, separate CS)

| SD pin | MCU pin |
|--------|---------|
| CS   | PB6 |
| SCK  | PA5 |
| MOSI | PA7 |
| MISO | PA6 |
| VDD  | 3.3V (add 10 uF bulk cap) |
| GND  | GND |

Add 10 k pull-up on MISO if the bus errors when the LCD is unpowered.

## 4 buttons (active low, to GND, internal pull-ups)

| Button | MCU pin |
|--------|---------|
| UP   | PB12 |
| DOWN | PB13 |
| OK   | PB14 |
| BACK | PB15 |

## Headers reserved for modules (v2)

- IR send: PA8 (TIM1_CH1 PWM), IR receive: PA0 (EXTI0)
- NRF24/CC1101 (SPI2): SCK PB13*, MISO PB14*, MOSI PB15*, CS PB12*, CE PA1, IRQ PC7
  (move buttons off PB12-PB15 in that phase)
- Buzzer: PB4 (TIM3_CH1)
- UART CLI: USART2 PA2=TX, PA3=RX, 115200 8N1

* Conflicts resolved in the M6 hardware rev; buttons migrate to PC13-PC15 + PA0/PA1 free pins.

## Display verification

The init sequence lives in `firmware/drivers/st7735_init.h` as a checkable table
(`tests/test_lcd` validates it on the host: portrait MADCTL (MV bit clear),
RGB565 COLMOD, >=120ms SWRESET/SLPOUT delays, DISPON last).

MADCTL is 0x00 (portrait): the framebuffer is 128 wide x 160 tall, streamed
column-of-rows x-fastest. If your panel shows a transposed image, the MADCTL MV
bit was set by an older build - rebuild.

Some ST7735 variants (e.g. black-tab B panels) need inverted colors. If white
shows as black and vice versa, build with:

    make PANEL_INVERT=1

This sends INVON (0x21) after the init sequence.

## On-device self test

Run TEST from the main menu. It walks through:

1. RAM - 4 KB pattern test (0x00/0xFF/0xAA/0x55/0xC3 + address pattern)
2. DISPLAY - full-screen checkerboard (visually confirms every pixel block)
3. SD - remounts the card and counts root entries
4. BUTTONS - press each of UP/DOWN/OK/BACK; boxes fill in as they register

OK advances steps, BACK exits.
