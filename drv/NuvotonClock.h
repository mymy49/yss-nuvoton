/*
 * Copyright (c) 2024 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_CLASS_CLOCK_NUVOTON__H_
#define YSS_CLASS_CLOCK_NUVOTON__H_

#include <yss/error.h>
#include <drv/Drv.h>

/**
 * @file NuvotonClock.h
 * @brief Clock controller driver class header file for Nuvoton MCUs.
 */

/**
 * @class Clock
 * @brief Clock controller driver class for managing oscillators, PLLs, system/bus clocks, and peripheral resets.
 * @details
 * Inherits from `Drv` (in the `yss` core submodule) and provides target-specific interfaces
 * for Nuvoton M251, M4xx, and MA35H0 families. On MA35H0, it supports querying oscillator,
 * PLL, and bus frequencies, configuring Advanced PLLs (DDR-PLL, EPLL), controlling SYSCLK/APB
 * clock gates, selecting UART clock sources, managing DDR core clock gating, and asserting or
 * releasing peripheral resets (`SYS_IPRST0` ~ `SYS_IPRST3`).
 *
 * @code{.cpp}
 * // Example from bootloader/App/src/bsp.cpp (MA35H0)
 * clock.lock();
 * error_t result = clock.enableEpll(); // 500 MHz (SYSCLK0 = 250 MHz)
 * if (result == error_t::ERROR_NONE)
 *     result = clock.enableDdrpll(Clock::PLL_MODE_INTEGER, 1, 50, 6); // 200 MHz
 * if (result == error_t::ERROR_NONE)
 * {
 *     clock.enableSysclk0Clock(CLK_SYSCLK0_DDR0CKEN_Pos);
 *     clock.enableSysclk0Clock(CLK_SYSCLK0_DDR6CKEN_Pos);
 *     clock.enableApb0Clock(CLK_APBCLK0_DDRPCKEN_Pos);
 *     clock.enableApb2Clock(CLK_APBCLK2_SSMCCEN_Pos);
 *     clock.enableDdrControllerCoreClockGating(false);
 * }
 * clock.unlock();
 * @endcode
 * @author Yoon-Ki Hong
 * @date 2026-12-27
 */
class Clock : public Drv
{
public:
#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief Enables the External High Speed Crystal Oscillator (HXT).
	 *
	 * @param[in] hseHz The frequency of the external crystal in Hz.
	 * @return error_t Returns an error code (ERROR_NONE on success).
	 */
	error_t enableHxt(uint32_t hseHz);
#endif

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief Enables or disables the High-speed Internal RC Oscillator (HIRC).
	 *
	 * @param[in] en If set to true, enables HIRC; otherwise disables it.
	 * @return error_t Returns an error code (ERROR_NONE on success).
	 */
	error_t enableHirc(bool en);
#endif

#if defined(__M251_SUBFAMILY)
	/**
	 * @brief Enables or disables the Medium-speed Internal RC Oscillator (MIRC).
	 * @note Only available on M251 subfamily MCUs.
	 *
	 * @param[in] en If set to true, enables MIRC; otherwise disables it.
	 * @return error_t Returns an error code (ERROR_NONE on success).
	 */
	error_t enableMirc(bool en);
#endif

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief Enables or disables the Low-speed Internal RC Oscillator (LIRC).
	 *
	 * @param[in] en If set to true, enables LIRC; otherwise disables it.
	 * @return error_t Returns an error code (ERROR_NONE on success).
	 */
	error_t enableLirc(bool en);
#endif

	/**
	 * @brief Gets the frequency of the High-speed Internal RC Oscillator (HIRC).
	 *
	 * @return uint32_t HIRC frequency in Hz.
	 */
	uint32_t getHircFrequency();
	
	/**
	 * @brief Gets the frequency of the External High Speed Crystal Oscillator (HXT).
	 *
	 * @return uint32_t HXT frequency in Hz.
	 */
	uint32_t getHxtFrequency();
	
	/**
	 * @brief Gets the frequency of the Low-speed Internal RC Oscillator (LIRC).
	 *
	 * @return uint32_t LIRC frequency in Hz.
	 */
	uint32_t getLircFrequency();

#if defined(__M251_SUBFAMILY)
	/**
	 * @brief Gets the frequency of the Medium-speed Internal RC Oscillator (MIRC).
	 * @note Only available on M251 subfamily MCUs.
	 *
	 * @return uint32_t MIRC frequency in Hz.
	 */
	uint32_t getMircFrequency();
#endif

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief Gets the configured PLL output frequency.
	 *
	 * @return uint32_t PLL frequency in Hz.
	 */
	uint32_t getPllFrequency();
#endif
	
#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief Gets the current HCLK (system clock) frequency.
	 *
	 * @return uint32_t HCLK frequency in Hz.
	 */
	uint32_t getHclkClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getCaClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getSysclk0ClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getSysclk1ClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getCapllClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getDdrpllClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getEpllClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getSyspllClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getApllClockFrequency();
#endif

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY) || defined(__MA35H0_FAMILY)
	/**
	 * @brief Gets the APB0 bus clock frequency.
	 *
	 * @return uint32_t APB0 clock frequency in Hz.
	 */
	uint32_t getApb0ClockFrequency();
#endif
	
#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY) || defined(__MA35H0_FAMILY)
	/**
	 * @brief Gets the APB1 bus clock frequency.
	 *
	 * @return uint32_t APB1 clock frequency in Hz.
	 */
	uint32_t getApb1ClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getApb2ClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getApb3ClockFrequency();
#endif

#if defined(__MA35H0_FAMILY)
	uint32_t getApb4ClockFrequency();
#endif

	/**
	 * @brief PLL clock source enumeration.
	 */
#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
#if defined(__M251_SUBFAMILY)
	typedef enum
	{
		PLL_SRC_HXT = 0,    ///< External High Speed Crystal Oscillator (HXT)
		PLL_SRC_HIRC,       ///< High-speed Internal RC Oscillator (HIRC)
		PLL_SRC_HXT2,       ///< Alternate External High Speed Clock Source
		PLL_SRC_MIRC        ///< Medium-speed Internal RC Oscillator (MIRC)
	}pllSrc_t;
#elif defined(__M4xx_FAMILY)
	typedef enum
	{
		PLL_SRC_HXT = 0,    ///< External High Speed Crystal Oscillator (HXT)
		PLL_SRC_HIRC,       ///< High-speed Internal RC Oscillator (HIRC)
	}pllSrc_t;
#endif	

	/**
	 * @brief Enables the Phase Locked Loop (PLL).
	 * @details The output clock frequency is calculated as:
	 * \f[ F_{OUT} = F_{IN} \times \frac{2 \times (fbdiv + 2)}{NO} \f]
	 * where \f$ NO \f$ is determined by outdiv:
	 * - outdiv = 0: \f$ NO = 1 \f$
	 * - outdiv = 1 or 2: \f$ NO = 2 \f$
	 * - outdiv = 3: \f$ NO = 4 \f$
	 *
	 * @param[in] src The PLL input reference clock source.
	 * @param[in] indiv Input clock divisor (0 ~ 63).
	 * @param[in] fbdiv Feedback multiplier divisor (0 ~ 512).
	 * @param[in] outdiv Output clock divider selector (0 ~ 3).
	 * @return error_t Returns an error code (ERROR_NONE on success).
	 */
	error_t enablePll(pllSrc_t src, uint8_t indiv, uint16_t fbdiv, uint8_t outdiv);
#elif defined(__MA35H0_FAMILY)
	/**
	 * @brief Advanced PLL operation mode enumeration for MA35H0 (PLL2 ~ PLL5).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 */
	enum pllMode_t
	{
		PLL_MODE_INTEGER = 0,		///< Integer mode (CLK_PLLxCTL0.MODE = 00b)
		PLL_MODE_FRACTIONAL,		///< Fractional mode (CLK_PLLxCTL0.MODE = 01b)
		PLL_MODE_SPREAD_SPECTRUM,	///< Spread Spectrum mode (CLK_PLLxCTL0.MODE = 10b)		
	};
#endif

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Configures and enables DDR-PLL (`CLK->PLL[2]`).
	 * @param[in] mode PLL operation mode (Integer, Fractional, or Spread Spectrum).
	 * @param[in] m Reference input divider factor INDIV (1 ~ 63).
	 * @param[in] n Feedback divider integer factor FBDIV (16 ~ 2047).
	 * @param[in] p Output divider factor OUTDIV (1 ~ 7).
	 * @param[in] frac Fractional divider value FRAC[23:0] (0 ~ 0xFFFFFF).
	 * @param[in] ssrate Spread spectrum step factor SSRATE[10:0] (0 ~ 2047).
	 * @param[in] slope Spread spectrum slope factor SLOPE[23:0] (0 ~ 0xFFFFFF).
	 * @return error_t Returns `ERROR_NONE` on success, or an error code on invalid parameters, unstable HXT, or lock timeout.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Must not be called while active DDR memory accesses are in progress, as DDR-PLL is temporarily powered down during reconfiguration.
	 * @note Uses HXT (24 MHz) as the PLL reference clock.
	 * @pre HXT (24 MHz) must be enabled and stable (`CLK_STATUS_HXTSTB_Msk`).
	 * @post DDR-PLL is enabled and locked (`CLK_STATUS_DDRPLLSTB_Msk == 1`) when `ERROR_NONE` is returned.
	 * @deprecated None.
	 */
	error_t enableDdrpll(pllMode_t mode, uint32_t m, uint32_t n, uint32_t p, uint32_t frac = 0, uint32_t ssrate = 0, uint32_t slope = 0);
#endif

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Configures and enables EPLL (`CLK->PLL[4]`), defaulting to 500 MHz (Integer mode: M=6, N=250, P=2).
	 * @param[in] mode PLL operation mode (default: `PLL_MODE_INTEGER`).
	 * @param[in] m Reference input divider factor INDIV (1 ~ 63, default: 6).
	 * @param[in] n Feedback divider integer factor FBDIV (16 ~ 2047, default: 250).
	 * @param[in] p Output divider factor OUTDIV (1 ~ 7, default: 2).
	 * @param[in] frac Fractional divider value FRAC[23:0] (0 ~ 0xFFFFFF, default: 0).
	 * @param[in] ssrate Spread spectrum step factor SSRATE[10:0] (0 ~ 2047, default: 0).
	 * @param[in] slope Spread spectrum slope factor SLOPE[23:0] (0 ~ 0xFFFFFF, default: 0).
	 * @return error_t Returns `ERROR_NONE` on success, or an error code on invalid parameters, unstable HXT, or lock timeout.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Reconfiguring EPLL temporarily powers it down; avoid calling while `SYSCLK0`-clocked peripherals (GFX, VC8000, DCUltra, EMAC) are active.
	 * @note Default parameters match the MA35H0 hardware reset configuration (500 MHz EPLL, yielding 250 MHz `SYSCLK0` when `SYSCK0SEL == 0`).
	 * @pre HXT (24 MHz) must be enabled and stable (`CLK_STATUS_HXTSTB_Msk`).
	 * @post EPLL is enabled and locked (`CLK_STATUS_EPLLSTB_Msk == 1`) when `ERROR_NONE` is returned.
	 * @deprecated None.
	 */
	error_t enableEpll(pllMode_t mode = PLL_MODE_INTEGER, uint32_t m = 6, uint32_t n = 250, uint32_t p = 2, uint32_t frac = 0, uint32_t ssrate = 0, uint32_t slope = 0);
#endif

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief HCLK clock source enumeration.
	 */
	enum hclkSrc_t
	{
#if defined(__M251_SUBFAMILY)
		HCLK_SRC_HXT = 0,   ///< External High Speed Crystal Oscillator (HXT)
		HCLK_SRC_LXT,       ///< External Low Speed Crystal Oscillator (LXT)
		HCLK_SRC_PLL,       ///< Phase Locked Loop (PLL)
		HCLK_SRC_LRIC,      ///< Low-speed Internal RC Oscillator (LIRC)
		HCLK_SRC_MIRC = 5,  ///< Medium-speed Internal RC Oscillator (MIRC)
		HCLK_SRC_HIRC = 7   ///< High-speed Internal RC Oscillator (HIRC)
#elif defined(__M43x_SUBFAMILY) || defined(__M46x_SUBFAMILY)
		HCLK_SRC_HXT = 0,   ///< External High Speed Crystal Oscillator (HXT)
		HCLK_SRC_LXT,       ///< External Low Speed Crystal Oscillator (LXT)
		HCLK_SRC_PLL,       ///< Phase Locked Loop (PLL)
		HCLK_SRC_LRIC,      ///< Low-speed Internal RC Oscillator (LIRC)
		HCLK_SRC_HIRC = 7   ///< High-speed Internal RC Oscillator (HIRC)
#endif
	};
	
	/**
	 * @brief Configures the clock sources and prescalers for HCLK and PCLKs.
	 * @details This function automatically configures the internal Flash memory access latency cycles.
	 *
	 * @param[in] src Clock source for HCLK.
	 * @param[in] hclkDiv Divisor for HCLK. Must be 0 if PLL is selected as the HCLK source.
	 * @param[in] pclk0Div Divisor for PCLK0 (scaled down from HCLK).
	 * @param[in] pclk1Div Divisor for PCLK1 (scaled down from HCLK).
	 * @return error_t Returns an error code (ERROR_NONE on success).
	 *
	 * @note
	 * For M483 / M46x series, PCLK0 and PCLK1 clock frequencies must not exceed 96 MHz.
	 */
	error_t setHclkClockSource(hclkSrc_t src, uint8_t hclkDiv, uint8_t pclk0Div, uint8_t pclk1Div);
#endif	

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Enables or disables a peripheral clock gate in `CLK->SYSCLK0`.
	 * @param[in] position Bit position in `CLK->SYSCLK0` corresponding to the target peripheral.
	 * @param[in] en Set to `true` to enable the clock gate; `false` to disable it (default: `true`).
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Caller should hold `clock.lock()` in multithreaded contexts; secure register unlock is not interrupt-masked internally.
	 * @note Automatically unlocks and re-locks `SYS->RLKTZS` for write-protected bits (positions 1 ~ 5).
	 * @pre None.
	 * @post The selected bit in `CLK->SYSCLK0` is updated to match `en`.
	 * @deprecated None.
	 */
	void enableSysclk0Clock(uint32_t position, bool en = true);
#endif

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Enables or disables a peripheral clock gate in `CLK->SYSCLK1`.
	 * @param[in] position Bit position in `CLK->SYSCLK1` corresponding to the target peripheral.
	 * @param[in] en Set to `true` to enable the clock gate; `false` to disable it (default: `true`).
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Caller should hold `clock.lock()` in multithreaded contexts; secure register unlock is not interrupt-masked internally.
	 * @note Unlocks and re-locks `SYS->RLKTZS` for selected write-protected bits.
	 * @pre None.
	 * @post The selected bit in `CLK->SYSCLK1` is updated to match `en`.
	 * @deprecated None.
	 */
	void enableSysclk1Clock(uint32_t position, bool en = true);
#endif

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief Enables or disables a clock gate on the AHB0 bus.
	 * @note On MCUs without explicit AHB0/AHB1 divisions, this maps to the general AHB bus clock gate.
	 *
	 * @param[in] position The bit position in the clock enable register corresponding to the peripheral.
	 * @param[in] en If set to true, enables the clock gate; otherwise disables it.
	 */
	void enableAhb0Clock(uint32_t position, bool en = true);
#endif	

#if defined(__M4xx_FAMILY)
	/**
	 * @brief Enables or disables a clock gate on the AHB1 bus.
	 *
	 * @param[in] position The bit position in the clock enable register corresponding to the peripheral.
	 * @param[in] en If set to true, enables the clock gate; otherwise disables it.
	 */
	void enableAhb1Clock(uint32_t position, bool en = true);
#endif	

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY) || defined(__MA35H0_FAMILY)
	/**
	 * @brief Enables or disables a clock gate on the APB0 bus.
	 *
	 * @param[in] position The bit position in the clock enable register corresponding to the peripheral.
	 * @param[in] en If set to true, enables the clock gate; otherwise disables it.
	 */
	void enableApb0Clock(uint32_t position, bool en = true);
#endif	

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY) || defined(__MA35H0_FAMILY)
	/**
	 * @brief Enables or disables a clock gate on the APB1 bus.
	 *
	 * @param[in] position The bit position in the clock enable register corresponding to the peripheral.
	 * @param[in] en If set to true, enables the clock gate; otherwise disables it.
	 */
	void enableApb1Clock(uint32_t position, bool en = true);
#endif	

#if defined(__M4xx_FAMILY) || defined(__MA35H0_FAMILY)
	/**
	 * @brief Enables or disables a clock gate on the APB2 bus.
	 *
	 * @param[in] position The bit position in the clock enable register corresponding to the peripheral.
	 * @param[in] en If set to true, enables the clock gate; otherwise disables it.
	 */
	void enableApb2Clock(uint32_t position, bool en = true);
#endif	

#if defined(__M251_SUBFAMILY)
	/**
	 * @brief Cortex-M23 SysTick external clock source enumeration for M251 (`CLK->CLKSEL0.STCLKSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum sysTickClkSrc_t
	{
		SYSTICK_CLK_SRC_HXT = 0,        ///< External high-speed crystal oscillator (HXT)
		SYSTICK_CLK_SRC_LXT = 1,        ///< External 32.768 kHz low-speed crystal oscillator (LXT)
		SYSTICK_CLK_SRC_HXT_DIV2 = 2,   ///< HXT divided by 2
		SYSTICK_CLK_SRC_HCLK_DIV2 = 3,  ///< HCLK divided by 2
		SYSTICK_CLK_SRC_HIRC_DIV2 = 7   ///< HIRC divided by 2
	};

	/**
	 * @brief Selects the Cortex-M23 SysTick external clock source (`CLK->CLKSEL0.STCLKSEL`).
	 * @param[in] src Target SysTick clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning After `initializeYss()` has been called, this function must be called within `clock.lock()` and `clock.unlock()`. When `SysTick->CTRL.CLKSOURCE == 0`, the selected clock must not exceed `HCLK / 2`.
	 * @note Modifies write-protected `CLK_CLKSEL0_STCLKSEL_Msk` via `unlockSecure()` / `lockSecure()`.
	 * @pre Target clock source must be enabled and stable.
	 * @post `CLK->CLKSEL0.STCLKSEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setSysTickClockSource(sysTickClkSrc_t src);

	/**
	 * @brief USB Device (USBD) clock source enumeration for M251 (`CLK->CLKSEL0.USBDSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum usbdClkSrc_t
	{
		USBD_CLK_SRC_HIRC = 0,          ///< 48 MHz internal high-speed RC oscillator (HIRC)
		USBD_CLK_SRC_PLL = 1            ///< PLL divided output (`PLL / (USBDIV + 1)`)
	};

	/**
	 * @brief Selects the USB Device (USBD) clock source (`CLK->CLKSEL0.USBDSEL`).
	 * @param[in] src Target USBD clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning After `initializeYss()` has been called, this function must be called within `clock.lock()` and `clock.unlock()`. Ensure the selected source supplies 48 MHz for USB full-speed operation.
	 * @note Modifies write-protected `CLK_CLKSEL0_USBDSEL_Msk` via `unlockSecure()` / `lockSecure()`.
	 * @pre Target clock source must be enabled and stable.
	 * @post `CLK->CLKSEL0.USBDSEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setUsbdClockSource(usbdClkSrc_t src);

	/**
	 * @brief Watchdog Timer (WDT) clock source enumeration for M251 (`CLK->CLKSEL1.WDTSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum wdtClkSrc_t
	{
		WDT_CLK_SRC_LXT = 1,            ///< External 32.768 kHz low-speed crystal oscillator (LXT)
		WDT_CLK_SRC_HCLK_DIV2048 = 2,   ///< HCLK divided by 2048
		WDT_CLK_SRC_LIRC = 3            ///< Internal 38.4 kHz low-speed RC oscillator (LIRC)
	};

	/**
	 * @brief Selects the Watchdog Timer (WDT) clock source (`CLK->CLKSEL1.WDTSEL`).
	 * @param[in] src Target WDT clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning After `initializeYss()` has been called, this function must be called within `clock.lock()` and `clock.unlock()`. Forced to LIRC (`3`) when `CONFIG0[31]`, `CONFIG0[4]`, and `CONFIG0[3]` are all 1.
	 * @note Modifies write-protected `CLK_CLKSEL1_WDTSEL_Msk` via `unlockSecure()` / `lockSecure()`.
	 * @pre Target clock source must be enabled and stable.
	 * @post `CLK->CLKSEL1.WDTSEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setWdtClockSource(wdtClkSrc_t src);

	/**
	 * @brief Window Watchdog Timer (WWDT) clock source enumeration for M251 (`CLK->CLKSEL1.WWDTSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum wwdtClkSrc_t
	{
		WWDT_CLK_SRC_HCLK_DIV2048 = 2,  ///< HCLK divided by 2048
		WWDT_CLK_SRC_LIRC = 3           ///< Internal 38.4 kHz low-speed RC oscillator (LIRC)
	};

	/**
	 * @brief Selects the Window Watchdog Timer (WWDT) clock source (`CLK->CLKSEL1.WWDTSEL`).
	 * @param[in] src Target WWDT clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning After `initializeYss()` has been called, this function must be called within `clock.lock()` and `clock.unlock()`.
	 * @note Modifies write-protected `CLK_CLKSEL1_WWDTSEL_Msk` via `unlockSecure()` / `lockSecure()`.
	 * @pre Target clock source must be enabled and stable.
	 * @post `CLK->CLKSEL1.WWDTSEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setWwdtClockSource(wwdtClkSrc_t src);

	/**
	 * @brief Clock Output (CLKO) clock source enumeration for M251 (`CLK->CLKSEL1.CLKOSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum clkoClkSrc_t
	{
		CLKO_CLK_SRC_HXT = 0,           ///< External 4~32 MHz high-speed crystal oscillator (HXT)
		CLKO_CLK_SRC_LXT = 1,           ///< External 32.768 kHz low-speed crystal oscillator (LXT)
		CLKO_CLK_SRC_HCLK = 2,          ///< System HCLK
		CLKO_CLK_SRC_HIRC = 3,          ///< 48 MHz internal high-speed RC oscillator (HIRC)
		CLKO_CLK_SRC_LIRC = 4,          ///< 38.4 kHz internal low-speed RC oscillator (LIRC)
		CLKO_CLK_SRC_MIRC = 5,          ///< 4 MHz internal medium-speed RC oscillator (MIRC)
		CLKO_CLK_SRC_PLL = 6,           ///< PLL output clock
		CLKO_CLK_SRC_SOF = 7            ///< Internal USB SOF synchronous clock
	};

	/**
	 * @brief Selects the Clock Output (CLKO) clock source (`CLK->CLKSEL1.CLKOSEL`).
	 * @param[in] src Target CLKO clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the current and target clock sources are running when switching.
	 * @note Modifies `CLK_CLKSEL1_CLKOSEL_Msk`.
	 * @pre Target clock source must be enabled and stable.
	 * @post `CLK->CLKSEL1.CLKOSEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setClkoClockSource(clkoClkSrc_t src);
#endif

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief UART peripheral clock source enumeration for MA35H0 (`CLK->CLKSEL2`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 */
	enum uartClkSrc_t
	{
		UART_CLK_SRC_HXT = 0,               ///< 24 MHz external high-speed crystal oscillator (HXT)
		UART_CLK_SRC_SYSCLK_DIVIDED_BY_2    ///< SYSCLK1 divided by 2 (CLKSEL2 UARTxSEL = 01b)
	};
#elif defined(__M251_SUBFAMILY)
	/**
	 * @brief UART peripheral clock source enumeration for M251 (`CLK->CLKSEL1`, `CLK->CLKSEL3`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum uartClkSrc_t
	{
		UART_CLK_SRC_HXT = 0,               ///< External 4~32 MHz high-speed crystal oscillator (HXT)
		UART_CLK_SRC_PLL = 1,               ///< PLL output clock
		UART_CLK_SRC_LXT = 2,               ///< External 32.768 kHz low-speed crystal oscillator (LXT)
		UART_CLK_SRC_HIRC = 3,              ///< 48 MHz internal high-speed RC oscillator (HIRC)
		UART_CLK_SRC_PCLK = 4,              ///< APB clock (PCLK0 for UART0/UART2, PCLK1 for UART1/UART3)
		UART_CLK_SRC_PCLK0 = 4,             ///< Alias for `UART_CLK_SRC_PCLK` (UART0/UART2)
		UART_CLK_SRC_PCLK1 = 4,             ///< Alias for `UART_CLK_SRC_PCLK` (UART1/UART3)
		UART_CLK_SRC_LIRC = 5               ///< 38.4 kHz internal low-speed RC oscillator (LIRC)
	};
#endif	

#if defined(__MA35H0_FAMILY) || defined(__M251_SUBFAMILY)
	/**
	 * @brief Selects the clock source for UART0 (`CLK->CLKSEL2.UART0SEL` on MA35H0, `CLK->CLKSEL1.UART0SEL` on M251).
	 * @param[in] src Target UART clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_UART0SEL_Msk` (MA35H0) or `CLK_CLKSEL1_UART0SEL_Msk` (M251).
	 * @pre Target clock source must be running and stable.
	 * @post UART0 clock source field is updated to `src`.
	 * @deprecated None.
	 */
	void setUart0ClockSource(uartClkSrc_t src);
#endif	

#if defined(__M251_SUBFAMILY)
	/**
	 * @brief Selects the clock source for UART1 (`CLK->CLKSEL1.UART1SEL`).
	 * @param[in] src Target UART clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL1_UART1SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post UART1 clock source field is updated to `src`.
	 * @deprecated None.
	 */
	void setUart1ClockSource(uartClkSrc_t src);

	/**
	 * @brief Selects the clock source for UART2 (`CLK->CLKSEL3.UART2SEL`).
	 * @param[in] src Target UART clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL3_UART2SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post UART2 clock source field is updated to `src`.
	 * @deprecated None.
	 */
	void setUart2ClockSource(uartClkSrc_t src);

	/**
	 * @brief Selects the clock source for UART3 (`CLK->CLKSEL3.UART3SEL`).
	 * @param[in] src Target UART clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL3_UART3SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post UART3 clock source field is updated to `src`.
	 * @deprecated None.
	 */
	void setUart3ClockSource(uartClkSrc_t src);
#endif

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Selects the clock source for UART4 (`CLK->CLKSEL2.UART4SEL`).
	 * @param[in] src Target UART clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_UART4SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post UART4 clock source field is updated to `src`.
	 * @deprecated None.
	 */
	void setUart4ClockSource(uartClkSrc_t src);
#endif	

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Selects the clock source for UART5 (`CLK->CLKSEL2.UART5SEL`).
	 * @param[in] src Target UART clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_UART5SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post UART5 clock source field is updated to `src`.
	 * @deprecated None.
	 */
	void setUart5ClockSource(uartClkSrc_t src);
#endif	

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Selects the clock source for UART6 (`CLK->CLKSEL2.UART6SEL`).
	 * @param[in] src Target UART clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_UART6SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post UART6 clock source field is updated to `src`.
	 * @deprecated None.
	 */
	void setUart6ClockSource(uartClkSrc_t src);
#endif	

#if defined(__M251_SUBFAMILY)
	error_t setAdcClockFrequency(uint32_t freq);

	uint32_t getAdcClockFrequency();

	/**
	 * @brief Timer peripheral clock source enumeration for M251 (`CLK->CLKSEL1.TMRxSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum timerClkSrc_t
	{
		TIMER_CLK_SRC_HXT = 0,          ///< External 4~32 MHz high-speed crystal oscillator (HXT)
		TIMER_CLK_SRC_LXT = 1,          ///< External 32.768 kHz low-speed crystal oscillator (LXT)
		TIMER_CLK_SRC_PCLK = 2,         ///< APB clock (PCLK0 for TIMER0/TIMER1, PCLK1 for TIMER2/TIMER3)
		TIMER_CLK_SRC_PCLK0 = 2,        ///< Alias for `TIMER_CLK_SRC_PCLK` (TIMER0/TIMER1)
		TIMER_CLK_SRC_PCLK1 = 2,        ///< Alias for `TIMER_CLK_SRC_PCLK` (TIMER2/TIMER3)
		TIMER_CLK_SRC_Tx_PIN = 3,       ///< External clock from T0~T3 pin
		TIMER_CLK_SRC_LIRC = 5,         ///< 38.4 kHz internal low-speed RC oscillator (LIRC)
		TIMER_CLK_SRC_HIRC = 7          ///< 48 MHz internal high-speed RC oscillator (HIRC)
	};

	/**
	 * @brief Selects the clock source for TIMER0 (`CLK->CLKSEL1.TMR0SEL`).
	 * @param[in] src Target TIMER0 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL1_TMR0SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL1.TMR0SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setTimer0ClockSource(timerClkSrc_t src);

	/**
	 * @brief Selects the clock source for TIMER1 (`CLK->CLKSEL1.TMR1SEL`).
	 * @param[in] src Target TIMER1 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL1_TMR1SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL1.TMR1SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setTimer1ClockSource(timerClkSrc_t src);

	/**
	 * @brief Selects the clock source for TIMER2 (`CLK->CLKSEL1.TMR2SEL`).
	 * @param[in] src Target TIMER2 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL1_TMR2SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL1.TMR2SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setTimer2ClockSource(timerClkSrc_t src);

	/**
	 * @brief Selects the clock source for TIMER3 (`CLK->CLKSEL1.TMR3SEL`).
	 * @param[in] src Target TIMER3 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL1_TMR3SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL1.TMR3SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setTimer3ClockSource(timerClkSrc_t src);

	/**
	 * @brief PWM peripheral clock source enumeration for M251 (`CLK->CLKSEL2.PWMxSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum pwmClkSrc_t
	{
		PWM_CLK_SRC_PLL = 0,            ///< PLL output clock
		PWM_CLK_SRC_PCLK = 1,           ///< APB clock (PCLK0 for PWM0, PCLK1 for PWM1)
		PWM_CLK_SRC_PCLK0 = 1,          ///< Alias for `PWM_CLK_SRC_PCLK` (PWM0)
		PWM_CLK_SRC_PCLK1 = 1           ///< Alias for `PWM_CLK_SRC_PCLK` (PWM1)
	};

	/**
	 * @brief Selects the clock source for PWM0 (`CLK->CLKSEL2.PWM0SEL`).
	 * @param[in] src Target PWM0 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure the target clock source is enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_PWM0SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.PWM0SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setPwm0ClockSource(pwmClkSrc_t src);

	/**
	 * @brief Selects the clock source for PWM1 (`CLK->CLKSEL2.PWM1SEL`).
	 * @param[in] src Target PWM1 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure the target clock source is enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_PWM1SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.PWM1SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setPwm1ClockSource(pwmClkSrc_t src);

	/**
	 * @brief QSPI peripheral clock source enumeration for M251 (`CLK->CLKSEL2.QSPI0SEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum qspiClkSrc_t
	{
		QSPI_CLK_SRC_HXT = 0,           ///< External 4~32 MHz high-speed crystal oscillator (HXT)
		QSPI_CLK_SRC_PLL = 1,           ///< PLL output clock
		QSPI_CLK_SRC_PCLK0 = 2,         ///< APB0 clock (PCLK0)
		QSPI_CLK_SRC_HIRC = 3           ///< 48 MHz internal high-speed RC oscillator (HIRC)
	};

	/**
	 * @brief Selects the clock source for QSPI0 (`CLK->CLKSEL2.QSPI0SEL`).
	 * @param[in] src Target QSPI0 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_QSPI0SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.QSPI0SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setQspi0ClockSource(qspiClkSrc_t src);

	/**
	 * @brief SPI peripheral clock source enumeration for M251 (`CLK->CLKSEL2.SPIxSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum spiClkSrc_t
	{
		SPI_CLK_SRC_HXT = 0,            ///< External 4~32 MHz high-speed crystal oscillator (HXT)
		SPI_CLK_SRC_PLL = 1,            ///< PLL output clock
		SPI_CLK_SRC_PCLK = 2,           ///< APB clock (PCLK1 for SPI0, PCLK0 for SPI1)
		SPI_CLK_SRC_PCLK0 = 2,          ///< Alias for `SPI_CLK_SRC_PCLK` (SPI1)
		SPI_CLK_SRC_PCLK1 = 2,          ///< Alias for `SPI_CLK_SRC_PCLK` (SPI0)
		SPI_CLK_SRC_HIRC = 3            ///< 48 MHz internal high-speed RC oscillator (HIRC)
	};

	/**
	 * @brief Selects the clock source for SPI0 (`CLK->CLKSEL2.SPI0SEL`).
	 * @param[in] src Target SPI0 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_SPI0SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.SPI0SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setSpi0ClockSource(spiClkSrc_t src);

	/**
	 * @brief Selects the clock source for SPI1 (`CLK->CLKSEL2.SPI1SEL`).
	 * @param[in] src Target SPI1 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_SPI1SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.SPI1SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setSpi1ClockSource(spiClkSrc_t src);

	/**
	 * @brief BPWM peripheral clock source enumeration for M251 (`CLK->CLKSEL2.BPWMxSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum bpwmClkSrc_t
	{
		BPWM_CLK_SRC_PLL = 0,           ///< PLL output clock
		BPWM_CLK_SRC_PCLK = 1,          ///< APB clock (PCLK0 for BPWM0, PCLK1 for BPWM1)
		BPWM_CLK_SRC_PCLK0 = 1,         ///< Alias for `BPWM_CLK_SRC_PCLK` (BPWM0)
		BPWM_CLK_SRC_PCLK1 = 1          ///< Alias for `BPWM_CLK_SRC_PCLK` (BPWM1)
	};

	/**
	 * @brief Selects the clock source for BPWM0 (`CLK->CLKSEL2.BPWM0SEL`).
	 * @param[in] src Target BPWM0 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure the target clock source is enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_BPWM0SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.BPWM0SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setBpwm0ClockSource(bpwmClkSrc_t src);

	/**
	 * @brief Selects the clock source for BPWM1 (`CLK->CLKSEL2.BPWM1SEL`).
	 * @param[in] src Target BPWM1 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure the target clock source is enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_BPWM1SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.BPWM1SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setBpwm1ClockSource(bpwmClkSrc_t src);

	/**
	 * @brief LCD controller clock source enumeration for M251 (`CLK->CLKSEL2.LCDSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum lcdClkSrc_t
	{
		LCD_CLK_SRC_LIRC = 0,           ///< 38.4 kHz internal low-speed RC oscillator (LIRC)
		LCD_CLK_SRC_LXT = 1             ///< External 32.768 kHz low-speed crystal oscillator (LXT)
	};

	/**
	 * @brief Selects the LCD controller clock source (`CLK->CLKSEL2.LCDSEL`).
	 * @param[in] src Target LCD clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Only applicable to M251 family parts equipped with an LCD controller (e.g., M254/M256/M258).
	 * @note Modifies `CLK_CLKSEL2_LCDSEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.LCDSEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setLcdClockSource(lcdClkSrc_t src);

	/**
	 * @brief LCD charge pump clock source enumeration for M251 (`CLK->CLKSEL2.LCDCPSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum lcdCpClkSrc_t
	{
		LCDCP_CLK_SRC_MIRC1P2M = 0,     ///< 1.2 MHz MIRC clock (MIRC1P2M)
		LCDCP_CLK_SRC_MIRC = 1          ///< 4 MHz internal medium-speed RC oscillator (MIRC)
	};

	/**
	 * @brief Selects the LCD charge pump clock source (`CLK->CLKSEL2.LCDCPSEL`).
	 * @param[in] src Target LCD charge pump clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Only applicable to M251 family parts equipped with an LCD charge pump.
	 * @note Modifies `CLK_CLKSEL2_LCDCPSEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.LCDCPSEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setLcdCpClockSource(lcdCpClkSrc_t src);

	/**
	 * @brief Programmable Serial I/O (PSIO) clock source enumeration for M251 (`CLK->CLKSEL2.PSIOSEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum psioClkSrc_t
	{
		PSIO_CLK_SRC_HXT = 0,           ///< External 4~32 MHz high-speed crystal oscillator (HXT)
		PSIO_CLK_SRC_LXT = 1,           ///< External 32.768 kHz low-speed crystal oscillator (LXT)
		PSIO_CLK_SRC_PCLK1 = 2,         ///< APB1 clock (PCLK1)
		PSIO_CLK_SRC_PLL = 3,           ///< PLL output clock
		PSIO_CLK_SRC_LIRC = 4,          ///< 38.4 kHz internal low-speed RC oscillator (LIRC)
		PSIO_CLK_SRC_HIRC = 7           ///< 48 MHz internal high-speed RC oscillator (HIRC)
	};

	/**
	 * @brief Selects the Programmable Serial I/O (PSIO) clock source (`CLK->CLKSEL2.PSIOSEL`).
	 * @param[in] src Target PSIO clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL2_PSIOSEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL2.PSIOSEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setPsioClockSource(psioClkSrc_t src);

	/**
	 * @brief Smart Card (SC) peripheral clock source enumeration for M251 (`CLK->CLKSEL3.SC0SEL`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 */
	enum scClkSrc_t
	{
		SC_CLK_SRC_HXT = 0,             ///< External 4~32 MHz high-speed crystal oscillator (HXT)
		SC_CLK_SRC_PLL = 1,             ///< PLL output clock
		SC_CLK_SRC_PCLK0 = 2,           ///< APB0 clock (PCLK0)
		SC_CLK_SRC_HIRC = 3             ///< 48 MHz internal high-speed RC oscillator (HIRC)
	};

	/**
	 * @brief Selects the Smart Card 0 (SC0) clock source (`CLK->CLKSEL3.SC0SEL`).
	 * @param[in] src Target SC0 clock source.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-29
	 * @warning Ensure both the currently selected and newly selected clock sources are enabled and stable before switching.
	 * @note Modifies `CLK_CLKSEL3_SC0SEL_Msk`.
	 * @pre Target clock source must be running and stable.
	 * @post `CLK->CLKSEL3.SC0SEL` is updated to `src`.
	 * @deprecated None.
	 */
	void setSc0ClockSource(scClkSrc_t src);
#endif

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief Enters Power Down mode.
	 * @details The MCU can be woken up from Power Down mode by events such as RTC, WDT, I2C,
	 * Timer, UART, BOD, GPIO, EINT, USCI, USBD, and ACMP interrupts.
	 */
	void enterPowerDownMode();
#endif	

#if defined(__M251_SUBFAMILY) || defined(__M4xx_FAMILY)
	/**
	 * @brief Enters Idle mode.
	 * @details The MCU can be woken up from Idle mode by any enabled peripheral interrupt.
	 */
	void enterIdleMode();
#endif	

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Enables or disables DDR controller core clock gating (`SYS->MISCFCR0.DDRCGDIS`).
	 * @param[in] en Set to `true` to enable core clock gating (`DDRCGDIS = 0`); `false` to disable/bypass it (`DDRCGDIS = 1`).
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Must be set to `false` (gating disabled) before reading or writing uMCTL2 DDR controller registers so PCLK and core clock domains synchronize properly.
	 * @note Unlocks and re-locks `SYS->RLKTZS` around the `SYS->MISCFCR0` modification.
	 * @pre None.
	 * @post `SYS->MISCFCR0.DDRCGDIS` is set to `!en`.
	 * @deprecated None.
	 */
	void enableDdrControllerCoreClockGating(bool en);
#endif	

#if defined(__MA35H0_FAMILY) || defined(__M251_SUBFAMILY)
	/**
	 * @brief Asserts or de-asserts a peripheral reset bit in `SYS->IPRST0`.
	 * @param[in] position Zero-based bit position in `SYS->IPRST0` (valid range: 0 ~ 30).
	 * @param[in] en Set to `true` to assert reset (`1`); `false` to release reset (`0`) and poll until cleared.
	 * @return error_t Returns `ERROR_NONE` on success, `OUT_OF_RANGE` if `position > 30`, or `TIMEOUT` if the reset bit fails to clear.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Only TZS (Secure) peripherals per `SSPCC_PSSETx` can be controlled via `SYS->RLKTZS`; for `MCTLPRST`, DDR clocks must be running before releasing reset.
	 * @note Disables core interrupts during the `SYS->RLKTZS` unlock and register write sequence to guarantee atomicity.
	 * @pre Target IP clock must be enabled if hardware-synchronized reset release polling is required (e.g., `MCTLPRST`).
	 * @post The selected reset bit in `SYS->IPRST0` is asserted (`en == true`) or cleared (`en == false`) on `ERROR_NONE`.
	 * @deprecated None.
	 */
	error_t setIpRst0(uint8_t position, bool en);
#endif

#if defined(__MA35H0_FAMILY) || defined(__M251_SUBFAMILY)
	/**
	 * @brief Asserts or de-asserts a peripheral reset bit in `SYS->IPRST1`.
	 * @param[in] position Zero-based bit position in `SYS->IPRST1` (valid range: 0 ~ 30).
	 * @param[in] en Set to `true` to assert reset (`1`); `false` to release reset (`0`) and poll until cleared.
	 * @return error_t Returns `ERROR_NONE` on success, `OUT_OF_RANGE` if `position > 30`, or `TIMEOUT` if the reset bit fails to clear.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Only TZS (Secure) peripherals per `SSPCC_PSSETx` can be controlled via `SYS->RLKTZS`.
	 * @note Disables core interrupts during the `SYS->RLKTZS` unlock and register write sequence to guarantee atomicity.
	 * @pre Caller runs in Secure state when controlling TZS-attributed peripherals.
	 * @post The selected reset bit in `SYS->IPRST1` is asserted (`en == true`) or cleared (`en == false`) on `ERROR_NONE`.
	 * @deprecated None.
	 */
	error_t setIpRst1(uint8_t position, bool en);
#endif

#if defined(__MA35H0_FAMILY) || defined(__M251_SUBFAMILY)
	/**
	 * @brief Asserts or de-asserts a peripheral reset bit in `SYS->IPRST2`.
	 * @param[in] position Zero-based bit position in `SYS->IPRST2` (currently guarded to 0 ~ 30).
	 * @param[in] en Set to `true` to assert reset (`1`); `false` to release reset (`0`) and poll until cleared.
	 * @return error_t Returns `ERROR_NONE` on success, `OUT_OF_RANGE` if `position > 30`, or `TIMEOUT` if the reset bit fails to clear.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Bit 31 (`ADC0RST`) is currently rejected by the `position > 30` check in the implementation; see `@bug` in `drv_clock_nuvoton_ca.cpp`.
	 * @note Disables core interrupts during the `SYS->RLKTZS` unlock and register write sequence to guarantee atomicity.
	 * @pre Caller runs in Secure state when controlling TZS-attributed peripherals.
	 * @post The selected reset bit in `SYS->IPRST2` is asserted (`en == true`) or cleared (`en == false`) on `ERROR_NONE`.
	 * @deprecated None.
	 */
	error_t setIpRst2(uint8_t position, bool en);
#endif

#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Asserts or de-asserts a peripheral reset bit in `SYS->IPRST3`.
	 * @param[in] position Zero-based bit position in `SYS->IPRST3` (currently guarded to 0 ~ 30).
	 * @param[in] en Set to `true` to assert reset (`1`); `false` to release reset (`0`) and poll until cleared.
	 * @return error_t Returns `ERROR_NONE` on success, `OUT_OF_RANGE` if `position > 30`, or `TIMEOUT` if the reset bit fails to clear.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Bit 31 (`SSPCCRST`) is currently rejected by the `position > 30` check in the implementation; see `@bug` in `drv_clock_nuvoton_ca.cpp`.
	 * @note Disables core interrupts during the `SYS->RLKTZS` unlock and register write sequence to guarantee atomicity.
	 * @pre Caller runs in Secure state when controlling TZS-attributed peripherals.
	 * @post The selected reset bit in `SYS->IPRST3` is asserted (`en == true`) or cleared (`en == false`) on `ERROR_NONE`.
	 * @deprecated None.
	 */
	error_t setIpRst3(uint8_t position, bool en);
#endif

protected :
#if defined(__MA35H0_FAMILY)
	/**
	 * @brief Configures and enables an MA35H0 Advanced PLL (DDR-PLL, APLL, EPLL, or VPLL).
	 * @param[in] pll Pointer to the target Advanced PLL register block (`&CLK->PLL[2]` ~ `&CLK->PLL[5]`).
	 * @param[in] mode PLL operation mode (Integer, Fractional, or Spread Spectrum).
	 * @param[in] m Reference input divider factor INDIV (1 ~ 63).
	 * @param[in] n Feedback divider integer factor FBDIV (16 ~ 2047).
	 * @param[in] p Output divider factor OUTDIV (1 ~ 7).
	 * @param[in] frac Fractional divider value FRAC[23:0] (0 ~ 0xFFFFFF), used in Fractional/Spread Spectrum modes.
	 * @param[in] ssrate Spread spectrum step factor SSRATE[10:0] (0 ~ 2047), used in Spread Spectrum mode.
	 * @param[in] slope Spread spectrum slope factor SLOPE[23:0] (0 ~ 0xFFFFFF), used in Spread Spectrum mode.
	 * @return error_t Returns `ERROR_NONE` on success, or an error code on invalid parameters, unstable HXT, or lock timeout.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Temporarily places the target PLL into power-down (`PD = 1`) before writing `CTL0`/`CTL1`/`CTL2`; do not call on a PLL actively driving a live bus without precautions.
	 * @note Only Advanced PLLs (`CLK->PLL[2..5]`) are supported; CA-PLL (`PLL[0]`) and fixed SYS-PLL (`PLL[1]`) are rejected.
	 * @pre HXT (24 MHz) must be enabled and stable before calling this function.
	 * @post Target PLL is powered up, configured, and locked when `ERROR_NONE` is returned.
	 * @deprecated None.
	 */
	error_t enablePll(PLL_T *pll, pllMode_t mode, uint32_t m, uint32_t n, uint32_t p, uint32_t frac = 0, uint32_t ssrate = 0, uint32_t slope = 0);

	/**
	 * @brief Calculates the current output frequency of an MA35H0 Advanced PLL register snapshot.
	 * @param[in] pll Value copy of the target `PLL_T` register structure.
	 * @return uint32_t Calculated PLL output frequency in Hz, or `0` if powered down or misconfigured.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Only valid for Advanced PLLs (`CLK->PLL[2..5]`).
	 * @note Returns HXT frequency when bypass (`BP`) is enabled.
	 * @pre None.
	 * @post No hardware state is modified.
	 * @deprecated None.
	 */
	uint32_t calculatePllClockFrequency(PLL_T pll);
#endif

	/**
	 * @brief Unlocks write-protected TrustZone Secure system/clock registers via `SYS->RLKTZS`.
	 * @param None.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning Any intervening write to another address during the `0x59` -> `0x16` -> `0x88` sequence aborts unlock; disable interrupts if needed.
	 * @note Applies only to TZS-attributed registers accessible from Secure state.
	 * @pre CPU must be executing in Secure state.
	 * @post Write protection on TZS registers is disabled until `lockSecure()` is called.
	 * @deprecated None.
	 */
	void unlockSecure();

	/**
	 * @brief Re-enables write protection on TrustZone Secure system/clock registers via `SYS->RLKTZS`.
	 * @param None.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-27
	 * @warning None.
	 * @note Writes `0x00` to `SYS->RLKTZS`.
	 * @pre CPU must be executing in Secure state.
	 * @post Write protection on TZS registers is enabled.
	 * @deprecated None.
	 */
	void lockSecure();

private:
};

#endif