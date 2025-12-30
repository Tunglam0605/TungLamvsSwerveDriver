# SWERVE_CORE
[![platform](https://img.shields.io/badge/platform-STM32F4-blue)](https://www.st.com/en/microcontrollers-microprocessors/stm32f4-series.html)
[![rtos](https://img.shields.io/badge/rtos-FreeRTOS-green)](https://www.freertos.org/)
[![toolchain](https://img.shields.io/badge/toolchain-Keil%20uVision-lightgrey)](https://www.keil.com/)
[![lang](https://img.shields.io/badge/lang-C-informational)](https://en.wikipedia.org/wiki/C_(programming_language))

STM32F407 firmware for a swerve/omni robot. The code reads a PS2 controller, computes motion states, sends UART motor frames, and drives PWM actuators under FreeRTOS.

## Contents
- Overview
- Features
- Runtime Flow
- Tasks
- Data Path
- Project Layout
- Build
- Configuration Knobs
- Licenses

## Overview
The project targets STM32F407 and is built with Keil uVision. It uses STM32 HAL, CMSIS, and FreeRTOS. Core control logic lives in `Core/Src/main.c`, while TungLam* modules encapsulate motor frame building and omni control math.

## Features
- PS2 gamepad input (bit-bang SPI style).
- Swerve and omni drive modes.
- UART motor frames with DMA.
- PWM control for intake/lift/shooter actuators.
- FreeRTOS task-based scheduling.

## Runtime Flow
1. `main.c` initializes HAL, clocks, peripherals, and user modules.
2. FreeRTOS starts three tasks:
   - `readPS2`: polls controller and updates joystick/button state.
   - `TX`: transmits motor speed frames (UART DMA) and refreshes sensor state.
   - `StartTask03`: runs the motion state machine and updates swerve angles.
3. EXTI callback `HAL_GPIO_EXTI_Callback` latches the optical sensor.

## Tasks
| Task | Priority | Purpose |
|------|----------|---------|
| `readPS2` | High | Read PS2 inputs and update control state. |
| `TX` | Normal | Send motor frames over UART DMA. |
| `StartTask03` | Normal | Update motion state and swerve angles. |

## Data Path
```
PS2 input
  -> Joystick() / Buttun()
  -> Dichuyen() state machine
     -> motorTx (speed/dir) + swerve targets
        -> Prepare_Data() -> UART DMA
        -> TUNGLAM_TXtoF4() -> UART
  -> PWM actuators (intake/lift/shooter)
```

## Project Layout
```
Core/
  Inc/          Headers for app and middleware bindings
  Src/          Application logic (main, PS2, TungLam*)
Drivers/        STM32 HAL + CMSIS
Middlewares/    FreeRTOS sources
MDK-ARM/        Keil uVision project files
SWERVE_CORE.ioc CubeMX configuration
```

## Build
- Open `MDK-ARM/SWERVE_CORE.uvprojx` in Keil uVision.
- CubeMX configuration is stored in `SWERVE_CORE.ioc`.

## Configuration Knobs
These live in `Core/Src/main.c` and are intended to be tuned:
- `motorSpeedControlUartSwerve` ramp settings.
- `updateInterval` and `angleIncrement` for swerve angle transitions.
- `Tocdo1` / `Tocdo2` for shooter speeds.

## Licenses
ST HAL, CMSIS, and FreeRTOS license files live under `Drivers/` and `Middlewares/`.
