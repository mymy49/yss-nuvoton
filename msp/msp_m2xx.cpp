/*
 * Copyright (c) 2024 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file msp_m2xx.cpp
 * @brief MCU Support Package (MSP) system/peripheral clock configuration for Nuvoton M2xx.
 */


#if defined(__M25x_FAMILY)

#include <drv/peripherals.h>
#include <config.h>
#include <instance.h>

#if defined(__M251_SUBFAMILY)
#define FBDIV_VALUE		(24)
#define EADC_MAX_CLK	(14000000)
#endif

/**
 * @details Configures the Nuvoton M2xx system and peripheral clock tree at early startup:
 *          1. Selects either external HXT (`HXT_CLOCK_FREQ`) or internal HIRC/4 as the PLL input clock.
 *          2. Enables the PLL and switches `HCLK` to PLL with PCLK0/PCLK1 prescalers.
 *          3. Configures UART0 ~ UART3 clock sources to PLL, EADC clock frequency below `EADC_MAX_CLK`,
 *             and TIMER0 ~ TIMER3 clock sources to their respective APB clocks (`PCLK0`/`PCLK1`).
 * @see Clock::enablePll(), Clock::setHclkClockSource(), Clock::setUart0ClockSource(),
 *      Clock::setAdcClockFrequency(), Clock::setTimer0ClockSource()
 * @todo None.
 * @bug None.
 */
void __WEAK initializeSystem(void)
{
	uint32_t clk;

	// Enable External High-Speed Crystal clock (HXT) if configured; otherwise use HIRC/4 (12 MHz)
#if defined(HXT_CLOCK_FREQ)
	clock.enableHxt(HXT_CLOCK_FREQ);
	clk = HXT_CLOCK_FREQ;
#else
	clk = clock.getHircFrequency() / 4;
#endif

	// Configure and enable PLL from the selected reference clock
	clock.enablePll
	(
#if defined(HXT_CLOCK_FREQ)
		Clock::PLL_SRC_HXT,
#else
		Clock::PLL_SRC_HIRC,
#endif
		clk / 4000000,
		FBDIV_VALUE,
		1
	);

	// Switch HCLK to PLL (HCLK/1) with PCLK0 = HCLK/2 and PCLK1 = HCLK/2
	clock.setHclkClockSource(Clock::HCLK_SRC_PLL, 0, 1, 1); 

	// Change clock source of UART0, UART1, UART2, and UART3 to PLL
	clock.setUart0ClockSource(Clock::UART_CLK_SRC_PLL);
	clock.setUart1ClockSource(Clock::UART_CLK_SRC_PLL);
	clock.setUart2ClockSource(Clock::UART_CLK_SRC_PLL);
	clock.setUart3ClockSource(Clock::UART_CLK_SRC_PLL);

	// Change EADC clock frequency below the maximum operating frequency
	clock.setAdcClockFrequency(EADC_MAX_CLK);

	// Change clock source of TIMER0, TIMER1, TIMER2, and TIMER3 to PCLK
	clock.setTimer0ClockSource(Clock::TIMER_CLK_SRC_PCLK0);
	clock.setTimer1ClockSource(Clock::TIMER_CLK_SRC_PCLK0);
	clock.setTimer2ClockSource(Clock::TIMER_CLK_SRC_PCLK1);
	clock.setTimer3ClockSource(Clock::TIMER_CLK_SRC_PCLK1);

	// Optional: Change clock source of SPI0 and SPI1 to PLL
	clock.setSpi0ClockSource(Clock::SPI_CLK_SRC_PLL);
	clock.setSpi1ClockSource(Clock::SPI_CLK_SRC_PLL);
}

void initializeDma(void)
{
	// DMA1
	dmaChannel1.enableClock();
	dmaChannel1.initialize();
	dmaChannel1.enableInterrupt();
}

extern "C"
{
	void SystemCoreClockUpdate(void)
	{

	}
}

#if defined(HXT_CLOCK_FREQ) && (HXT_CLOCK_FREQ % 4000000) != 0
#error "The crystal frequency must be a multiple of 4MHz."
#endif

#endif

