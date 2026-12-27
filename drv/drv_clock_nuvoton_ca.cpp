/*
 * Copyright (c) 2024 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#if defined(__MA35H0_FAMILY)

#include <drv/NuvotonClock.h>
#include <yss/reg.h>
#include <drv/peripherals.h>

/**
 * @file drv_clock_nuvoton_ca.cpp
 * @brief Clock controller target-specific driver source file for Nuvoton MA35H0 (Cortex-A35).
 */

#include <util/runtime.h>
#if defined(__MA35H0_FAMILY)
#define HXT_CLK_FREQ          24000000ULL
#define HIRC_CLK_FREQ         12000000ULL
#define LIRC_CLK_FREQ            32000ULL
#define APLL_FPFD_INT_MIN      1000000ULL
#define APLL_FPFD_FRAC_MIN    10000000ULL
#define APLL_FPFD_MAX         40000000ULL
#define APLL_FVCO_MIN        600000000ULL
#define APLL_FVCO_MAX       2400000000ULL
#define APLL_FOUT_MIN         85700000ULL
#define APLL_FOUT_MAX       2400000000ULL
#define APLL_FMOD_MIN            15000ULL
#define APLL_FMOD_MAX            50000ULL
#define PLL_LOCK_TIMEOUT       1000000UL
#endif

#pragma GCC optimize("O1")

/**
 * @details Writes the three-step unlock key sequence (`0x59` -> `0x16` -> `0x88`) to `SYS->RLKTZS`
 *          to disable write protection on TrustZone Secure (TZS) system and clock registers.
 * @see Clock::lockSecure()
 * @todo None.
 * @bug 없음. (호출자는 시퀀스 실행 중 인터럽트 마스킹 등으로 다른 주소 쓰기가 끼어들지 않도록 보장해야 합니다.)
 */
void Clock::unlockSecure()
{
    SYS->RLKTZS = 0x59UL;
    SYS->RLKTZS = 0x16UL;
    SYS->RLKTZS = 0x88UL;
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
    SYS->RLKTZS = 0x00UL;
}

/**
 * @details Returns the fixed 12 MHz HIRC oscillator frequency defined by `HIRC_CLK_FREQ`.
 * @see Clock::getHxtFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getHircFrequency()
{
	return HIRC_CLK_FREQ;
}

/**
 * @details Returns the fixed 24 MHz HXT external crystal frequency defined by `HXT_CLK_FREQ`.
 * @see Clock::getHircFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getHxtFrequency()
{
	return HXT_CLK_FREQ;
}

/**
 * @details Returns the fixed 32 kHz LIRC oscillator frequency defined by `LIRC_CLK_FREQ`.
 * @see Clock::getHircFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getLircFrequency()
{
	return LIRC_CLK_FREQ;
}

/**
 * @details Updates the specified peripheral clock gate bit in `CLK->SYSCLK0`.
 *          For write-protected bits (positions 1 ~ 5: `RTPEN`, `TAHBCKEN`, `LVRDBEN`, `DDR0CKEN`,
 *          `DDR6CKEN`), unlocks `SYS->RLKTZS` before the read-modify-write and locks it afterward.
 * @see Clock::enableSysclk1Clock()
 * @todo Protect the `unlockSecure()` sequence with interrupt masking.
 * @bug `unlockSecure()` 구간에 인터럽트 마스킹이 없어, 시퀀스 도중 ISR이 다른 주소에 쓰기를 수행하면
 *      언락이 중단되어 `CLK->SYSCLK0` 쓰기가 무시될 수 있습니다.
 */
void Clock::enableSysclk0Clock(uint32_t position, bool en)
{
	// Unlock secure register protection for write-protected SYSCLK0 bits [5:1].
	switch(position)
	{
	case 1 :
	case 2 :
	case 3 :
	case 4 :
	case 5 :
		unlockSecure();
		break;
	}

	setBitData(CLK->SYSCLK0, en, position);

	// Re-lock secure register protection after updating write-protected bits.
	switch(position)
	{
	case 1 :
	case 2 :
	case 3 :
	case 4 :
	case 5 :
		lockSecure();
		break;
	}
}

/**
 * @details Updates the specified peripheral clock gate bit in `CLK->SYSCLK1`.
 *          Unlocks and re-locks `SYS->RLKTZS` around `CLK->SYSCLK1` updates for selected
 *          write-protected bits (`HWSCKEN`, `SRAM0CKEN`, `SRAM1CKEN`, `ROMCKEN`, `CLKOCKEN`, `GTMRCKEN`).
 * @see Clock::enableSysclk0Clock()
 * @todo Add missing write-protected bit cases (`WH1CKEN`, `TRACKEN`, `DBGCKEN`) and mask IRQs during unlock.
 * @bug Write-Protect 대상인 `CLK->SYSCLK1`의 비트 4(`WH0CKEN`, TZNS), 5(`WH1CKEN`), 11(`TRACKEN`),
 *      12(`DBGCKEN`)가 언락/락 switch 분기에서 누락되어 해당 비트 쓰기가 무시됩니다. 또한 `unlockSecure()`
 *      구간에 인터럽트 마스킹이 없습니다.
 */
void Clock::enableSysclk1Clock(uint32_t position, bool en)
{
	// Unlock secure register protection for handled write-protected SYSCLK1 bits.
	switch(position)
	{
	case 6 :
	case 8 :
	case 9 :
	case 10 :
	case 13 :
	case 14 :
		unlockSecure();
		break;
	}

	setBitData(CLK->SYSCLK1, en, position);

	// Re-lock secure register protection after updating handled write-protected bits.
	switch(position)
	{
	case 6 :
	case 8 :
	case 9 :
	case 10 :
	case 13 :
	case 14 :
		lockSecure();
		break;
	}
}

/**
 * @details Reads `CLK->PLL0CTL0` and computes the CA-PLL output clock frequency from HXT (24 MHz)
 *          using \f$ F_{OUT} = (F_{REF} \times N) / (M \times 2^{OUTDIV}) \f$.
 *          Returns `0` when powered down (`PD = 1`) or `M == 0`, and returns HXT when bypassed (`BP = 1`).
 * @see Clock::getCaClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getCapllClockFrequency()
{
	uint32_t ctl0 = CLK->PLL0CTL0;
	
	// Return 0 when CA-PLL is in power-down mode.
	if (ctl0 & CLK_PLL0CTL0_PD_Msk)
		return 0;
	
	// Return HXT (24 MHz) directly when bypass mode is enabled.
	if (ctl0 & CLK_PLL0CTL0_BP_Msk)
		return getHxtFrequency();
	
	uint64_t fref = getHxtFrequency();
	uint32_t n = (ctl0 & CLK_PLL0CTL0_FBDIV_Msk) >> CLK_PLL0CTL0_FBDIV_Pos;
	uint32_t m = (ctl0 & CLK_PLL0CTL0_INDIV_Msk) >> CLK_PLL0CTL0_INDIV_Pos;
	uint32_t outdiv = (ctl0 & CLK_PLL0CTL0_OUTDIV_Msk) >> CLK_PLL0CTL0_OUTDIV_Pos;
	if (m == 0)
		return 0;
	
	// Output divider P = 2^OUTDIV = (1UL << outdiv).
	return (uint32_t)((fref * n) / (m << outdiv));
}

/**
 * @details Computes the current DDR-PLL output frequency from `CLK->PLL[2]`.
 * @see Clock::calculatePllClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getDdrpllClockFrequency()
{
	return calculatePllClockFrequency(CLK->PLL[2]);
}

/**
 * @details Computes the current APLL output frequency from `CLK->PLL[3]`.
 * @see Clock::calculatePllClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getApllClockFrequency()
{
	return calculatePllClockFrequency(CLK->PLL[3]);
}

/**
 * @details Computes the current EPLL output frequency from `CLK->PLL[4]`.
 * @see Clock::calculatePllClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getEpllClockFrequency()
{
	return calculatePllClockFrequency(CLK->PLL[4]);
}

/**
 * @details Checks `CLK_STATUS_SYSPLLSTB_Msk` and returns the fixed 180 MHz SYS-PLL frequency
 *          when stable, or `0` when disabled or unstable.
 * @see Clock::getSysclk0ClockFrequency()
 * @see Clock::getSysclk1ClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getSyspllClockFrequency()
{
	// Return 0 when SYS-PLL is disabled or not yet stable.
	if (!(CLK->STATUS & CLK_STATUS_SYSPLLSTB_Msk))
		return 0;

	// MA35H0 SYS-PLL operates at a fixed 180 MHz derived from HXT (24 MHz).
	return 180000000;
}

/**
 * @details Returns the APB0 bus clock frequency, which equals `SYSCLK1`.
 * @see Clock::getSysclk1ClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getApb0ClockFrequency()
{
	return getSysclk1ClockFrequency();
}

/**
 * @details Returns the APB1 bus clock frequency, which equals `SYSCLK1`.
 * @see Clock::getSysclk1ClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getApb1ClockFrequency(void)
{
	return getSysclk1ClockFrequency();
}

/**
 * @details Returns the APB2 bus clock frequency, which equals `SYSCLK1`.
 * @see Clock::getSysclk1ClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getApb2ClockFrequency(void)
{
	return getSysclk1ClockFrequency();
}

/**
 * @details Returns the APB3 bus clock frequency, which equals `SYSCLK1 / 2`.
 * @see Clock::getSysclk1ClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getApb3ClockFrequency(void)
{
	return getSysclk1ClockFrequency() / 2;
}

/**
 * @details Returns the APB4 bus clock frequency, which equals `SYSCLK1 / 2`.
 * @see Clock::getSysclk1ClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getApb4ClockFrequency(void)
{
	return getSysclk1ClockFrequency() / 2;
}

/**
 * @details Decodes `CLK->CLKSEL0.CA35CKSEL` (`0`: HXT, `1`: CA-PLL, `2`: DDR-PLL) and returns
 *          the active Cortex-A35 CPU clock frequency in Hz.
 * @see Clock::getCapllClockFrequency()
 * @see Clock::getDdrpllClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getCaClockFrequency()
{
	uint32_t clk = 0;

	switch(getFieldData(CLK->CLKSEL0, CLK_CLKSEL0_CA35CKSEL_Msk, CLK_CLKSEL0_CA35CKSEL_Pos))
	{
	case 0 : // HXT
		clk = getHxtFrequency();
		break;
	
	case 1 : // CA-PLL
		clk = getCapllClockFrequency();
		break;
	
	case 2 : // DDR-PLL
		clk = getDdrpllClockFrequency();
		break;
	}

	return clk;
}

/**
 * @details Decodes `CLK->CLKSEL0.SYSCK0SEL` (`0`: `EPLL / 2`, `1`: `SYS-PLL`) and returns
 *          the active `SYSCLK0` bus frequency in Hz.
 * @see Clock::getEpllClockFrequency()
 * @see Clock::getSyspllClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getSysclk0ClockFrequency()
{
	uint32_t clk;
 
	switch(getBitData(CLK->CLKSEL0, CLK_CLKSEL0_SYSCK0SEL_Pos))
	{
	case 0 : // EPLL/2
		clk = getEpllClockFrequency() / 2;
		break;
	
	case 1 : // SYS-PLL
		clk = getSyspllClockFrequency();
		break;
	}  

	return clk;
}

/**
 * @details Decodes `CLK->CLKSEL0.SYSCK1SEL` (`0`: `HXT`, `1`: `SYS-PLL`) and returns
 *          the active `SYSCLK1` bus frequency in Hz.
 * @see Clock::getHxtFrequency()
 * @see Clock::getSyspllClockFrequency()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::getSysclk1ClockFrequency()
{
	uint32_t clk;
	
	switch(getBitData(CLK->CLKSEL0, CLK_CLKSEL0_SYSCK1SEL_Pos))
	{
	case 0 : // HXT
		clk = getHxtFrequency();
		break;
	
	case 1 : // SYS-PLL
		clk = getSyspllClockFrequency();
		break;
	}  

	return clk;
}

/**
 * @details Updates the specified peripheral clock gate bit in `CLK->APBCLK0`.
 *          Unlocks and re-locks `SYS->RLKTZS` when modifying write-protected bit 29 (`RTCCKEN`).
 * @see Clock::enableApb1Clock()
 * @see Clock::enableApb2Clock()
 * @todo Protect the `unlockSecure()` sequence with interrupt masking and avoid signed shift for bit 31.
 * @bug `setBitData`가 부호 있는 `1 << position` 시프트를 사용하므로 `position == 31`
 *      (`CLK_APBCLK0_KPICKEN_Pos`)일 때 미정의 동작(UB)이 발생합니다. 또한 비트 29의 `unlockSecure()`에
 *      인터럽트 마스킹이 없습니다.
 */
void Clock::enableApb0Clock(uint32_t position, bool en)
{
	// Unlock secure register protection for write-protected bit 29 (RTCCKEN).
	switch(position)
	{
	case 29 :
		unlockSecure();
		break;
	}

	setBitData(CLK->APBCLK0, en, position);

	// Re-lock secure register protection after updating bit 29.
	switch(position)
	{
	case 29 :
		lockSecure();
		break;
	}
}

/**
 * @details Updates the specified peripheral clock gate bit in `CLK->APBCLK1`.
 *          Unlocks and re-locks `SYS->RLKTZS` when modifying write-protected bits 16 (`WDT0CKEN`)
 *          and 17 (`WDT1CKEN`).
 * @see Clock::enableApb0Clock()
 * @see Clock::enableApb2Clock()
 * @todo Protect the `unlockSecure()` sequence with interrupt masking.
 * @bug 비트 16, 17의 `unlockSecure()`에 인터럽트 마스킹이 없으며, `SYS_RLKSUBM`으로 보호되는
 *      비트 18(`WDT2CKEN`)은 언락되지 않습니다.
 */
void Clock::enableApb1Clock(uint32_t position, bool en)
{
	// Unlock secure register protection for write-protected bits 16..17 (WDT0/WDT1).
	switch(position)
	{
	case 16 :
	case 17 :
		unlockSecure();
		break;
	}

	setBitData(CLK->APBCLK1, en, position);

	// Re-lock secure register protection after updating bits 16..17.
	switch(position)
	{
	case 16 :
	case 17 :
		lockSecure();
		break;
	}
}

/**
 * @details Updates the specified peripheral clock gate bit in `CLK->APBCLK2`.
 *          Unlocks and re-locks `SYS->RLKTZS` when modifying write-protected bits 2 (`SSMCCEN`)
 *          and 3 (`SSPCCEN`).
 * @see Clock::enableApb0Clock()
 * @see Clock::enableApb1Clock()
 * @todo Protect the `unlockSecure()` sequence with interrupt masking.
 * @bug 비트 2, 3의 `unlockSecure()`에 인터럽트 마스킹이 없습니다.
 */
void Clock::enableApb2Clock(uint32_t position, bool en)
{
	// Unlock secure register protection for write-protected bits 2..3 (SSMCC/SSPCC).
	switch(position)
	{
	case 2 :
	case 3 :
		unlockSecure();
		break;
	}

	setBitData(CLK->APBCLK2, en, position);

	// Re-lock secure register protection after updating bits 2..3.
	switch(position)
	{
	case 2 :
	case 3 :
		lockSecure();
		break;
	}
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.UART0SEL` using `setFieldData`.
 * @see Clock::setUart4ClockSource()
 * @todo None.
 * @bug 없음.
 */
void Clock::setUart0ClockSource(uartClkSrc_t src)
{
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_UART0SEL_Msk, src, CLK_CLKSEL2_UART0SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.UART4SEL` using `setFieldData`.
 * @see Clock::setUart0ClockSource()
 * @todo None.
 * @bug 없음.
 */
void Clock::setUart4ClockSource(uartClkSrc_t src)
{
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_UART4SEL_Msk, src, CLK_CLKSEL2_UART4SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.UART5SEL` using `setFieldData`.
 * @see Clock::setUart0ClockSource()
 * @todo None.
 * @bug 없음.
 */
void Clock::setUart5ClockSource(uartClkSrc_t src)
{
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_UART5SEL_Msk, src, CLK_CLKSEL2_UART5SEL_Pos);
}

/**
 * @details Writes `src` into `CLK->CLKSEL2.UART6SEL` using `setFieldData`.
 * @see Clock::setUart0ClockSource()
 * @todo None.
 * @bug 없음.
 */
void Clock::setUart6ClockSource(uartClkSrc_t src)
{
	setFieldData(CLK->CLKSEL2, CLK_CLKSEL2_UART6SEL_Msk, src, CLK_CLKSEL2_UART6SEL_Pos);
}

/**
 * @details Extracts `INDIV` (`M`), `FBDIV` (`N`), `OUTDIV` (`P`), `MODE`, and `FRAC` from the
 *          supplied Advanced PLL register snapshot and calculates its output frequency from HXT (24 MHz).
 *          Returns `0` when `PD == 1`, `M == 0`, or `P == 0`, and returns HXT when `BP == 1`.
 * @see Clock::enablePll()
 * @todo None.
 * @bug 없음.
 */
uint32_t Clock::calculatePllClockFrequency(PLL_T pll)
{
	uint32_t ctl0 = pll.CTL0;
	uint32_t ctl1 = pll.CTL1;

	// Return 0 when the PLL is in power-down mode.
	if (ctl1 & CLK_PLLnCTL1_PD_Msk)
		return 0;

	// Return HXT (24 MHz) directly when bypass mode is enabled.
	if (ctl1 & CLK_PLLnCTL1_BP_Msk)
		return getHxtFrequency();

	uint64_t fref = getHxtFrequency();
	uint32_t m = (ctl0 & CLK_PLLnCTL0_INDIV_Msk) >> CLK_PLLnCTL0_INDIV_Pos;
	uint32_t n = (ctl0 & CLK_PLLnCTL0_FBDIV_Msk) >> CLK_PLLnCTL0_FBDIV_Pos;
	uint32_t p = (ctl1 & CLK_PLLnCTL1_OUTDIV_Msk) >> CLK_PLLnCTL1_OUTDIV_Pos;
	pllMode_t mode = (pllMode_t)((ctl0 & CLK_PLLnCTL0_MODE_Msk) >> CLK_PLLnCTL0_MODE_Pos);

	if (m == 0 || p == 0)
		return 0;
	
	switch(mode)
	{
	case Clock::PLL_MODE_INTEGER :
		return (uint32_t)((fref * n) / (m * p));

	default :
		uint64_t frac = (ctl1 & CLK_PLLnCTL1_FRAC_Msk) >> CLK_PLLnCTL1_FRAC_Pos;
		// N.X = N + (FRAC / 2^24) = ((N << 24) + FRAC) / 2^24
		uint64_t fvco_shifted = fref * (((uint64_t)n << 24) + frac);
		return (uint32_t)((fvco_shifted >> 24) / (m * p));
	}
}

/**
 * @details Validates target Advanced PLL instance, divider field ranges, and MA35H0 frequency
 *          constraints (`FREF/M`, `FVCO`, `FOUT`, and `FMOD`/spread range for Spread Spectrum mode).
 *          Unlocks write-protected secure registers, places the PLL into power-down mode (`PD = 1`)
 *          as required before updating `CTL0`/`CTL1`/`CTL2`, writes the divider configuration while
 *          keeping `PD` asserted, clears `PD` to start locking, and polls the corresponding
 *          `CLK->STATUS` stable bit.
 * @see MA35H0 Series TRM Section 6.4.5 (PLL Settings and Operation Modes) and Section 6.4.12
 * @todo Protect the `unlockSecure()` sequence with interrupt masking and consider polling `HXTSTB`
 *       with a timeout instead of a single immediate check.
 * @bug `unlockSecure()` 구간에 인터럽트 마스킹이 없어, 시퀀스 도중 ISR이 다른 주소에 쓰기를 수행하면
 *      언락이 중단될 수 있습니다. 또한 `PD` 해제 직후 바로 잠그지 않고 `PLL_LOCK_TIMEOUT` 폴링 루프 동안
 *      언락 상태가 유지됩니다.
 */
error_t Clock::enablePll(PLL_T *pll, pllMode_t mode, uint32_t m, uint32_t n, uint32_t p, uint32_t frac, uint32_t ssrate, uint32_t slope)
{
	uint32_t stbMask;

	// Map target Advanced PLL pointer to its CLK->STATUS stability flag.
	// Note: PLL[3] (APLL) uses bit 10 and PLL[4] (EPLL) uses bit 9.
	if (pll == &CLK->PLL[2])
		stbMask = CLK_STATUS_DDRPLLSTB_Msk;
	else if (pll == &CLK->PLL[3])
		stbMask = CLK_STATUS_APLLSTB_Msk;
	else if (pll == &CLK->PLL[4])
		stbMask = CLK_STATUS_EPLLSTB_Msk;
	else if (pll == &CLK->PLL[5])
		stbMask = CLK_STATUS_VPLLSTB_Msk;
	else
		return error_t::WRONG_CONFIG;

	// Validate common divider register field bounds (INDIV: 1..63, FBDIV: 16..2047, OUTDIV: 1..7).
	if (m < 1 || m > 63 || n < 16 || n > 2047 || p < 1 || p > 7)
		return error_t::OUT_OF_RANGE;

	// Validate operation mode and mode-specific register field bounds.
	switch (mode)
	{
	case PLL_MODE_INTEGER:
		frac = 0;
		ssrate = 0;
		slope = 0;
		break;

	case PLL_MODE_FRACTIONAL:
		if (frac > 0xFFFFFFUL)
			return error_t::OUT_OF_RANGE;
		ssrate = 0;
		slope = 0;
		break;

	case PLL_MODE_SPREAD_SPECTRUM:
		if (frac > 0xFFFFFFUL || ssrate > 2047UL || slope > 0xFFFFFFUL)
			return error_t::OUT_OF_RANGE;
		break;

	default:
		return error_t::UNSUPPORTED_MODE;
	}

	// Ensure HXT (24 MHz reference clock) is stable before configuring the PLL.
	if (!(CLK->STATUS & CLK_STATUS_HXTSTB_Msk))
		return error_t::CLK_SRC_NOT_READY;

	uint64_t fref = getHxtFrequency();
	uint64_t fpfd = fref / m;
	uint64_t fpfdMin = (mode == PLL_MODE_INTEGER) ? APLL_FPFD_INT_MIN : APLL_FPFD_FRAC_MIN;

	// Verify PFD input frequency constraint:
	// Integer mode: 1 MHz <= FREF/M <= 40 MHz
	// Fractional / Spread Spectrum mode: 10 MHz <= FREF/M <= 40 MHz
	if (fpfd < fpfdMin || fpfd > APLL_FPFD_MAX)
		return error_t::WRONG_CLOCK_FREQUENCY;

	// Compute FVCO and FOUT using 64-bit arithmetic to avoid overflow.
	uint64_t dn = ((uint64_t)n << 24) + frac;
	uint64_t fvco = (mode == PLL_MODE_INTEGER)
	                ? ((fref * n) / m)
	                : ((fref * dn) / ((uint64_t)m << 24));
	uint64_t fout = fvco / p;

	// Verify VCO (600 MHz ~ 2400 MHz) and output (85.7 MHz ~ 2400 MHz) constraints.
	if (fvco < APLL_FVCO_MIN || fvco > APLL_FVCO_MAX)
		return error_t::WRONG_CLOCK_FREQUENCY;

	if (fout < APLL_FOUT_MIN || fout > APLL_FOUT_MAX)
		return error_t::WRONG_CLOCK_FREQUENCY;

	// Verify Spread Spectrum modulation frequency (15 kHz ~ 50 kHz) and down-spread range (<= 3%).
	if (mode == PLL_MODE_SPREAD_SPECTRUM)
	{
		uint64_t ss = (uint64_t)ssrate + 1ULL;
		uint64_t fmod = fref / ((uint64_t)m * ss * 2ULL);
		if (fmod < APLL_FMOD_MIN || fmod > APLL_FMOD_MAX)
			return error_t::WRONG_CLOCK_FREQUENCY;

		// Maximum SLOPE for 3% down-spreading (+1 LSB tolerance for integer rounding).
		uint64_t maxSlope = (dn * 3ULL) / (100ULL * ss) + 1ULL;
		if (slope > maxSlope)
			return error_t::OUT_OF_RANGE;
	}

	uint32_t ctl0 = ((ssrate << CLK_PLLnCTL0_SSRATE_Pos) & CLK_PLLnCTL0_SSRATE_Msk) |
	                (((uint32_t)mode << CLK_PLLnCTL0_MODE_Pos) & CLK_PLLnCTL0_MODE_Msk) |
	                ((m << CLK_PLLnCTL0_INDIV_Pos) & CLK_PLLnCTL0_INDIV_Msk) |
	                ((n << CLK_PLLnCTL0_FBDIV_Pos) & CLK_PLLnCTL0_FBDIV_Msk);

	uint32_t ctl1 = ((frac << CLK_PLLnCTL1_FRAC_Pos) & CLK_PLLnCTL1_FRAC_Msk) |
	                ((p << CLK_PLLnCTL1_OUTDIV_Pos) & CLK_PLLnCTL1_OUTDIV_Msk); // BP = 0, PD = 0

	uint32_t ctl2 = (slope << CLK_PLLnCTL2_SLOPE_Pos) & CLK_PLLnCTL2_SLOPE_Msk;

	unlockSecure();

	// TRM requirement: CTL0/CTL1/CTL2 can only be modified while PD (CTL1[0]) is set.
	pll->CTL1 |= CLK_PLLnCTL1_PD_Msk;
	__DSB();

	pll->CTL0 = ctl0;
	pll->CTL2 = ctl2;
	pll->CTL1 = ctl1 | CLK_PLLnCTL1_PD_Msk;
	__DSB();

	// Clear PD bit to power up the PLL and begin lock acquisition.
	pll->CTL1 = ctl1;
	__DSB();

	error_t result = error_t::TIMEOUT;
	for (uint32_t i = 0; i < PLL_LOCK_TIMEOUT; i++)
	{
		if (CLK->STATUS & stbMask)
		{
			result = error_t::ERROR_NONE;
			break;
		}
	}

	lockSecure();
	return result;
}

/**
 * @details Updates `SYS->MISCFCR0.DDRCGDIS` (`!en`) inside a secure unlock/lock block.
 *          Passing `false` sets `DDRCGDIS = 1` to bypass DDR controller core clock gating before
 *          accessing uMCTL2 APB registers.
 * @see MA35H0 Series TRM Section 6.2 (SYS_MISCFCR0)
 * @todo Protect the `unlockSecure()` sequence with interrupt masking.
 * @bug `unlockSecure()` 구간에 인터럽트 마스킹이 없습니다.
 */
void Clock::enableDdrControllerCoreClockGating(bool en)
{
	unlockSecure();
	// DDRCGDIS is active-high disable: !en == 1 bypasses DDR core clock gating.
	setBitData(SYS->MISCFCR0, !en, SYS_MISCFCR0_DDRCGDIS_Pos);
	lockSecure();
}

/**
 * @details Wrapper that delegates DDR-PLL (`CLK->PLL[2]`) configuration to `Clock::enablePll()`.
 * @see Clock::enablePll()
 * @todo None.
 * @bug 없음.
 */
error_t Clock::enableDdrpll(pllMode_t mode, uint32_t m, uint32_t n, uint32_t p, uint32_t frac, uint32_t ssrate, uint32_t slope)
{
	return enablePll(&CLK->PLL[2], mode, m, n, p, frac, ssrate, slope);
}

/**
 * @details Wrapper that delegates EPLL (`CLK->PLL[4]`) configuration to `Clock::enablePll()`.
 * @see Clock::enablePll()
 * @todo None.
 * @bug 없음.
 */
error_t Clock::enableEpll(pllMode_t mode, uint32_t m, uint32_t n, uint32_t p, uint32_t frac, uint32_t ssrate, uint32_t slope)
{
	return enablePll(&CLK->PLL[4], mode, m, n, p, frac, ssrate, slope);
}

/**
 * @details Validates `position <= 30`, masks core interrupts to keep the `SYS->RLKTZS` unlock
 *          sequence atomic, updates `SYS->IPRST0[position]`, executes `__DSB()`, re-locks secure
 *          registers, and restores interrupts. When `en == false`, polls `SYS->IPRST0[position]`
 *          until cleared (handling hardware-delayed release such as `MCTLPRST`'s 128-PCLK sequence)
 *          or returns `error_t::TIMEOUT`.
 * @see MA35H0 Series TRM Section 6.2 (SYS_IPRST0)
 * @todo Factor shared reset logic across `setIpRst0` ~ `setIpRst3` into a helper.
 * @bug `SYS->RLKTZS`만 언락하므로, `SSPCC_PSSETx`에서 TZNS 속성으로 설정된 주변장치의 리셋 비트는
 *      Secure 상태에서 `SYS->RLKTZS`를 통해 변경할 수 없습니다.
 */
error_t Clock::setIpRst0(uint8_t position, bool en)
{
	if (position > 30)
		return error_t::OUT_OF_RANGE;

	// Save interrupt state and disable IRQs so the unlock sequence cannot be interrupted.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();

	unlockSecure();
	setBitData(SYS->IPRST0, en, position);
	__DSB();
	lockSecure();

	__setCoreInterruptStatus(primask);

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

/**
 * @details Validates `position <= 30`, masks core interrupts around the `SYS->RLKTZS` unlock and
 *          `SYS->IPRST1` write, issues `__DSB()`, re-locks and restores interrupts, and polls until
 *          cleared when `en == false`.
 * @see MA35H0 Series TRM Section 6.2 (SYS_IPRST1)
 * @todo Factor shared reset logic across `setIpRst0` ~ `setIpRst3` into a helper.
 * @bug `SYS->RLKTZS`만 언락하므로, `SSPCC_PSSETx`에서 TZNS 속성으로 설정된 주변장치의 리셋 비트는
 *      Secure 상태에서 `SYS->RLKTZS`를 통해 변경할 수 없습니다.
 */
error_t Clock::setIpRst1(uint8_t position, bool en)
{
	if (position > 30)
		return error_t::OUT_OF_RANGE;

	// Save interrupt state and disable IRQs so the unlock sequence cannot be interrupted.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();

	unlockSecure();
	setBitData(SYS->IPRST1, en, position);
	__DSB();
	lockSecure();

	__setCoreInterruptStatus(primask);

	// On reset release, poll until the target reset bit reads back as 0.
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

/**
 * @details Validates `position <= 30`, masks core interrupts around the `SYS->RLKTZS` unlock and
 *          `SYS->IPRST2` write, issues `__DSB()`, re-locks and restores interrupts, and polls until
 *          cleared when `en == false`.
 * @see MA35H0 Series TRM Section 6.2 (SYS_IPRST2)
 * @todo Support bit 31 (`ADC0RST`) using an unsigned mask (`1UL << position`).
 * @bug `position > 30` 검사로 인해 유효한 비트 31(`SYS_IPRST2_ADC0RST_Pos`)이 거부됩니다.
 *      비트 31을 허용하려면 부호 있는 `1 << position`을 사용하는 `setBitData` 대신 `1UL << position`을
 *      사용해야 합니다. 또한 `SYS->RLKTZS`만 언락하므로 TZNS 속성 주변장치는 Secure 상태에서 리셋할 수 없습니다.
 */
error_t Clock::setIpRst2(uint8_t position, bool en)
{
	if (position > 30)
		return error_t::OUT_OF_RANGE;

	// Save interrupt state and disable IRQs so the unlock sequence cannot be interrupted.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();

	unlockSecure();
	setBitData(SYS->IPRST2, en, position);
	__DSB();
	lockSecure();

	__setCoreInterruptStatus(primask);

	// On reset release, poll until the target reset bit reads back as 0.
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

/**
 * @details Validates `position <= 30`, masks core interrupts around the `SYS->RLKTZS` unlock and
 *          `SYS->IPRST3` write, issues `__DSB()`, re-locks and restores interrupts, and polls until
 *          cleared when `en == false`.
 * @see MA35H0 Series TRM Section 6.2 (SYS_IPRST3)
 * @todo Support bit 31 (`SSPCCRST`) using an unsigned mask (`1UL << position`).
 * @bug `position > 30` 검사로 인해 유효한 비트 31(`SYS_IPRST3_SSPCCRST_Pos`)이 거부됩니다.
 *      비트 31을 허용하려면 부호 있는 `1 << position`을 사용하는 `setBitData` 대신 `1UL << position`을
 *      사용해야 합니다. 또한 `SYS->RLKTZS`만 언락하므로 TZNS 속성 주변장치는 Secure 상태에서 리셋할 수 없습니다.
 */
error_t Clock::setIpRst3(uint8_t position, bool en)
{
	if (position > 30)
		return error_t::OUT_OF_RANGE;

	// Save interrupt state and disable IRQs so the unlock sequence cannot be interrupted.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();

	unlockSecure();
	setBitData(SYS->IPRST3, en, position);
	__DSB();
	lockSecure();

	__setCoreInterruptStatus(primask);

	// On reset release, poll until the target reset bit reads back as 0.
	if(!en)
	{
		for(uint32_t i = 0; i < 1000000UL; i++)
		{
			if(!getBitData(SYS->IPRST3, position))
				return error_t::ERROR_NONE;
		}
		return error_t::TIMEOUT;
	}

	return error_t::ERROR_NONE;
}

#endif

