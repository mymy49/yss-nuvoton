# yss-nuvoton

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](https://github.com/mymy49/yss-nuvoton/blob/main/LICENSE)
[![API Docs](https://img.shields.io/badge/Docs-Doxygen-blue.svg)](https://mymy49.github.io/yss-nuvoton/)
[![Core RTOS](https://img.shields.io/badge/Core-yss%20OS-informational.svg)](https://mymy49.github.io/yss/)
![Platform](https://img.shields.io/badge/MCU-Nuvoton%20M25x%20%7C%20M4xx%20%7C%20MA35H0-orange.svg)

**yss-nuvoton** is a companion Nuvoton NuMicro MCU/MPU target port package developed as part of the **yss OS** personal hobby project, providing concrete C++ peripheral drivers, MCU Support Packages (MSP), pre-configured global peripheral instances, USB device classes, and AArch64 startup/linker support across Nuvoton Cortex-M23, Cortex-M4, and Cortex-A35 families.

---

## Key Features & Module Overview

All peripheral drivers in `yss-nuvoton` derive from the hardware-independent base classes in the bundled [yss](https://github.com/mymy49/yss) RTOS submodule (`yss/drv/` and `yss/hal/`), inheriting automatic `Mutex`-based thread safety (`lock()` / `unlock()`) and uniform APIs.

### Nuvoton Peripheral Drivers (`drv/`)
| Category | Driver Classes & Modules |
|---|---|
| Core & System | `mcu.h` (target capability & core IRQ macros), `peripherals.h` (`NuMicro.h` wrapper), `NuvotonClock` (Cortex-M & Cortex-A35), `NuvotonGpio` (pin-mux definitions for M25x, M43x, M46x, MA35H0), `NuvotonDma` (PDMA + dynamic channel allocator + `memdma` + MA35H0 PDMA), `NuvotonFlash`, `NuvotonCrc`, `NuvotonWdt` |
| Serial & Bus | `NuvotonUart`, `NuvotonUuart` (USCI UART), `NuvotonSpi`, `NuvotonUspi` (USCI SPI), `NuvotonQuadspi`, `NuvotonI2c`, `NuvotonCanFd` |
| Networking & Audio | `NuvotonEmac` (Ethernet MAC), `NuvotonI2sInSpi` (I2S mode over SPI) |
| Storage & External Memory | `NuvotonSdh` (SD/SDHC host controller), `NuvotonHbi` (HyperBus Interface / HyperRAM) |
| Analog, Timers & PWM | `NuvotonEadc` (Enhanced ADC), `NuvotonTmr` (general timers + `runtime` / `delay` backends), `NuvotonBpwm`, `NuvotonEpwm`, `drv_pwm_nuvoton` |
| USB Device (`drv/` & `usb_class/`) | `drv_usbd_nuvoton.cpp`, `NuvotonCdc`, `NuvotonDualCdc`, `NuvotonAudio10` |

### MCU Support Packages & System Bring-Up (`msp/`, `core/`, `linker_script/`)
- **Clock & System Initialization** (`msp/`): Weak `initializeSystem()` implementations configuring HIRC/HXT oscillators, PLL multipliers, bus dividers, and peripheral clock sources:
  - `msp_m2xx.cpp` — Nuvoton M25x (Cortex-M23)
  - `msp_m4xx.cpp` — Nuvoton M43x / M46x / M480 (Cortex-M4)
  - `msp_ma35h0xx.cpp` — Nuvoton MA35H0 (dual-core Cortex-A35), including EL3 Stage-1 L1 MMU page tables and cache attributes
- **AArch64 Startup & Linker Scripts**: `core/ARM64_Startup.s`, `core/ARM64_crt0.s`, and `linker_script/MA35H04F764C.ld` / `MA35H04F764C_sram.ld`.
- **Pre-Wired Peripheral Instances** (`instance.h`, `instance/`): Ready-to-use global instances (`clock`, `nvic`, `flash`, `gpioA`–`gpioN`, `uart0`–`uart3`, `uuart0`, `spi0`–`spi1`, `uspi0`, `qspi0`, `i2c0`–`i2c1`, `canfd0`, `eadc`, `emac0`–`emac1`, `sdh0`, `hbi`, `timer0`–`timer3`, `bpwm0`–`bpwm1`, `usbd`, `wdt`, `crc`, `dmaChannel1`–`dmaChannel40`) enabled selectively through `config.h`.

---

## Repository Structure

```text
yss-nuvoton/
├── instance.h          # Global extern declarations for enabled Nuvoton peripheral instances
├── drv/                # Target mcu.h & peripherals.h, Nuvoton peripheral drivers & GPIO pin-mux maps
├── instance/           # Peripheral object instantiations, ISR vectors, DMA allocator, runtime/delay hooks
├── msp/                # MCU Support Packages (clock tree, PLL, MA35H0 MMU initialization)
├── usb_class/          # Nuvoton USB Device classes (CDC, DualCDC, Audio 1.0)
├── config/             # Reference project configuration templates (config_m251.h, config_m433.h, config_m483.h)
├── core/               # ARMv8-A (AArch64) startup and C runtime bootstrap assembly
├── linker_script/      # Linker scripts for MA35H0 targets
└── yss/                # Git submodule: portable yss OS kernel, scheduler, HAL, and base driver headers
```

---

## Development Environment & Supported Targets

### Supported Nuvoton MCU / MPU Families
| Family | CPU Core | Required Family Macro | DMA Channels | Pin-Mux Header | Reference Config |
|---|---|---|---|---|---|
| **M25x** (e.g., NuMaker-M251KG) | ARM Cortex-M23 | `__M25x_FAMILY`, `__M251_SUBFAMILY` | 5 or 8 | `drv/def_gpio_m25x.h` | `config/config_m251.h` |
| **M43x** (e.g., M433) | ARM Cortex-M4F | `__M4xx_FAMILY`, `__M43x_SUBFAMILY` | 9 | `drv/def_gpio_m43x.h` | `config/config_m433.h` |
| **M46x** | ARM Cortex-M4F | `__M4xx_FAMILY`, `__M46x_SUBFAMILY` | 16 | `drv/def_gpio_m46x.h` | — |
| **M480** (e.g., M483) | ARM Cortex-M4F | `__M480_FAMILY` | 16 | `drv/def_gpio_m46x.h` | `config/config_m483.h` |
| **MA35H0** | Dual ARM Cortex-A35 (ARMv8-A) | `__MA35H0_FAMILY` | 40 | `drv/def_gpio_ma35h0.h` | — |

### Toolchain & Dependencies
- **Compiler Toolchain**:
  - Cortex-M23 / Cortex-M4: `arm-none-eabi-g++` (C++11 or later)
  - Cortex-A35: `aarch64-none-elf-g++` (C++11 or later)
- **Primary IDE**: [Rowley CrossWorks for ARM](https://www.rowley.co.uk/arm/index.htm) on Ubuntu Linux.
- **Dependencies**:
  - [yss OS](https://github.com/mymy49/yss) core repository (included as the `yss/` submodule).
  - Vendor Nuvoton NuMicro CMSIS / device headers (`NuMicro.h`).

---

## Installation & Build

### 1. Clone with Submodules
Always clone recursively so the `yss/` core RTOS submodule is checked out alongside `yss-nuvoton`:

```bash
git clone --recursive https://github.com/mymy49/yss-nuvoton.git
```

If `yss-nuvoton` is already added inside an application repository (such as `NuMaker-M251KG_example`):

```bash
git submodule update --init --recursive
```

### 2. Project Integration & Configuration
1. **Include paths**: Add `yss-nuvoton/` (which provides `<drv/mcu.h>` and `<drv/peripherals.h>` required by `yss`), `yss-nuvoton/yss/`, your application's `inc/` directory (containing `config.h`), and the Nuvoton NuMicro device header paths to your compiler include flags.
2. **Preprocessor macros**: Define the matching target macros in your build system (for example, `-D__M25x_FAMILY -D__M251_SUBFAMILY -D__M251KG6AE__` on NuMaker-M251KG).
3. **Configuration header** (`config.h`): Copy a template from `config/` (e.g., `config/config_m251.h`) into your application's include directory and enable only the peripherals required by your board (`UART0_ENABLE`, `SPI0_ENABLE`, `I2C0_ENABLE`, `YSS_RUNTIME_TIMER`, `YSS_DELAY_TIMER`, etc.).
4. **Build & Flash**: Build the project in Rowley CrossWorks for ARM (or your target Makefile/CMake setup) and program the device via Nu-Link / SWD / J-Link.

---

## Quick Start Example

### 1. Minimal `config.h` Selection (NuMaker-M251KG)
```cpp
#define YSS_RUNTIME_TIMER   RUNTIME_TIMER0
#define YSS_DELAY_TIMER     RUNTIME_TIMER1
#define THREAD_GIVEN_CLOCK  20000
#define MAX_THREAD          16

#define UART0_ENABLE        true
```

### 2. Application Initialization & Peripheral Usage
```cpp
#include <yss.h>
#include <bsp.h>
#include <instance.h>
#include <yss/debug.h>
#include <util/runtime.h>

void initializeBoard(void)
{
    // Configure UART0 pins and initialize at 115200 bps
    gpioB.setAsAltFunc(12, Gpio::PB12_UART0_RXD);
    gpioB.setAsAltFunc(13, Gpio::PB13_UART0_TXD);

    const Uart::config_t uartConfig = {
        Uart::MODE_NORMAL,
        115200,
        Uart::STOP_1BIT,
        Uart::PARITY_NONE,
        false,      // Hardware flow control disabled
        nullptr,    // Allocate RX ring buffer dynamically
        256         // 256-byte RX ring buffer
    };

    uart0.enableClock();
    uart0.initialize(uartConfig);
    uart0.enableInterrupt();
}

int main(void)
{
    // 1. Initialize yss OS kernel, clocks (MSP), and runtime/delay timers
    initializeYss();

    // 2. Initialize board peripherals
    initializeBoard();

    // 3. Periodically report uptime to the SWD debug console
    while (1)
    {
        debug_printf("%d\r", (uint32_t)runtime::getMsec());
        thread::delay(100);
    }
}
```

---

## Documentation & References

- **yss-nuvoton Doxygen API Reference**: [https://mymy49.github.io/yss-nuvoton/](https://mymy49.github.io/yss-nuvoton/)
- **yss OS Core Doxygen API Reference**: [https://mymy49.github.io/yss/](https://mymy49.github.io/yss/)
- **yss OS Core Repository**: [https://github.com/mymy49/yss](https://github.com/mymy49/yss)
- **NuMaker-M251KG Example Repository**: [https://github.com/mymy49/NuMaker-M251KG_example](https://github.com/mymy49/NuMaker-M251KG_example)

---

## License & Author

- **Note**: yss-nuvoton is maintained as part of the yss OS personal hobby project and is provided "as is" under the terms of the MIT License.
- **License**: Released under the [MIT License](https://github.com/mymy49/yss-nuvoton/blob/main/LICENSE).
- **Author**: Yoon-Ki Hong (`@author Yoon-Ki Hong`)
