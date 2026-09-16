# Multi-Purpose Theater Control System

**Authors:** Brandon Mayer, Renato Febbi
**Lab Section:** 61
**Project:** Project 1
**Created:** 4/2/2026 · **Due:** 4/12/2026 · **Last Modified:** 4/11/2026

## Overview

A finite-state-machine (FSM) based control system for a TM4C123GH6PM
(Tiva C) microcontroller that manages a theater's lighting and audio
setup. The system responds to two pushbuttons and an IR sensor to
cycle through house lights, music (visual) lighting, and speaker
(spotlight) modes.

## Hardware

**Inputs**
- `SW1` — Port F, Pin 4
- `SW2` — Port F, Pin 0
- IR Sensor — Port B, Pin 0

**Outputs** (Port C, pins 4–7)
| Pin | Function |
|-----|----------|
| PC4 | House LED |
| PC5 | Visual LED 1 |
| PC6 | Visual LED 2 |
| PC7 | Spotlight LED |

## Required Files

- `inc/` — TM4C123 register/hardware header files
- `driverlib/` — TivaWare driver library

## How It Works

The program is built around a table-driven FSM (`fsm[10]`), where each
state defines:
- `out` — the output bit pattern written to Port C
- `wait` — delay (ms) before the next input read
- `next[8]` — the next-state lookup table, indexed by a 3-bit input code

### Input Encoding

`Get_Input()` builds a 3-bit index from the current button flags and
IR sensor reading:

```
bit 2 = IR sensor active
bit 1 = SW1 (left switch) pressed
bit 0 = SW2 (right switch) pressed
```

This produces 8 possible input combinations (0–7), covering both
IR-inactive (0–3) and IR-active (4–7) cases. Button presses always take
priority over the IR sensor when both are present.

### States

| State | Value | Output |
|---|---|---|
| Off | 0 | All off |
| House | 1 | House LED |
| Music0 | 2 | Visual LED 1 |
| Music1 | 3 | Visual LED 2 |
| Music_House | 4 | House LED |
| Music_Speaker | 5 | House LED |
| Speaker0 | 6 | All off |
| Speaker1 | 7 | Spotlight LED |
| Speaker_Music | 8 | House LED |
| Speaker_House | 9 | House LED |

### Interrupts

`SW1`/`SW2` are configured to fire a falling-edge interrupt
(`button_control`), which sets global flags (`LsFlag`, `RsFlag`,
active-low) when a press is detected. The main loop reads and clears
these flags each cycle via `Get_Input()`.

## Main Loop

```c
while (1) {
    // Drive Port C outputs for the current state
    // Delay for the state's configured wait time
    // Read button/IR input
    // Transition to the next state
}
```

## Build Notes

- Target: TM4C123GH6PM (Tiva C Series LaunchPad)
- Clock: 16 MHz main oscillator (`SYSCTL_XTAL_16MHZ`)
- Built against TivaWare `driverlib`
