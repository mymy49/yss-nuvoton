/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */
/**
 * @file mcu.h
 * @brief Target MCU architecture selection, capability macros, and core interrupt abstractions.
 *
 * Defines yss OS architecture, DMA channel count, core count, and low-level interrupt
 * controller macros based on the active Nuvoton MCU family macro defined in the project
 * build configuration:
 * - `__M480_FAMILY` / `__M4xx_FAMILY` (`__M43x_SUBFAMILY`, `__M46x_SUBFAMILY`):
 *   Cortex-M4 (`YSS__CORE_CM3_CM4_CM7_H_GENERIC`), runtime timer & dynamic DMA allocation
 *   (9 or 16 DMA channels, NVIC interrupt macros).
 * - `__M25x_FAMILY` (`__M251KG6AE__`, `__M251LG6AE__`, `__M251FC2AE__`, `__M251ZD2AE__`):
 *   Cortex-M23 (`YSS__CORE_CM23_H_GENERIC`), runtime timer & dynamic DMA allocation
 *   (5 or 8 DMA channels, NVIC interrupt macros).
 * - `__MA35H0_FAMILY`:
 *   Dual-core Cortex-A35 (`YSS__CORE_CA35_H_GENERIC`), 2 cores, 40 DMA channels,
 *   dynamic DMA allocation, and GIC/DAIF interrupt macros.
 * - Unrecognized target: defines `ERROR_MCU_NOT_ABLE`.
 *
 * @note Included by `<drv/Drv.h>` and yss OS core headers via `<drv/mcu.h>`.
 *       Specify the target MCU family/part macro in compiler flags (e.g., `-D__M25x_FAMILY`).
 * @author Yoon-Ki Hong
 */

#ifndef YSS_MCU__H_
#define YSS_MCU__H_

// Nuvoton M480 / M4xx family (ARM Cortex-M4)
#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
#define YSS__CORE_CM3_CM4_CM7_H_GENERIC ///< Select Cortex-M3/M4/M7 core abstraction
#define YSS__RUNTIME_SUPPORT            ///< Enable hardware-timer-backed runtime counters
#define YSS__DMA_ALLOCATION             ///< Enable dynamic PDMA channel allocation
#define YSS__CORE_COUNT		1           ///< Single-core MCU

#if defined(__M480_FAMILY) || defined(__M46x_SUBFAMILY)
#define YSS__NUM_OF_DMA_CH		16      ///< 16 PDMA channels on M480 / M46x
#elif defined(__M43x_SUBFAMILY)
#define YSS__NUM_OF_DMA_CH		9       ///< 9 PDMA channels on M43x
#endif

// Nuvoton M25x family (ARM Cortex-M23)
#elif defined(__M25x_FAMILY)
#define YSS__CORE_CM23_H_GENERIC        ///< Select Cortex-M23 core abstraction
#define YSS__RUNTIME_SUPPORT            ///< Enable hardware-timer-backed runtime counters
#define YSS__DMA_ALLOCATION             ///< Enable dynamic PDMA channel allocation
#define YSS__CORE_COUNT		1           ///< Single-core MCU

#if defined(__M251KG6AE__) || defined(__M251LG6AE__)
#define YSS__NUM_OF_DMA_CH		8       ///< 8 PDMA channels on M251KG6AE / M251LG6AE
#elif defined(__M251FC2AE__) || defined(__M251ZD2AE__)
#define YSS__NUM_OF_DMA_CH		5       ///< 5 PDMA channels on M251FC2AE / M251ZD2AE
#endif

// Nuvoton MA35H0 family (Dual ARM Cortex-A35, ARMv8-A)
#elif  defined(__MA35H0_FAMILY)
#define YSS__CORE_CA35_H_GENERIC        ///< Select Cortex-A35 (AArch64) core abstraction
#define YSS__CORE_COUNT			2       ///< Dual-core MPU
#define YSS__NUM_OF_DMA_CH		40      ///< 40 PDMA channels across PDMA controllers
#define YSS__DMA_ALLOCATION             ///< Enable dynamic PDMA channel allocation

#else

#define ERROR_MCU_NOT_ABLE              ///< Defined when no supported target MCU macro is set

#endif

// Core-specific global interrupt masking and IRQ controller abstraction macros
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC)
#define __getCoreInterruptStatus	__get_PRIMASK   ///< Read Cortex-M PRIMASK interrupt mask register
#define __setCoreInterruptStatus	__set_PRIMASK   ///< Write Cortex-M PRIMASK interrupt mask register
#define __enableInterrupt			NVIC_EnableIRQ  ///< Enable IRQ line in NVIC
#define __disableInterrupt			NVIC_DisableIRQ ///< Disable IRQ line in NVIC
#define __setInterruptPriority		NVIC_SetPriority///< Configure IRQ priority in NVIC
#elif defined(YSS__CORE_CA35_H_GENERIC)
#define __getCoreInterruptStatus	raw_read_daif   ///< Read AArch64 DAIF interrupt mask bits
#define __setCoreInterruptStatus	raw_write_daif  ///< Write AArch64 DAIF interrupt mask bits
#define __enableInterrupt			GIC_EnableIRQ   ///< Enable IRQ line in ARM GIC
#define __disableInterrupt			GIC_DisableIRQ  ///< Disable IRQ line in ARM GIC
#define __setInterruptPriority		GIC_SetPriority ///< Configure IRQ priority in ARM GIC
#endif

#endif
