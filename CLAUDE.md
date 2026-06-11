# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

STM32F103C8T6 (Cortex-M3) embedded firmware for a **rain-sensing wiper system**. Reads a rain sensor via ADC, displays values on a 0.96" I2C OLED, and drives a 28BYJ-48 stepper motor at variable speeds based on rain intensity. Source files contain Chinese comments (GBK/GB2312 encoding).

## Build System

- **IDE**: Keil MDK uVision 5 (project file: `USER/STM32_CGMCU.uvprojx`)
- **Compiler**: ARMCC v5.06 update 6 (build 750)
- **Preprocessor define**: `USE_STDPERIPH_DRIVER`
- **Target device**: STM32F103C8 (64KB Flash at 0x08000000, 20KB RAM at 0x20000000)
- **Clock**: HSE 8MHz → PLL → 72MHz SYSCLK
- **Output**: `USER/Objects/STM32_CGMCU.hex` (Intel HEX format)

### Building

Open `USER/STM32_CGMCU.uvprojx` in Keil uVision 5 and use **Project → Build Target** (F7). There is no CLI build tool in this repo — the Keil IDE is required.

The linker scatter file (`USER/Objects/STM32_CGMCU.sct`) and `.map` file are generated in `USER/Objects/` and `USER/Listings/` respectively.

## Architecture

### Layer Stack (bottom-up)

```
CORE (CMSIS + startup)
  ↓
STM32F10x_FWLib (ST Peripheral Library v3.5.0)
  ↓
SYSTEM (delay, usart, adc, sys — board-level abstractions)
  ↓
HARDWARE (device drivers: LED, OLED, RAIN sensor, STEPMOTOR)
  ↓
USER (main.c, interrupt handlers, system clock config)
```

### Directory Map

| Directory | Purpose |
|-----------|---------|
| `CORE/` | CMSIS Cortex-M3 core support (`core_cm3.c/h`) + startup assembly (`startup_stm32f10x_md.s`) |
| `STM32F10x_FWLib/inc/` | STM32 Standard Peripheral Library headers (all modules) |
| `STM32F10x_FWLib/src/` | Peripheral driver implementations; only the compiled subset (adc, gpio, rcc, tim, usart, misc) is in the build |
| `SYSTEM/delay/` | SysTick-based `delay_ms()` / `delay_us()` — must call `delay_init(72)` with SYSCLK MHz first |
| `SYSTEM/sys/` | System support utilities |
| `SYSTEM/usart/` | USART1 config + `printf()` redirect via `fputc()` |
| `SYSTEM/adc/` | ADC1 wrapper (`ADCx_Init()`, `ADC_GetValue()`) |
| `HARDWARE/LED/` | On-board LED (PC13) — toggle/on/off |
| `HARDWARE/OLED/` | 0.96" SSD1306 OLED via software I2C (PB12=SDA, PB13=SCL) — character, Chinese, bitmap, geometry |
| `HARDWARE/RAIN/` | Rain sensor — ADC mode on PA0 (ADC1 Ch0, averaged 10×) or digital mode on PB1; returns `4095 - adc_value` |
| `HARDWARE/STEPMOTOR/` | 28BYJ-48 stepper on PA1-PA4, driven by TIM2 interrupt. Supports 8-beat/4-beat-1phase/4-beat-2phase modes, angle-based moves, non-blocking `MOTOR_IsBusy()` |
| `USER/` | `main.c` (application loop), `stm32f10x_conf.h` (library config), `stm32f10x_it.c/h` (ISR stubs), `system_stm32f10x.c/h` (clock init) |
| `NET/` | **Reference code — not compiled.** Contains MQTT client, OneNET cloud SDK, ESP8266 driver, cJSON parser |
| `OBJ/` | (empty, appears unused by current build) |
| `USER/Objects/` | Build artifacts: `.o`, `.axf`, `.hex`, `.sct` |
| `USER/Listings/` | Linker map and listing files |

### Key Pin Assignments

| Peripheral | Pin | Alt Function |
|-----------|-----|-------------|
| LED | PC13 | GPIO out |
| OLED SDA | PB12 | GPIO (software I2C) |
| OLED SCL | PB13 | GPIO (software I2C) |
| Rain sensor (analog) | PA0 | ADC1 Channel 0 |
| Rain sensor (digital) | PB1 | GPIO in (pull-up) |
| Stepper motor phases A-D | PA1-PA4 | GPIO out (push-pull) |
| USART1 TX/RX | PA9/PA10 | AF push-pull / floating input |

### Main Application Flow (`main.c`)

1. `SystemInit()` — configures 72MHz clock from HSE
2. `delay_init(72)` — calibrates SysTick
3. Initialize LED, Rain sensor (ADC), Stepper motor, USART1 (printf), OLED
4. Display title ("雨量:") on OLED
5. **Loop (every 100ms):**
   - Toggle LED
   - Read `RAIN_GetData()` (averaged ADC, inverted: `4095 - adc`)
   - Print to USART1, display numeric value on OLED
   - If motor not busy, trigger a 90° wiper sweep:
     - value < 800 → slow speed (3000μs/step)
     - 800 ≤ value < 2000 → medium (1500μs/step)
     - value ≥ 2000 → fast (800μs/step)
     - Alternates direction each sweep

### Stepper Motor Details

- Uses TIM2 in up-counting mode (1μs tick: 72MHz / 72 prescaler), with update interrupt for phase sequencing
- Phase table supports 3 modes: 8-beat (4096 steps/rev), 4-beat-1phase (2048 steps/rev), 4-beat-2phase (2048 steps/rev)
- `MOTOR_MoveAngle()` converts degrees to steps via `steps = angle / (360.0 / steps_per_rev)`
- Motor pins are active-low (`Bit_RESET` = energized)
- `MOTOR_IsBusy()` returns 0 when sweep completes (TIM ISR sets `busy = 0`)

### Interrupt Usage

- **SysTick**: Used by the `delay_*` subsystem (not for an RTOS tick)
- **TIM2**: Drives stepper motor phase sequencing (priority: preemption=1, sub=1)
- All fault handlers (`HardFault`, `MemManage`, `BusFault`, `UsageFault`) trap to infinite loops

## Important Conventions

- **Type aliases**: `u8`/`u16`/`u32` are used throughout (from `stm32f10x.h`/`sys.h`), **not** `uint8_t`/`uint16_t`/`uint32_t` — except in `stepmotor.c` which uses stdint types internally. `u8` = `uint8_t`, `u16` = `uint16_t`, `u32` = `uint32_t`.
- **`printf()`** works over USART1 via the `fputc()` redirect in `usart.c` — no extra init needed beyond `USART1_Config()`.
- **Chinese font data**: `oledfont.h` contains the Chinese character dot-matrix arrays. `OLED_ShowChinese()` indexes into these by `num` parameter.
- **ADC averaging**: `RAIN_READ_TIMES` (default 10) controls how many ADC samples are averaged per read.
- The `MODE` macro in `rain.h` (set to 1) selects analog ADC mode; set to 0 for digital DO mode.

## NET Subsystem (Reference Only)

The `NET/` directory contains a complete but **uncompiled** IoT connectivity stack:

- `cJSON/` — JSON parser (standard cJSON library)
- `MQTT/` — MQTT client library for China Mobile OneNET platform (EDP protocol)
- `onenet/` — OneNET authentication (HMAC-SHA1, Base64) and protocol helpers
- `device/` — ESP8266 WiFi module AT-command driver

To integrate these into the build, add source files to the Keil project groups and add include paths (`..\NET\CJSON`, `..\NET\MQTT`, `..\NET\onenet\inc`, `..\NET\device\inc`) to C/C++ preprocessor settings.
