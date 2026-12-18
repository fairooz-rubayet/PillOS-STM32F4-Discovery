# PillOS for STM32F4-Discovery

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)
![Platform: STM32F407](https://img.shields.io/badge/Platform-STM32F407VG-blue.svg)
![Language: C11](https://img.shields.io/badge/Language-C11-orange.svg)
![Kernel: preemptive round-robin](https://img.shields.io/badge/Kernel-preemptive%20round--robin-green.svg)

**PillOS on the STM32F407G-Discovery (STM32F407VG, Cortex-M4F @ 168 MHz).**
Flash it with the onboard ST-LINK (or any SWD probe), open a serial
terminal, and the board boots into a mini computer: preemptive kernel,
interactive shell, heartbeat LED, optional OLED dashboard.

This is one port in the PillOS family — the kernel/shell core is shared
with the [Blue Pill (F103)](https://github.com/fairooz-rubayet/PillOS) port;
only the board layer (clocks, GPIO, USART, startup/linker) differs.
See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for how it works.

```
[boot] PillOS 1.0.0 starting
[boot] core clock: 168 MHz
[boot] UART1 console ready (115200 baud, 8N1)
[boot] kernel ready (1 ms tick, 10 ms time slice)
[boot] shell task created
[boot] led task created (PD12 LD4, blinking)
[boot] no OLED found (optional - continuing without)
[boot] oled task created
[boot] 4 tasks ready - starting scheduler

   ____  _ _ _    ___  ____   ___
  |  _ \ (_) | |  / _ \/ ___| / _ \
  | |_) | | | | | | | \___ \| | | |
  |  __/ | | | |_| |_| |___) | |_| |
  |_|    |_|_|_|  \___/|____/ \___/

PillOS 1.0.0 - tiny OS for STM32F407VG (STM32F4-Discovery) (Cortex-M4F @ 168 MHz)
Type 'help' for commands.

pill>
```

## Features

- **Preemptive round-robin kernel** for Cortex-M3/M4: SysTick slices,
  `PendSV` context switches on PSP, blocking delays, yield.
- **Interactive UART shell** with backspace editing, Tab completion,
  arrow-key history, and commands: `help about version info tasks mem
  uptime led echo calc clear oled reboot`.
- **Demo tasks:** Discovery LD4 (PD12) heartbeat LED and an SSD1306 OLED
  dashboard over bit-banged I2C (PB6/PB7). No display? Driver probes and
  idles quietly.
- **Static everything**: fixed task table, 12 KiB bump stack pool with
  `0xA5A5A5A5` paint for stack high-water marks (`tasks` command).
- **Zero vendor dependencies**: no CMSIS/STM32Cube. GNU Arm toolchain only.
  Compiled soft-float on purpose (no FPU frames in the switch path).

### Size (measured on the reference build)

| Region | Used | Total | |
|---|---|---|---|
| Flash | 18,572 B | 1 MiB | 1.8% |
| RAM | 14,748 B | 192 KiB | 7.5% (incl. the 12 KiB stack-pool reservation) |

## Hardware & wiring

| Part | Notes |
|---|---|
| STM32F4-Discovery (STM32F407VG) | or any F407VG board; 512K F407VE works with a linker tweak (see below) |
| USB-TTL adapter (3.3 V) | console on PA9/PA10 — see note |
| SSD1306 OLED 128×64 (optional) | I2C, addr `0x3C` |

**Console:** PillOS uses USART1 on **PA9 (TX) / PA10 (RX)** with any
USB-TTL adapter (3.3 V logic, GND common). The Discovery's onboard
ST-LINK virtual COM port is wired to a different USART on most revisions,
so PA9/PA10 + a cheap USB-TTL dongle is the reliable path — same pins for
every F407 variant.

**Flashing:** onboard ST-LINK (SWD) — the board's USB connector just
works: `tools\flash.ps1` (Windows) or `make flash` (OpenOCD
`stm32f4x.cfg`). DFU works too (BOOT0=1) with STM32CubeProgrammer.

**OLED (optional):** VCC→3.3 V, GND→GND, SCL→PB6, SDA→PB7.

## Quick start

1. Toolchain: `winget install Arm.GnuArmEmbeddedToolchain` (Windows),
   `sudo apt install gcc-arm-none-eabi make` (Linux),
   `brew install --cask gcc-arm-embedded` (macOS). Or skip building —
   grab `PillOS.bin`/`.hex` from the
   [latest GitHub Release](../../releases).
2. Build: `python tools/build.py`, `make`, or
   `cmake -S . -B build && cmake --build build` → `build/PillOS.{elf,bin,hex}`.
3. Flash via ST-LINK: `powershell .\tools\flash.ps1` (target `stm32f4x`).
4. Serial terminal at **115200 8N1**, reset, type `help`.

Try: `calc (2+3)*4-10/3`, `led blink 200`, `tasks`, `info`, Tab-completion
after typing `he`+Tab, up-arrow for history.

## Configuration

All tunables in [`firmware/config.h`](firmware/config.h): tick, slice,
task/stack limits, baud, OLED/LED toggles, chip identity strings.

**512K F407VE?** Change `LENGTH = 1024K` → `512K` in
[`firmware/stm32f407.ld`](firmware/stm32f407.ld). PillOS needs ~19 KiB.

## Project structure

```
firmware/
├── config.h            tunables + chip identity
├── main.c              boot: clocks → UART → tasks → scheduler
├── kernel.c/.h         scheduling policy (shared with other ports)
├── port.c/.h           Cortex-M PendSV/SysTick port (shared for M3/M4)
├── board.c/.h          168 MHz PLL clocks, PD12 LED, newlib stubs
├── uart.c/.h           USART1 console (PA9/PA10), RX ring, printf
├── shell.c/.h          interactive shell + commands
├── calc.c/.h           portable integer evaluator (host-tested)
├── ringbuf.h           portable SPSC ring buffer (host-tested)
├── apps.c/.h           LED task + OLED dashboard task
├── oled.c/.h           SSD1306 driver + 3×5 font
├── i2c_bitbang.c/.h    software I2C on PB6/PB7
├── stm32f407_regs.h    minimal F4 register map (no CMSIS)
├── startup_stm32f407.c vector table (padded to IRQ81), reset, faults
└── stm32f407.ld        linker script (1 MiB / 192 KiB)
tests/host_test.c       PC tests (52 checks: calc + ringbuf)
docs/ARCHITECTURE.md    kernel internals + how to extend
```

## Limitations (honest list)

- No heap/filesystem/networking in the kernel — static by design.
  printf (newlib-nano) may `_sbrk` a little; capped in `board.c`.
- Shell owns the console; other tasks printing can interleave lines.
- Tasks that return are parked forever (static kernel simplification).
- CCMRAM (64 KiB @ `0x10000000`) unused; soft-float build (FPU unused).

## Testing

```sh
gcc -std=c11 -Wall -Wextra -I firmware tests/host_test.c firmware/calc.c -o host_test
./host_test    # 52 checks
```

## License

MIT — see [LICENSE](LICENSE).
