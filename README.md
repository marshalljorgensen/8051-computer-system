# 8051-Based Computer System

A complete 8051 microcomputer I designed, built and programmed: a custom 4-layer PCB with external RAM and ROM, memory-mapped peripherals, and a C monitor program for inspecting and editing memory.

Built for ECEN 433 (Microprocessor System Design) at the University of Nebraska–Lincoln, Spring 2026. This is the project that got me hooked on embedded systems.

![Assembled PCB](images/pcb_assembled.jpeg)

## Features

- **Monitor program (C, SDCC)** with menu-driven commands:
  - **Dump:** display a block of memory
  - **Edit:** modify memory contents byte by byte
  - **Move:** copy a block of memory to a new location
  - **Find:** search memory for a value
  - **Count:** count occurrences of a value in a memory range
  - **RAM check:** test external RAM for faults
- **Peripherals:** LCD, seven-segment display, real-time clock and keypad, plus an ESP8266 for wireless keypad input from a phone
- **Address decoding** in a GAL16V8 (`hardware/DecoderLogic.PLD`) separating memory and I/O space

| Monitor menu | RAM check |
|---|---|
| ![Menu](images/monitor_menu.jpeg) | ![RAM check](images/ram_check.jpeg) |

## Hardware

- Custom 4-layer PCB designed in KiCad (235.5 × 170 mm)
- 8051-family microcontroller with external RAM and ROM
- Memory-mapped I/O: LCD (`0x4000`), seven-segment display (`0x8000`), ADC (`0xC000`), RTC (I/O space)

![PCB layout](images/pcb_layout.png)

Block diagrams: [hardware](images/block_diagram_hardware.png) · [software](images/block_diagram_software.png) · Schematic: [`hardware/schematic.pdf`](hardware/schematic.pdf)

## Repository layout

```
firmware/   Monitor program (ecen433Example.c/.h)
hardware/   KiCad schematic and PCB, GAL decoder logic, schematic PDF
images/     Board photos, layout renders, block diagrams
```

## Building

The firmware is compiled with [SDCC](https://sdcc.sourceforge.net/). It depends on an LCD driver (`lcdDriver.c/.h`) and font file provided by the course, which are **not** included in this repo because I didn't write them.

```
sdcc -c lcdDriver.c
sdcc ecen433Example.c lcdDriver.rel
packihx ecen433Example.ihx > ecen433Example.hex
```

The source file keeps its original course template name (`ecen433Example.c`); the monitor program and peripheral code inside it are my work.
