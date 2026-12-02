# 8051 Computer System

An 8051-based computer I designed and built for ECEN 333 at UNL, Spring 2026. It has external RAM and ROM, an LCD, a seven-segment display, a real-time clock, a keypad, and an ESP8266 so the keypad can also be used from a phone.

<p align="center"><img src="images/board.jpg" width="700" alt="8051 computer board"></p>

## Monitor program

Written in C and compiled with SDCC. Addresses and data are entered in hex on the 4x4 keypad, with the * and # keys relabeled as F and E. From the menu you can:

- type freely on the LCD from the keypad
- dump a block of memory
- edit memory one byte at a time
- move a block of memory
- find a value
- count how many times a value appears in a range
- run a RAM check
- set up the serial port (baud rate, parity, data bits)
- show images sent from my STM32 camera board

| Menu | RAM check |
|---|---|
| ![Menu](images/monitor_menu.jpg) | ![RAM check](images/ram_check.jpeg) |

## Camera mode

This board is the receiving end of my [STM32 wireless imaging system](https://github.com/marshalljorgensen/stm32-wireless-imaging-system). An ESP-01S module receives the image over Wi-Fi and passes it to the 8051 over UART at 19200 baud. The 8051 waits for an `IMG` header, reads a 160 x 120 RGB565 image in 16 x 8 tiles, and draws it at 2x to fill the 320 x 240 LCD. The ESP-01S firmware was provided to me, so it isn't included.

## Hardware

4-layer board designed in KiCad, 235 x 170 mm. Peripherals are memory mapped: LCD at 0x4000, seven-segment display at 0x8000, ADC at 0xC000, and the RTC in I/O space. Address decoding is done in a GAL16V8 (`hardware/DecoderLogic.PLD`).

The schematic is in `hardware/schematic.pdf`, and there are block diagrams and layout images in `images/`.

## Building

The code uses the LCD driver (`lcdDriver.c/.h`) and font file that were provided in the course. I didn't write those, so they aren't included here.

```
sdcc -c lcdDriver.c
sdcc ecen433Example.c lcdDriver.rel
packihx ecen433Example.ihx > ecen433Example.hex
```

The file name `ecen433Example.c` comes from the course template. The monitor program in it is mine.
