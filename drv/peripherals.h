/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */
/**
 * @file peripherals.h
 * @brief Nuvoton target hardware register and peripheral definition wrapper header.
 *
 * Provides the target-specific `<drv/peripherals.h>` entry point expected by yss OS
 * core headers and Nuvoton peripheral drivers. Includes Nuvoton's vendor umbrella header
 * `<NuMicro.h>` so all peripheral register structures, bitfield masks, and `IRQn_Type`
 * definitions for the selected NuMicro MCU/MPU family (M25x, M43x, M46x, M480, MA35H0)
 * are available through a single portable include.
 *
 * @note Replaces the legacy multi-vendor `yss/drv/peripheral.h` header, decoupling
 *       vendor device header selection into the target port repository (`yss-nuvoton`).
 * @author Yoon-Ki Hong
 */

#ifndef YSS_PERIPHERAL__H_
#define YSS_PERIPHERAL__H_

#include <NuMicro.h> ///< Nuvoton NuMicro device register, bitfield, and IRQ definitions

#endif

