# Hardware wiring — WeAct Purple STM32F411CEU6

MCU: STM32F411CEU6 (Cortex-M4 @ 48 MHz v1, 512 KB flash, 128 KB SRAM), 3.3 V only.

## ST7735 1.8" TFT (SPI1)

| Display pin | MCU pin | Note |
|-------------|---------|------|
| VCC | 3.3V | |
| GND | GND | |
| CS  | PA4  | |
| RESET | PB1 | |
| A0/DC | PB0 | 0 = command, 1 = data |
| SDA/MOSI | PA7 | SPI1 |
| SCK  | PA5 | SPI1 |
| LED/BL | PB10 | high = on |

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
