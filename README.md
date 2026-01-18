# Minimal RPM Edge Debug Firmware (TM4C123)

## What it does
- Configures **WTIMER1A** in **capture / edge-time / both edges** on **PC6 (WT1CCP0)**.
- ISR logs each capture event into a **lock-free ring buffer** (single producer ISR, single consumer main).
- Main loop runs at **500 Hz** (SysTick) and drains up to N events per tick, sending **CSV lines over UART0**:

`t_ticks,edge,level,flags,ovf_count\r\n`

Where:
- `t_ticks`: WTIMER1 TAR timestamp (ticks)
- `edge`: 1=RISE, 0=FALL considered as `edge = level_high` (level read *after* capture)
- `level`: GPIO level (0/1)
- `flags`: reserved (0 for now)
- `ovf_count`: FIFO overflow counter

## Assumptions
- Timer tick is **40 MHz** (WTIMER1 clock derived from system clock / 2). If you use a different tick, keep the timestamp in ticks and convert offline.
- UART0 on PA0/PA1 at 115200-8N1.

## Files
- `main.c` : SysTick 500 Hz loop + drain FIFO + UART TX
- `uart0.c/.h` : minimal UART0 init + blocking transmit
- `rpm_dbg.c/.h` : ring buffer + ISR logger + drain formatter
- `wtimer1_capture.c/.h` : WTIMER1A capture init for PC6
- `startup` / vector table is **not** included; integrate with your CCS project startup (or TivaWare startup).

## Integration notes (CCS)
- Add these sources to a new CCS project targeting TM4C123GH6PM.
- Ensure your project already provides:
  - `ResetISR` / vector table
  - `SystemInit` (optional)
- Bind `WTimer1AIntHandler` symbol to the WTIMER1A interrupt vector.

Standalone project for debugging RPM measurement on TM4C123GH6PM.

## Features

- Captures both rising and falling edges
- Circular FIFO buffer (256 events)
- Microsecond timestamp precision
- CSV output via UART @ 115200 baud
- LED indicators for system status

## Hardware

- **TM4C123GH6PM** LaunchPad
- **PC6** - Hall/Optical sensor input
- **UART0** - Data transmission (USB)
- **LEDs** - Status indication

## Quick Start

1. **Build**: Right-click project → Build Project
2. **Flash**: Run → Debug
3. **Capture**: `cat /dev/ttyACM0 > rpm_data.csv`
4. **Analyze**: `python rpm_analyze_simple.py rpm_data.csv`

## Output Format

```csv
timestamp_us,edge,level,flags,overflow
1000000,1,1,0,0
1000500,0,0,0,0
```

## LED Status

- 🟢 Green: System ready
- 🔵 Blue: Capturing events (blinks every 1000 events)
- 🔴 Red: FIFO overflow (data loss)

## Author

Rogerio Lima - January 2026
