/*
 * Copyright (c) 2024 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY) || defined(__M25x_FAMILY)

#include <drv/NuvotonClock.h>
#include <yss/reg.h>
#include <drv/peripherals.h>

/**
 * @file drv_clock_nuvoton.cpp
 * @brief Clock controller target-specific driver source file for Nuvoton.
 */

#include <util/runtime.h>

#if defined(__M480_FAMILY)
#define MAX_HCLK_FREQ	192000000
#define MAX_PCLK0_FREQ	 96000000
#define MAX_PCLK1_FREQ	 96000000
#define HIRC_CLK_FREQ	 12000000
#define LIRC_CLK_FREQ	    10000
#define FVCO_MIN_FREQ	200000000
#define FVCO_MAX_FREQ	500000000
#define FOUT_MIN_FREQ	 50000000
#define FOUT_MAX_FREQ	500000000
#elif defined(__M46x_SUBFAMILY)
#define MAX_HCLK_FREQ	200000000
#define MAX_PCLK0_FREQ	100000000
#define MAX_PCLK1_FREQ	100000000
#define MIN_HXT_FREQ	  4000000
#define MAX_HXT_FREQ	 24000000
#define HIRC_CLK_FREQ	 12000000
#define LIRC_CLK_FREQ	    10000
#define FVCO_MIN_FREQ	200000000
#define FVCO_MAX_FREQ	500000000
#define FOUT_MIN_FREQ	 50000000
#define FOUT_MAX_FREQ	500000000
#elif defined(__M4xx_FAMILY)
#define MAX_HCLK_FREQ	144000000
#define MAX_PCLK0_FREQ	 72000000
#define MAX_PCLK1_FREQ	 72000000
#define MIN_HXT_FREQ	  4000000
#define MAX_HXT_FREQ	 24000000
#define HIRC_CLK_FREQ	 12000000
#define LIRC_CLK_FREQ	    10000
#define FVCO_MIN_FREQ	200000000
#define FVCO_MAX_FREQ	500000000
#define FOUT_MIN_FREQ	 50000000
#define FOUT_MAX_FREQ	500000000
#elif defined(__M251_SUBFAMILY)
#define MAX_HCLK_FREQ	 48000000
#define MAX_PCLK0_FREQ	 48000000
#define MAX_PCLK1_FREQ	 48000000
#define MIN_HXT_FREQ	  4000000
#define MAX_HXT_FREQ	 32000000
#define HIRC_CLK_FREQ	 48000000
#define LIRC_CLK_FREQ	    10000
#define FVCO_MIN_FREQ	 64000000
#define FVCO_MAX_FREQ	100000000
#define FOUT_MIN_FREQ	 16000000
#define FOUT_MAX_FREQ	100000000
#define ADC_MAX_FREQ	14000000
#define ADC_MIN_FREQ	4000000
#elif defined(__M25x_FAMILY)
#define MAX_HCLK_FREQ	 48000000
#define MAX_PCLK0_FREQ	 48000000
#define MAX_PCLK1_FREQ	 48000000
#define MIN_HXT_FREQ	  4000000
#define MAX_HXT_FREQ	 32000000
#define HIRC_CLK_FREQ	 48000000
#define LIRC_CLK_FREQ	    10000
#define FVCO_MIN_FREQ	 64000000
#define FVCO_MAX_FREQ	100000000
#define FOUT_MIN_FREQ	 16000000
#define FOUT_MAX_FREQ	100000000
#endif

#pragma GCC optimize("O1")

static uint32_t gHxtFreq __attribute__((section(".non_init")));

/**
 * @details Writes the three-step unlock key sequence (`0x59` -> `0x16` -> `0x88`) to `SYS->RLKTZS`
 *          to disable write protection on TrustZone Secure (TZS) system and clock registers.
 * @see Clock::lockSecure()
 * @todo None.
 * @bug 없음. (호출자는 시퀀스 실행 중 인터럽트 마스킹 등으로 다른 주소 쓰기가 끼어들지 않도록 보장해야 합니다.)
 */
void Clock::unlockSecure()
{
    SYS->REGLCTL = 0x59UL;
    SYS->REGLCTL = 0x16UL;
    SYS->REGLCTL = 0x88UL;
}

/**
 * @details Writes `0x00` to `SYS->RLKTZS` to re-enable write protection on TrustZone Secure (TZS)
 *          system and clock registers.
 * @see Clock::unlockSecure()
 * @todo None.
 * @bug 없음.
 */
void Clock::lockSecure()
{
    SYS->REGLCTL = 0x00UL;
}

error_t Clock::enableHxt(uint32_t hseHz)
{
	if(hseHz > MAX_HXT_FREQ || hseHz < MIN_HXT_FREQ)
		return error_t::OUT_OF_RANGE;

	gHxtFreq = hseHz;
	
	// Configure PF.2 and PF.3 pins as inputs for HXT.
	PF->MODE &= ~(GPIO_MODE_MODE2_Msk | GPIO_MODE_MODE3_Msk);	
	
	// Register Unlock sequence
	unlockSecure();

#if defined(__M251_SUBFAMILY)
	// HXT Gain Settings
	CLK->PWRCTL &= ~CLK_PWRCTL_HXTGAIN_Msk;
	if(hseHz <= 4000000)
		CLK->HXTFSEL |= CLK_HXTFSEL_HXTFSEL_Msk;
	else if(hseHz <= 8000000)
	{
		CLK->HXTFSEL |= CLK_HXTFSEL_HXTFSEL_Msk;
		CLK->PWRCTL |= 1 << CLK_PWRCTL_HXTGAIN_Pos;
	}
	else if(hseHz <= 12000000)
	{
		CLK->HXTFSEL |= CLK_HXTFSEL_HXTFSEL_Msk;
		CLK->PWRCTL |= 2 << CLK_PWRCTL_HXTGAIN_Pos;
	}
	else if(hseHz <= 16000000)
	{
		CLK->HXTFSEL &= ~CLK_HXTFSEL_HXTFSEL_Msk;
		CLK->PWRCTL |= 3 << CLK_PWRCTL_HXTGAIN_Pos;
	}
	else if(hseHz <= 24000000)
	{
		CLK->HXTFSEL &= ~CLK_HXTFSEL_HXTFSEL_Msk;
		CLK->PWRCTL |= 4 << CLK_PWRCTL_HXTGAIN_Pos;
	}
	else
	{
		CLK->HXTFSEL &= ~CLK_HXTFSEL_HXTFSEL_Msk;
		CLK->PWRCTL |= 5 << CLK_PWRCTL_HXTGAIN_Pos;
	}
#endif

	// Enable HXT clock source.
	CLK->PWRCTL |= CLK_PWRCTL_HXTEN_Msk;

	for (uint32_t i = 0; i < 1000000; i++)
	{
		if (CLK->STATUS & CLK_STATUS_HXTSTB_Msk)
		{
			// Register Lock
			lockSecure();
			return error_t::ERROR_NONE;
		}
	}

	// Register Lock
	lockSecure();
	return error_t::TIMEOUT;
}

uint32_t Clock::getHircFrequency(void)
{
	return HIRC_CLK_FREQ;
}

uint32_t Clock::getHxtFrequency(void)
{
	return gHxtFreq;
}

uint32_t Clock::getLircFrequency(void)
{
	return LIRC_CLK_FREQ;
}

#if defined(__M251_SUBFAMILY)
uint32_t Clock::getMircFrequency(void)
{
	return 4000000;
}
#endif

error_t Clock::enablePll(pllSrc_t src, uint8_t indiv, uint16_t fbdiv, uint8_t outdiv)
{
	uint32_t clk, reg = CLK->PLLCTL;

#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
	if(indiv > 63 || fbdiv > 511 || outdiv > 3)
#elif defined(__M25x_FAMILY)
	if(indiv > 15 || fbdiv > 63 || outdiv > 3)
#endif
		return error_t::INVALID_CONFIG;
	
	switch(src)
	{
	case PLL_SRC_HIRC :
#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
		clk = getHircFrequency();
#elif defined(__M25x_FAMILY)
		clk = getHircFrequency() / 4;
#endif
		reg |= CLK_PLLCTL_PLLSRC_Msk;
		break;
	
	case PLL_SRC_HXT :
		clk = gHxtFreq;
		reg &= ~CLK_PLLCTL_PLLSRC_Msk;
		break;
	
	default :
		return error_t::INVALID_CONFIG;
	}

	// STBSEL Configuration
	if(clk <= 12000000)
		reg &= ~CLK_PLLCTL_STBSEL_Msk;
	else
		reg |= CLK_PLLCTL_STBSEL_Msk;
	
	// Verify FREF range boundaries.
#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
	clk = clk / (indiv + 1);
#elif defined(__M25x_FAMILY)
	if(indiv == 0)
		clk = clk / 16;
	else
		clk = clk / indiv;
#endif
	if(4000000 > clk || clk > 8000000)
		return error_t::INVALID_CLOCK_FREQUENCY;
	
	// Verify FVCO range boundaries.
#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
	clk = clk * 2 * (fbdiv + 2);
#elif defined(__M25x_FAMILY)
	if(fbdiv == 0)
		clk = clk  * 64;
	else
		clk = clk  * fbdiv;		
#endif
	if(FVCO_MIN_FREQ > clk || clk > FVCO_MAX_FREQ)
		return error_t::INVALID_CLOCK_FREQUENCY;

	// Verify FOUT range boundaries.
#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
	switch(outdiv)
	{
	case 1 :
	case 2 :
		clk /= 2;
		break;
	case 3 :
		clk /= 4;
		break;	
	}
#elif defined(__M25x_FAMILY)
	switch(outdiv)
	{
	case 0 :
		break;

	case 1 :
		clk /= 2;
		break;

	case 2 :
	case 3 :
		clk /= 4;
		break;	
	}
#endif

	if(FOUT_MIN_FREQ > clk || clk > FOUT_MAX_FREQ)
		return error_t::INVALID_CLOCK_FREQUENCY;
	
	// Register Unlock sequence
	unlockSecure();
	
	reg &= ~(CLK_PLLCTL_BP_Msk | CLK_PLLCTL_OE_Msk | CLK_PLLCTL_OUTDIV_Msk | CLK_PLLCTL_INDIV_Msk | CLK_PLLCTL_FBDIV_Msk | CLK_PLLCTL_PLLSRC_Msk);
	reg |= (indiv << CLK_PLLCTL_INDIV_Pos) | (fbdiv << CLK_PLLCTL_FBDIV_Pos) | (outdiv << CLK_PLLCTL_OUTDIV_Pos) | (src << CLK_PLLCTL_PLLSRC_Pos);

	CLK->PLLCTL = reg;
	CLK->PLLCTL &= ~(CLK_PLLCTL_PD_Msk);
	
	for (uint32_t i = 0; i < 1000000; i++)
	{
		if (CLK->STATUS & CLK_STATUS_PLLSTB_Msk)
		{
			// Register Lock
			lockSecure();
			return error_t::ERROR_NONE;
		}
	}

	// Register Lock
	lockSecure();

	return error_t::TIMEOUT;
}

uint32_t Clock::getPllFrequency(void)
{
	uint32_t clk;

	switch((CLK->PLLCTL & CLK_PLLCTL_PLLSRC_Msk) >> CLK_PLLCTL_PLLSRC_Pos)
	{
	case PLL_SRC_HIRC :
#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
		clk = getHircFrequency();
#elif defined(__M25x_FAMILY)
		clk = getHircFrequency() / 4;
#endif
		break;		
#if defined(__M25x_FAMILY)
	case PLL_SRC_MIRC :
		clk = getMircFrequency();
		break;
#endif
	case PLL_SRC_HXT :
		clk = gHxtFreq;
		break;
	}
	
#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
	clk /= ((CLK->PLLCTL & CLK_PLLCTL_INDIV_Msk) >> CLK_PLLCTL_INDIV_Pos) + 1;
	clk *= (((CLK->PLLCTL & CLK_PLLCTL_FBDIV_Msk) >> CLK_PLLCTL_FBDIV_Pos) + 2) * 2;
#elif defined(__M25x_FAMILY)
	uint32_t buf = (CLK->PLLCTL & CLK_PLLCTL_INDIV_Msk) >> CLK_PLLCTL_INDIV_Pos;
	if(buf == 0)
		clk /= 16;
	else
		clk /= buf;
	buf = (CLK->PLLCTL & CLK_PLLCTL_FBDIV_Msk) >> CLK_PLLCTL_FBDIV_Pos;
	if(buf == 0)
		clk *= 64;
	else
		clk *= buf;
#endif

#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY)
	switch((CLK->PLLCTL & CLK_PLLCTL_OUTDIV_Msk) >> CLK_PLLCTL_OUTDIV_Pos)
	{
	case 1 :
	case 2 :
		clk /= 2;
		break;
	
	case 3 :
		clk /= 4;
		break;
	}
#elif defined(__M25x_FAMILY)
	switch((CLK->PLLCTL & CLK_PLLCTL_OUTDIV_Msk) >> CLK_PLLCTL_OUTDIV_Pos)
	{
	case 0 :
		break;

	case 1 :
		clk /= 2;
		break;
				
	case 2 :
	case 3 :
		clk /= 4;
		break;
	}
#endif

	return clk;
}

error_t Clock::setHclkClockSource(hclkSrc_t src, uint8_t hclkDiv, uint8_t pclk0Div, uint8_t pclk1Div)
{
	uint32_t clk, buf;
	volatile uint32_t reg;

	if(hclkDiv > 15 || pclk0Div > 15 || pclk1Div > 15)
		return error_t::INVALID_CONFIG;

	switch(src)
	{
	case HCLK_SRC_HIRC :
		clk = HIRC_CLK_FREQ;
		break;

	case HCLK_SRC_HXT :
		clk = gHxtFreq;
		break;
	
	case HCLK_SRC_PLL :
		clk = getPllFrequency();
		if(hclkDiv != 0)
			return error_t::INVALID_CONFIG;
		break;
#if defined(__M251_SUBFAMILY)
	case HCLK_SRC_MIRC :
		clk = getMircFrequency();
		break;
#endif
	case HCLK_SRC_LRIC :
		clk = getLircFrequency();
		break;
	
	case HCLK_SRC_LXT :
		clk = getLircFrequency();
		break;

	default :
		return error_t::INVALID_CONFIG;
	}
	
	clk /= hclkDiv + 1;
	if(clk > MAX_HCLK_FREQ)
		return error_t::INVALID_CLOCK_FREQUENCY;
	
	buf = clk / (1 << pclk0Div);
	if(buf > MAX_PCLK0_FREQ)
		return error_t::INVALID_CLOCK_FREQUENCY;

	buf = clk / (1 << pclk1Div);
	if(buf > MAX_PCLK1_FREQ)
		return error_t::INVALID_CLOCK_FREQUENCY;

	// Register Unlock sequence
	unlockSecure();

#if defined(__M480_FAMILY)
	FMC->CYCCTL = clk / 27000000 + 1;
#elif defined(__M46x_SUBFAMILY)
	FMC->CYCCTL = clk / 25000000;
#elif defined(__M25x_FAMILY)
	if(clk < 19000000)
		FMC->CYCCTL = 1;
	else if(clk < 33000000)
		FMC->CYCCTL = 2;
	else
		FMC->CYCCTL = 3;
#endif

	reg = CLK->CLKDIV0;
	reg &= ~(CLK_CLKDIV0_HCLKDIV_Msk);
	reg |= hclkDiv << CLK_CLKDIV0_HCLKDIV_Pos;
	CLK->CLKDIV0 = reg;
	
	reg = CLK->PCLKDIV;
	reg &= ~(CLK_PCLKDIV_APB0DIV_Msk | CLK_PCLKDIV_APB1DIV_Msk);
	reg |= (pclk0Div << CLK_PCLKDIV_APB0DIV_Pos) | (pclk1Div << CLK_PCLKDIV_APB1DIV_Pos);
	CLK->PCLKDIV = reg;

	reg = CLK->CLKSEL0;
	reg &= ~CLK_CLKSEL0_HCLKSEL_Msk;
	reg |= src << CLK_CLKSEL0_HCLKSEL_Pos;
	CLK->CLKSEL0 = reg;

	// Register Lock
	lockSecure();
		
	return error_t::ERROR_NONE;
}

void Clock::enableAhb0Clock(uint32_t position, bool en)
{
#if defined(__M46x_SUBFAMILY)
	__disable_irq();	
	if(en)
		CLK->AHBCLK0 |= 1 << position;
	else
		CLK->AHBCLK0 &= ~(1 << position);		
	__enable_irq();
#elif defined(__M480_FAMILY) || defined(__M43x_SUBFAMILY) || defined(__M25x_FAMILY)
	setBitData(CLK->AHBCLK, en, position);
#endif
}

#if defined(__M4xx_FAMILY)
void Clock::enableAhb1Clock(uint32_t position, bool en)
{
	setBitData(CLK->AHBCLK1, en, position);
}
#endif

void Clock::enableApb0Clock(uint32_t position, bool en)
{
	__disable_irq();	
	switch(position)
	{
	case 0 :
		unlockSecure();
		break;
	}

	setBitData(CLK->APBCLK0, en, position);

	switch(position)
	{
	case 0 :
		lockSecure();
		break;
	}
	__enable_irq();
}

void Clock::enableApb1Clock(uint32_t position, bool en)
{
	setBitData(CLK->APBCLK1, en, position);
}

#if defined(__M4xx_FAMILY) || defined(__MA35H0_FAMILY)
void Clock::enableApb2Clock(uint32_t position, bool en)
{
	setBitData(CLK->APBCLK2, en, position);
}
#endif

uint32_t Clock::getHclkClockFrequency(void)
{
	uint32_t clk;

	switch((CLK->CLKSEL0 & CLK_CLKSEL0_HCLKSEL_Msk) >> CLK_CLKSEL0_HCLKSEL_Pos)
	{
	case 0 : // HXT
		clk = gHxtFreq;
		break;
	
	case 1 : // LXT
		// Currently not supported.
		return 0;
		break;
	
	case 2 : // PLL
		clk = getPllFrequency();
		break;
	
	case 3 : // LIRC
		clk = LIRC_CLK_FREQ;
		break;
#if defined(__M251_SUBFAMILY)	
	case 5 : // MIRC
		clk = getMircFrequency();
		break;
#endif
	case 7 : // HIRC
		clk = HIRC_CLK_FREQ;
		break;
	
	default :
		return 0;
	}

	clk /= ((CLK->CLKDIV0 & CLK_CLKDIV0_HCLKDIV_Msk) >> CLK_CLKDIV0_HCLKDIV_Pos) + 1;

	return clk;
}

uint32_t Clock::getApb0ClockFrequency(void)
{
	uint32_t clk = getHclkClockFrequency();

	clk /= 1 << ((CLK->PCLKDIV & CLK_PCLKDIV_APB0DIV_Msk) >> CLK_PCLKDIV_APB0DIV_Pos);

	return clk;
}

uint32_t Clock::getApb1ClockFrequency(void)
{
	uint32_t clk = getHclkClockFrequency();

	clk /= 1 << ((CLK->PCLKDIV & CLK_PCLKDIV_APB1DIV_Msk) >> CLK_PCLKDIV_APB1DIV_Pos);

	return clk;
}

void Clock::enterIdleMode(void)
{
	CLK->PWRCTL &= ~CLK_PWRCTL_PDEN_Msk;
	SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
	SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;

	runtime::stop();
	__WFI();
	runtime::start();

	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
}

void Clock::enterPowerDownMode(void)
{
	CLK->PWRCTL |= CLK_PWRCTL_PDEN_Msk;
	SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
	
	runtime::stop();
	__WFI();
	runtime::start();
}

error_t Clock::enableLirc(bool en)
{
	// Register Unlock sequence
	unlockSecure();
	
	setBitData(CLK->PWRCTL, en, CLK_PWRCTL_LIRCEN_Pos);
	
	// Register Lock
	lockSecure();
	
	if(en)
	{
		while(~CLK->STATUS & CLK_STATUS_LIRCSTB_Msk)
			;
	}

	return error_t::ERROR_NONE;
}

#if defined(__M251_SUBFAMILY)
error_t Clock::enableMirc(bool en)
{
	// Register Unlock sequence
	unlockSecure();
	
	setBitData(CLK->PWRCTL, en, CLK_PWRCTL_MIRCEN_Pos);
	
	// Register Lock
	lockSecure();
	
	if(en)
	{
		while(~CLK->STATUS & CLK_STATUS_MIRCSTB_Msk)
			;
	}

	return error_t::ERROR_NONE;
}
#endif

error_t Clock::enableHirc(bool en)
{
	// Register Unlock sequence
	unlockSecure();
	
	setBitData(CLK->PWRCTL, en, CLK_PWRCTL_HIRCEN_Pos);
	
	// Register Lock
	lockSecure();
	
	if(en)
	{
		while(~CLK->STATUS & CLK_STATUS_HIRCSTB_Msk)
			;
	}

	return error_t::ERROR_NONE;
}

#if defined(__M251_SUBFAMILY)
/**
 * @details Unlocks write-protected registers via `unlockSecure()`, writes `src` into
 *          `CLK->CLKSEL0.STCLKSEL`, and re-locks registers via `lockSecure()`.
 *          After `initializeYss()` is called, callers must surround this call with
 *          `clock.lock()` and `clock.unlock()` for thread safety.
 * @see Clock::setHclkClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setSysTickClockSource(sysTickClkSrc_t src)
{
	// Unlock write-protected CLKSEL0, update STCLKSEL, and re-lock.
	// Callers must hold clock.lock() / clock.unlock() after initializeYss().
	unlockSecure();
	setFieldData(CLK->CLKSEL0, CLK_CLKSEL0_STCLKSEL_Msk, src, CLK_CLKSEL0_STCLKSEL_Pos);
	lockSecure();
}

/**
 * @details Unlocks write-protected registers via `unlockSecure()`, writes `src` into
 *          `CLK->CLKSEL0.USBDSEL`, and re-locks registers via `lockSecure()`.
 *          After `initializeYss()` is called, callers must surround this call with
 *          `clock.lock()` and `clock.unlock()` for thread safety.
 * @see Clock::setSysTickClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setUsbdClockSource(usbdClkSrc_t src)
{
	// Unlock write-protected CLKSEL0, update USBDSEL, and re-lock.
	// Callers must hold clock.lock() / clock.unlock() after initializeYss().
	unlockSecure();
	setFieldData(CLK->CLKSEL0, CLK_CLKSEL0_USBDSEL_Msk, src, CLK_CLKSEL0_USBDSEL_Pos);
	lockSecure();
}

/**
 * @details Unlocks write-protected registers via `unlockSecure()`, writes `src` into
 *          `CLK->CLKSEL1.WDTSEL`, and re-locks registers via `lockSecure()`.
 *          After `initializeYss()` is called, callers must surround this call with
 *          `clock.lock()` and `clock.unlock()` for thread safety.
 * @see Clock::setWwdtClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setWdtClockSource(wdtClkSrc_t src)
{
	// Unlock write-protected CLKSEL1, update WDTSEL, and re-lock.
	// Callers must hold clock.lock() / clock.unlock() after initializeYss().
	unlockSecure();
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_WDTSEL_Msk, src, CLK_CLKSEL1_WDTSEL_Pos);
	lockSecure();
}

/**
 * @details Unlocks write-protected registers via `unlockSecure()`, writes `src` into
 *          `CLK->CLKSEL1.WWDTSEL`, and re-locks registers via `lockSecure()`.
 *          After `initializeYss()` is called, callers must surround this call with
 *          `clock.lock()` and `clock.unlock()` for thread safety.
 * @see Clock::setWdtClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setWwdtClockSource(wwdtClkSrc_t src)
{
	// Unlock write-protected CLKSEL1, update WWDTSEL, and re-lock.
	// Callers must hold clock.lock() / clock.unlock() after initializeYss().
	unlockSecure();
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_WWDTSEL_Msk, src, CLK_CLKSEL1_WWDTSEL_Pos);
	lockSecure();
}

/**
 * @details Writes `src` into `CLK->CLKSEL1.CLKOSEL` using `setFieldData()`.
 * @see Clock::setSysTickClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setClkoClockSource(clkoClkSrc_t src)
{
	// Update CLKO clock source field in CLKSEL1
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_CLKOSEL_Msk, src, CLK_CLKSEL1_CLKOSEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL1.TMR0SEL` using `setFieldData()`.
 * @see Clock::setTimer1ClockSource(), Clock::setTimer2ClockSource(), Clock::setTimer3ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setTimer0ClockSource(timerClkSrc_t src)
{
	// Update TIMER0 clock source field in CLKSEL1
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_TMR0SEL_Msk, src, CLK_CLKSEL1_TMR0SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL1.TMR1SEL` using `setFieldData()`.
 * @see Clock::setTimer0ClockSource(), Clock::setTimer2ClockSource(), Clock::setTimer3ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setTimer1ClockSource(timerClkSrc_t src)
{
	// Update TIMER1 clock source field in CLKSEL1
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_TMR1SEL_Msk, src, CLK_CLKSEL1_TMR1SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL1.TMR2SEL` using `setFieldData()`.
 * @see Clock::setTimer0ClockSource(), Clock::setTimer1ClockSource(), Clock::setTimer3ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setTimer2ClockSource(timerClkSrc_t src)
{
	// Update TIMER2 clock source field in CLKSEL1
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_TMR2SEL_Msk, src, CLK_CLKSEL1_TMR2SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL1.TMR3SEL` using `setFieldData()`.
 * @see Clock::setTimer0ClockSource(), Clock::setTimer1ClockSource(), Clock::setTimer2ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setTimer3ClockSource(timerClkSrc_t src)
{
	// Update TIMER3 clock source field in CLKSEL1
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_TMR3SEL_Msk, src, CLK_CLKSEL1_TMR3SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL1.UART0SEL` using `setFieldData()`.
 * @see Clock::setUart1ClockSource(), Clock::setUart2ClockSource(), Clock::setUart3ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setUart0ClockSource(uartClkSrc_t src)
{
	// Update UART0 clock source field in CLKSEL1
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_UART0SEL_Msk, src, CLK_CLKSEL1_UART0SEL_Pos);	
}

/**
 * @details Writes `src` into `CLK->CLKSEL1.UART1SEL` using `setFieldData()`.
 * @see Clock::setUart0ClockSource(), Clock::setUart2ClockSource(), Clock::setUart3ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setUart1ClockSource(uartClkSrc_t src)
{
	// Update UART1 clock source field in CLKSEL1
	setFieldData(CLK->CLKSEL1, CLK_CLKSEL1_UART1SEL_Msk, src, CLK_CLKSEL1_UART1SEL_Pos);	
}

/**
 * @details Writes `src` into `CLK->CLKSEL3.UART2SEL` using `setFieldData()`.
 * @see Clock::setUart0ClockSource(), Clock::setUart1ClockSource(), Clock::setUart3ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setUart2ClockSource(uartClkSrc_t src)
{
	// Update UART2 clock source field in CLKSEL3
	setFieldData(CLK->CLKSEL3, CLK_CLKSEL3_UART2SEL_Msk, src, CLK_CLKSEL3_UART2SEL_Pos);	
}

/**
 * @details Writes `src` into `CLK->CLKSEL3.UART3SEL` using `setFieldData()`.
 * @see Clock::setUart0ClockSource(), Clock::setUart1ClockSource(), Clock::setUart2ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setUart3ClockSource(uartClkSrc_t src)
{
	// Update UART3 clock source field in CLKSEL3
	setFieldData(CLK->CLKSEL3, CLK_CLKSEL3_UART3SEL_Msk, src, CLK_CLKSEL3_UART3SEL_Pos);	
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.PWM0SEL` using `setFieldData()`.
 * @see Clock::setPwm1ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setPwm0ClockSource(pwmClkSrc_t src)
{
	// Update PWM0 clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_PWM0SEL_Msk, src, CLK_CLKSEL2_PWM0SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.PWM1SEL` using `setFieldData()`.
 * @see Clock::setPwm0ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setPwm1ClockSource(pwmClkSrc_t src)
{
	// Update PWM1 clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_PWM1SEL_Msk, src, CLK_CLKSEL2_PWM1SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.QSPI0SEL` using `setFieldData()`.
 * @see Clock::setSpi0ClockSource(), Clock::setSpi1ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setQspi0ClockSource(qspiClkSrc_t src)
{
	// Update QSPI0 clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_QSPI0SEL_Msk, src, CLK_CLKSEL2_QSPI0SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.SPI0SEL` using `setFieldData()`.
 * @see Clock::setSpi1ClockSource(), Clock::setQspi0ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setSpi0ClockSource(spiClkSrc_t src)
{
	// Update SPI0 clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_SPI0SEL_Msk, src, CLK_CLKSEL2_SPI0SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.SPI1SEL` using `setFieldData()`.
 * @see Clock::setSpi0ClockSource(), Clock::setQspi0ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setSpi1ClockSource(spiClkSrc_t src)
{
	// Update SPI1 clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_SPI1SEL_Msk, src, CLK_CLKSEL2_SPI1SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.BPWM0SEL` using `setFieldData()`.
 * @see Clock::setBpwm1ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setBpwm0ClockSource(bpwmClkSrc_t src)
{
	// Update BPWM0 clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_BPWM0SEL_Msk, src, CLK_CLKSEL2_BPWM0SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.BPWM1SEL` using `setFieldData()`.
 * @see Clock::setBpwm0ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setBpwm1ClockSource(bpwmClkSrc_t src)
{
	// Update BPWM1 clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_BPWM1SEL_Msk, src, CLK_CLKSEL2_BPWM1SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.LCDSEL` using `setFieldData()`.
 * @see Clock::setLcdCpClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setLcdClockSource(lcdClkSrc_t src)
{
	// Update LCD controller clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_LCDSEL_Msk, src, CLK_CLKSEL2_LCDSEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.LCDCPSEL` using `setFieldData()`.
 * @see Clock::setLcdClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setLcdCpClockSource(lcdCpClkSrc_t src)
{
	// Update LCD charge pump clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_LCDCPSEL_Msk, src, CLK_CLKSEL2_LCDCPSEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.PSIOSEL` using `setFieldData()`.
 * @see Clock::setSc0ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setPsioClockSource(psioClkSrc_t src)
{
	// Update PSIO clock source field in CLKSEL2
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_PSIOSEL_Msk, src, CLK_CLKSEL2_PSIOSEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL3.SC0SEL` using `setFieldData()`.
 * @see Clock::setUart2ClockSource(), Clock::setUart3ClockSource()
 * @todo None.
 * @bug None.
 */
void Clock::setSc0ClockSource(scClkSrc_t src)
{
	// Update Smart Card 0 (SC0) clock source field in CLKSEL3
	setFieldData(CLK->CLKSEL3, CLK_CLKSEL3_SC0SEL_Msk, src, CLK_CLKSEL3_SC0SEL_Pos);
}
#endif

error_t Clock::setIpRst0(uint8_t position, bool en)
{
	if (position > 30)
		return error_t::OUT_OF_RANGE;

	unlockSecure();
	setBitData(SYS->IPRST0, en, position);
	__DSB();
	lockSecure();

	// On reset release, wait until hardware clears the bit (e.g., MCTLPRST takes 128 PCLKs).
	if(!en)
	{
		for(uint32_t i = 0; i < 1000000UL; i++)
		{
			if(!getBitData(SYS->IPRST0, position))
				return error_t::ERROR_NONE;
		}
		return error_t::TIMEOUT;
	}

	return error_t::ERROR_NONE;
}

error_t Clock::setIpRst1(uint8_t position, bool en)
{
	if (position > 30)
		return error_t::OUT_OF_RANGE;

	setBitData(SYS->IPRST1, en, position);
	__DSB();

	// On reset release, wait until hardware clears the bit (e.g., MCTLPRST takes 128 PCLKs).
	if(!en)
	{
		for(uint32_t i = 0; i < 1000000UL; i++)
		{
			if(!getBitData(SYS->IPRST1, position))
				return error_t::ERROR_NONE;
		}
		return error_t::TIMEOUT;
	}

	return error_t::ERROR_NONE;
}

error_t Clock::setIpRst2(uint8_t position, bool en)
{
	if (position > 30)
		return error_t::OUT_OF_RANGE;

	setBitData(SYS->IPRST2, en, position);
	__DSB();

	// On reset release, wait until hardware clears the bit (e.g., MCTLPRST takes 128 PCLKs).
	if(!en)
	{
		for(uint32_t i = 0; i < 1000000UL; i++)
		{
			if(!getBitData(SYS->IPRST2, position))
				return error_t::ERROR_NONE;
		}
		return error_t::TIMEOUT;
	}

	return error_t::ERROR_NONE;
}

error_t Clock::setAdcClockFrequency(uint32_t freq)
{
	if(freq > ADC_MAX_FREQ)
		return error_t::INVALID_CLOCK_FREQUENCY;

	uint32_t clk = getApb1ClockFrequency();
	uint32_t div;

	div = (clk + freq - 1) / freq;
	if(div == 0)
		return error_t::INVALID_CONFIG;
	div--;
	
	clk /= div + 1;
	if(clk < ADC_MIN_FREQ)
		return error_t::INVALID_CLOCK_FREQUENCY;
	
	setFieldData(CLK->CLKDIV0, CLK_CLKDIV0_EADCDIV_Msk, div, CLK_CLKDIV0_EADCDIV_Pos);
	
	return error_t::ERROR_NONE;	
}

uint32_t Clock::getAdcClockFrequency()
{
	return (uint32_t)getApb1ClockFrequency() / ((uint32_t)getFieldData(CLK->CLKDIV0, CLK_CLKDIV0_EADCDIV_Msk, CLK_CLKDIV0_EADCDIV_Pos) + 1);
}

//uint32_t Clock::getAdcMaxClockFrequency()
//{
//	return ADC_MAX_FREQ;
//}

//uint32_t Clock::getAdcMinClockFrequency()
//{
//	return ADC_MIN_FREQ;
//}

//error_t Clock::setAdcClockDivide(uint32_t div)
//{
//	if(div > 0xFF)
//		return error_t::INVALID_CONFIG;

//	uint32_t clk = getAdcClockSourceFrequency();

//	clk /= div + 1;

//	if(clk < ADC_MIN_FREQ || clk > ADC_MAX_FREQ)
//		return error_t::INVALID_CLOCK_FREQUENCY;
	
//	setFieldData(CLK->CLKDIV0, CLK_CLKDIV0_EADCDIV_Msk, div, CLK_CLKDIV0_EADCDIV_Pos);
	
//	return error_t::ERROR_NONE;
//}

#endif

