/*
 * Copyright (c) 2024 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file msp_ma35h0xx.cpp
 * @brief MCU Support Package (MSP) MMU, system clock, DDR2 bring-up, and multi-core setup for Nuvoton MA35H0.
 */

#include <drv/peripherals.h>

#if defined(__MA35H0_FAMILY)

#include <config.h>
#include <instance.h>
#include <string.h>
#include <yss/reg.h>

extern "C" void reset_handler();

// Stage-1 Level-1 Block Descriptor (1 GB) fields
#define PTE_BLOCK		(0x1ULL)			// [1:0] = 01 : Block descriptor
#define PTE_ATTR(n)		((uint64_t)(n) << 2)	// [4:2] AttrIndx (MAIR index)
#define PTE_AP_RW_ALL	(0ULL << 6)			// [7:6] AP = 00 : EL1/EL0 RW (or privileged RW per stage)
#define PTE_SH_OUTER	(2ULL << 8)			// [9:8] SH = 10 : Outer Shareable
#define PTE_SH_INNER	(3ULL << 8)			// [9:8] SH = 11 : Inner Shareable
#define PTE_AF			(1ULL << 10)		// [10] Access Flag
#define PTE_XN_EL3		(1ULL << 54)		// [54] Execute Never (EL3 translation regime uses bit 54 only)
#define PTE_NORMAL		(PTE_BLOCK | PTE_ATTR(1) | PTE_AP_RW_ALL | PTE_SH_INNER | PTE_AF)
#define PTE_DEVICE		(PTE_BLOCK | PTE_ATTR(0) | PTE_AP_RW_ALL | PTE_SH_OUTER | PTE_AF | PTE_XN_EL3)

// CMSIS MA35H0.h defines base addresses but not peripheral pointer macros for UMCTL2/DDRPHY/TZC.
#define UMCTL2_DEV   ((UMCTL2_T *)UMCTL2_BASE)
#define DDRPHY_DEV   ((DDRPHY_T *)DDRPHY_BASE)
#define TZC0_DEV     ((TZC_T *)(SSMCC_BASE + 0x1000UL))
#define TZC2_DEV     ((TZC_T *)(SSMCC_BASE + 0x3000UL))

static constexpr uint32_t POLL_TIMEOUT = 1000000UL;

/**
 * @details Writes the three-step unlock sequence (`0x59` -> `0x16` -> `0x88`) to `SYS->RLKTZS`
 *          to disable write protection on TrustZone Secure (TZS) registers.
 * @see lockSecureReg()
 * @todo Replace with `Clock` driver APIs where applicable.
 * @bug 언락 시퀀스 도중 코어 인터럽트를 마스킹하지 않아, ISR 쓰기가 끼어들면 언락이 중단될 수 있습니다.
 */
static inline void unlockSecureReg(void)
{
    SYS->RLKTZS = 0x59UL;
    SYS->RLKTZS = 0x16UL;
    SYS->RLKTZS = 0x88UL;
}

/**
 * @details Writes `0x00` to `SYS->RLKTZS` to re-enable write protection on TZS registers.
 * @see unlockSecureReg()
 * @todo None.
 * @bug 없음.
 */
static inline void lockSecureReg(void)
{
    SYS->RLKTZS = 0x00UL;
}

/**
 * @details Executes a busy-wait delay of `loops` `__NOP()` iterations.
 * @see initializeDdrram()
 * @todo None.
 * @bug 없음.
 */
static inline void shortDelay(uint32_t loops)
{
    for (volatile uint32_t i = 0; i < loops; ++i)
    {
        __NOP();
    }
}

/**
 * @details Polls `(reg & mask) == expected` up to `POLL_TIMEOUT` iterations and returns
 *          `error_t::ERROR_NONE` on match or `error_t::TIMEOUT` on expiration.
 * @see initializeDdrram()
 * @todo None.
 * @bug 없음.
 */
static error_t waitMaskSet(volatile uint32_t &reg, uint32_t mask, uint32_t expected)
{
    for (uint32_t timeout = 0; timeout < POLL_TIMEOUT; ++timeout)
    {
        if ((reg & mask) == expected)
            return error_t::ERROR_NONE;
    }
    return error_t::TIMEOUT;
}

// 1. Level-1 Page Tables (4 x 1 GB blocks cover the entire 4 GB 32-bit address space; 4 KB aligned).
static volatile uint64_t l1_page_table0[4]  __attribute__((section(".non_init"), aligned(4096)));
static volatile uint64_t l1_page_table1[4]  __attribute__((section(".non_init"), aligned(4096)));

/**
 * @details Configures Stage-1 identity-mapped 1 GB block descriptors for SRAM, peripherals, and DDR,
 *          programs MAIR/TCR/TTBR0 across EL3/EL2/EL1, invalidates TLBs, enables MMU and I/D caches,
 *          and delegates timer and cache-maintenance access to EL0.
 * @see initializeSystem()
 * @see initializeSystem1()
 * @todo Tighten upper 1 GB (0xC0000000 ~ 0xFFFFFFFF) mapping permissions once memory layout is finalized.
 * @bug 없음.
 */
void initializeMmu(volatile uint64_t *table)
{
    // =========================================================================
    // Step 1: Define two memory attributes in MAIR_EL3/EL2/EL1
    // - Attr 0 (0x00): Device-nGnRnE memory (non-cacheable, for peripherals)
    // - Attr 1 (0xFF): Normal memory (Inner/Outer Write-Back cacheable, for SRAM/DDR)
    // =========================================================================
    uint64_t mair = (0xFFULL << 8) | (0x00ULL << 0);
    __asm__ volatile("msr mair_el3, %0" : : "r"(mair));
    __asm__ volatile("msr mair_el2, %0" : : "r"(mair));
    __asm__ volatile("msr mair_el1, %0" : : "r"(mair));
    // =========================================================================
    // Step 2: Populate 1 GB Level-1 Block Page Table entries
    // Bit fields:
    //   [1:0] = 0x1 (1 GB Block descriptor)
    //   [4:2] = Attribute index (0: Device, 1: Cached Normal)
    //   [10]  = 1 (Access Flag enabled to prevent access faults)
    // =========================================================================

	// [Index 0] 0x00000000 ~ 0x3FFFFFFF (1 GB): SRAM region -> Cached Normal (Attr 1)
	table[0] = 0x00000000ULL | PTE_NORMAL;   // SRAM

	// [Index 1] 0x40000000 ~ 0x7FFFFFFF (1 GB): Peripheral region -> Non-cacheable Device (Attr 0)
	table[1] = 0x40000000ULL | PTE_DEVICE;   // Peripherals

	// [Index 2] 0x80000000 ~ 0xBFFFFFFF (1 GB): DDR region -> Cached Normal (Attr 1)
	table[2] = 0x80000000ULL | PTE_NORMAL;   // DDR

	// [Index 3] 0xC0000000 ~ 0xFFFFFFFF (1 GB): Upper DDR/alias region -> Cached Normal (Attr 1)
	table[3] = 0xC0000000ULL | PTE_NORMAL;   // Kept as-is temporarily
    // =========================================================================
    // Step 3: Configure Translation Control Registers (TCR_EL3/EL2/EL1)
    // 32-bit virtual address space (4 GB) with 4 KB granule
    // =========================================================================
    uint64_t tcr = (32ULL << 0)  |  // T0SZ = 64 - 32 bits = 32
                   (1ULL << 8)   |  // IRGN0: Inner Write-Back
                   (1ULL << 10)  |  // ORGN0: Outer Write-Back
                   (3ULL << 12)  |  // SH0: Inner Shareable
                   (0ULL << 14)  |  // TG0 (Granule) = 4 KB
                   (0ULL << 16);    // PS = 0: 32-bit physical address space (4 GB)
    __asm__ volatile("msr tcr_el3, %0" : : "r"(tcr));
    __asm__ volatile("msr tcr_el2, %0" : : "r"(tcr));

	uint64_t tcr_el1 = (32ULL << 0)  |  // T0SZ = 64 - 32 bits = 32
                       (1ULL << 8)   |  // IRGN0: Inner Write-Back
                       (1ULL << 10)  |  // ORGN0: Outer Write-Back
                       (3ULL << 12)  |  // SH0: Inner Shareable
                       (0ULL << 14)  |  // TG0 (Granule) = 4 KB
                       (1ULL << 23)  |  // EPD1 = 1: Disable TTBR1_EL1 upper address translation walks
                       (0ULL << 32);    // IPS = 0: 32-bit physical address space (4 GB)

    __asm__ volatile("msr tcr_el1, %0" : : "r"(tcr_el1));
    // =========================================================================
    // Step 4: Load Level-1 Page Table base address into TTBR0_EL3/EL2/EL1
    // =========================================================================
    __asm__ volatile("msr ttbr0_el3, %0" : : "r"((uint64_t)table));
    __asm__ volatile("msr ttbr0_el2, %0" : : "r"((uint64_t)table));
    __asm__ volatile("msr ttbr0_el1, %0" : : "r"((uint64_t)table));
    // =========================================================================
    // Step 5: Invalidate stale TLB entries and synchronize
    // =========================================================================
    __asm__ volatile("tlbi alle3\n tlbi vmalle1\n dsb sy\n isb");
    // =========================================================================
    // Step 6: Enable MMU, Data Cache, and Instruction Cache in SCTLR_EL3/EL2/EL1
    // =========================================================================
    uint64_t sctlr;
    __asm__ volatile("mrs %0, sctlr_el3" : "=r"(sctlr));
    sctlr |= (1 << 0)  |  // M bit: Enable MMU
             (1 << 2)  |  // C bit: Enable Data Cache
             (1 << 12);   // I bit: Enable Instruction Cache
    __asm__ volatile("msr sctlr_el3, %0\n isb" : : "r"(sctlr));

    __asm__ volatile("mrs %0, sctlr_el2" : "=r"(sctlr));
    sctlr |= (1 << 0)  |  // M bit: Enable MMU
             (1 << 2)  |  // C bit: Enable Data Cache
             (1 << 12);   // I bit: Enable Instruction Cache
    __asm__ volatile("msr sctlr_el2, %0\n isb" : : "r"(sctlr));

    __asm__ volatile("mrs %0, sctlr_el1" : "=r"(sctlr));
    sctlr |= (1 << 0)  |  // M bit: Enable MMU
             (1 << 2)  |  // C bit: Enable Data Cache
             (1 << 12);   // I bit: Enable Instruction Cache
    __asm__ volatile("msr sctlr_el1, %0\n isb" : : "r"(sctlr));

    // =========================================================================
    // Step 7: Delegate selected EL1 privileges to EL0 (User mode)
    // =========================================================================
    // 1. Grant EL0 access to Generic Timer counters and timers (CNTKCTL_EL1)
    uint64_t cntkctl = (1ULL << 9) | // EL0PTEN: Allow Physical Timer access
                       (1ULL << 8) | // EL0VTEN: Allow Virtual Timer access
                       (1ULL << 1) | // EL0VCTEN: Allow Virtual Counter access
                       (1ULL << 0);  // EL0PCTEN: Allow Physical Counter access
    __asm__ volatile("msr cntkctl_el1, %0" : : "r"(cntkctl));
    // 2. Grant EL0 interrupt mask and cache-maintenance instruction access (SCTLR_EL1)
    __asm__ volatile("mrs %0, sctlr_el1" : "=r"(sctlr));
    sctlr |= (1ULL << 9)   | // UMA: Allow EL0 DAIF interrupt mask instructions
             (1ULL << 26)  | // UCI: Allow EL0 cache maintenance instructions
             (1ULL << 14)  | // DZE: Allow EL0 DC ZVA instructions
             (1ULL << 15);   // UCT: Allow EL0 CTR_EL0 reads
    __asm__ volatile("msr sctlr_el1, %0\n isb" : : "r"(sctlr));
}

/**
 * @details Performs primary Cortex-A35 core 0 early system initialization:
 *          1. Ensures `CNTFRQ_EL0` is initialized (defaults to 12 MHz if 0).
 *          2. Initializes core 0 MMU/caches and enables GIC.
 *          3. Enables HWSEM and GPIOA ~ GPION clocks via `Clock::enableSysclk1Clock()`.
 *          4. Routes UART0/4/5/6 clock sources to HXT (24 MHz).
 * @see initializeMmu()
 * @see Clock::enableSysclk1Clock()
 * @see Clock::setUart0ClockSource()
 * @todo None.
 * @bug 없음.
 */
void __WEAK initializeSystem(void)
{
	uint32_t freq = raw_read_cntfrq_el0();

	if (freq == 0)
	{
		freq = 12000000;
		raw_write_cntfrq_el0(freq);
	}

	initializeMmu(l1_page_table0);

	GIC_Enable();

	clock.enableSysclk1Clock(CLK_SYSCLK1_HWSCKEN_Pos);

	clock.enableSysclk1Clock(CLK_SYSCLK1_GPACKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPBCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPCCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPDCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPECKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPFCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPGCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPHCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPICKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPJCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPKCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPLCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPMCKEN_Pos);
	clock.enableSysclk1Clock(CLK_SYSCLK1_GPNCKEN_Pos);

	// Change clock source of UART to HXT
#if defined(UART0)
	clock.setUart0ClockSource(Clock::UART_CLK_SRC_HXT);
#endif
#if defined(UART4)
	clock.setUart4ClockSource(Clock::UART_CLK_SRC_HXT);
#endif
#if defined(UART5)
	clock.setUart5ClockSource(Clock::UART_CLK_SRC_HXT);
#endif
#if defined(UART6)
	clock.setUart6ClockSource(Clock::UART_CLK_SRC_HXT);
#endif
}

void __WEAK initializeSystem1(void)
{
	initializeMmu(l1_page_table1);

	uint32_t clk = raw_read_cntfrq_el0();
	if (clk == 0)
	{
		clk = 12000000;
		raw_write_cntfrq_el0(clk);
	}
}

void __WEAK initializeMultiCore(void)
{
	SYS->RLKTZS = 0x59;
	SYS->RLKTZS = 0x16;
	SYS->RLKTZS = 0x88;

	SYS->CA35WRBADR1 = (uintptr_t)reset_handler;
	__asm__ volatile("dsb sy");
	sev();

	SYS->RLKTZS = 0x00;
}

void initializeDma(void)
{
	// DMA1
	dmaChannel1.enableClock();
	dmaChannel1.initialize();
	dmaChannel11.initialize();
	dmaChannel21.initialize();
	dmaChannel31.initialize();
	dmaChannel1.enableInterrupt();
}

/**
 * @details Configures DDR-PLL (CLK->PLL[2]) in Integer Mode using HXT (24 MHz):
 *          - Default bring-up profile: 200 MHz (M=1, N=50, P=6 -> VCO=1200 MHz, Fout=200 MHz)
 *            which runs uMCTL2 in 1:2 HDR mode at DDR2-800 (CK = 400 MHz, tCK = 2.5 ns).
 *          - For DDR2-1066 (266 MHz, CK = 533 MHz, tCK = 1.875 ns):
 *            M=2, N=133 (0x85), P=6 -> CTL0 = 0x00002085UL, CTL1 = 0x00000060UL,
 *            and update UMCTL2/DDRPHY timing registers accordingly.
 * @see TRM Section 6.4.5 (Advanced PLL Integer Mode)
 * @todo Replace with `Clock::enableDdrpll()` and `Clock` gate helpers; add selectable 266 MHz (DDR2-1066) profile after silicon validation.
 * @bug `CLK->PLL[2].CTL1` 단일 쓰기로 `OUTDIV` 기록과 `PD=0` 해제를 동시에 수행하지만, TRM Section 6.4.12는
 *      `PD`가 1인 상태에서만 `CLK_PLLxCTL1`을 변경할 수 있다고 명시합니다(`PD=1`을 유지한 채 `OUTDIV`를 먼저
 *      기록한 뒤 별도 쓰기로 `PD`를 해제해야 함). 또한 `bsp.cpp`의 DDR-PLL/클럭 설정과 중복됩니다.
 */
static error_t configureDdrPllAndClocks(void)
{
    unlockSecureReg();

    // Ensure HXT (24 MHz) is stable before configuring DDR-PLL
    if (waitMaskSet(CLK->STATUS, CLK_STATUS_HXTSTB_Msk, CLK_STATUS_HXTSTB_Msk) != error_t::ERROR_NONE)
    {
        lockSecureReg();
        return error_t::TIMEOUT;
    }

    // Power down DDR-PLL while reprogramming dividers
    CLK->PLL[2].CTL1 |= CLK_PLLnCTL1_PD_Msk;

    // Integer Mode (MODE=0), INDIV(M)=1, FBDIV(N)=50 (0x32), OUTDIV(P)=6 -> 24 * 50 / (1 * 6) = 200 MHz
    CLK->PLL[2].CTL0 = (0UL << CLK_PLLnCTL0_MODE_Pos)  |
                       (1UL << CLK_PLLnCTL0_INDIV_Pos) |
                       (50UL << CLK_PLLnCTL0_FBDIV_Pos);
    CLK->PLL[2].CTL2 = 0x00000000UL;
    CLK->PLL[2].CTL1 = (6UL << CLK_PLLnCTL1_OUTDIV_Pos); // PD=0, BP=0

    // Wait until DDR-PLL locks
    if (waitMaskSet(CLK->STATUS, CLK_STATUS_DDRPLLSTB_Msk, CLK_STATUS_DDRPLLSTB_Msk) != error_t::ERROR_NONE)
    {
        lockSecureReg();
        return error_t::TIMEOUT;
    }

    // Enable DDR Port0/Port6, DDR PUB APB clock, and SSMCC APB clock
    CLK->SYSCLK0 |= CLK_SYSCLK0_DDR0CKEN_Msk | CLK_SYSCLK0_DDR6CKEN_Msk;
    CLK->APBCLK0 |= CLK_APBCLK0_DDRPCKEN_Msk;
    CLK->APBCLK2 |= CLK_APBCLK2_SSMCCEN_Msk;

    // Bypass DDR controller core clock gating before accessing uMCTL2 APB registers
    SYS->MISCFCR0 |= SYS_MISCFCR0_DDRCGDIS_Msk;

    lockSecureReg();
    return error_t::ERROR_NONE;
}

/**
 * @details Programs Synopsys uMCTL2 registers while `MCTLCRST` is asserted and `MCTLPRST` is de-asserted.
 *          Geometry: 128 MB DDR2 (64M x 16-bit, 1 rank, 8 banks, 13 rows A0-A12, 10 columns A0-A9).
 *          Speed: DDR2-800 (DFI clock = 200 MHz, SDRAM CK = 400 MHz, 1:2 HDR mode, CL=6, WL=5, BL=8).
 * @see TRM Section 6.9.6 (Controller Initialization) and Table 6.9-1
 * @todo Cross-check timing values against Nuvoton NuWriter/TF-A factory table on target silicon.
 * @bug 없음.
 */
static void configureUmctl2(void)
{
    UMCTL2_T *ctl = UMCTL2_DEV;

    // Mask phy_dfi_init_complete toggling during PHY initialization (TRM Table 6.9-1 Step 1)
    ctl->DFIMISC = 0x00000000UL;

    // MSTR: DDR2 (ddr3=0), 1T timing, Full 16-bit DQ bus (00), BL8 (0100), 1 active rank (01)
    ctl->MSTR = (1UL << 24) | (4UL << 16);

    // Disable auto-refresh and low-power features during init/training
    ctl->RFSHCTL3 = UMCTL2_RFSHCTL3_dis_auto_refresh_Msk;
    ctl->PWRCTL   = 0x00000000UL;

    // RFSHTMG (1:2 mode, tCK=2.5ns):
    //   tREFI = 7.8us -> 3120 tCK -> 1560 DFI clks -> floor(1560/32) = 48 (0x30)
    //   tRFCmin = 127.5ns (1Gb DDR2) -> 51 tCK -> ceil(51/2) = 26 (0x1A)
    ctl->RFSHTMG = (0x30UL << 16) | 0x1AUL;

    // INIT0: pre_cke >= 200us (40000 DFI clks -> 0x30 x 1024), post_cke >= 400ns (2 x 1024), controller init (skip=00)
    ctl->INIT0 = (0x002UL << 16) | 0x030UL;
    // INIT1: dram_rstn_x1024 = 1 (minimum required for Synopsys PHY)
    ctl->INIT1 = (0x001UL << 16);

    // INIT3:
    //   MR0  [31:16] = 0x0A63 (WR=6 [101], CL=6 [110], Sequential [0], BL=8 [011])
    //   EMR1 [15:0]  = 0x0004 (DLL enable=0, Full drive=0, Rtt=75 ohm [bit2=1], AL=0, DQS#=enabled)
    ctl->INIT3 = (0x0A63UL << 16) | 0x0004UL;
    // INIT4: EMR2 = 0x0000, EMR3 = 0x0000
    ctl->INIT4 = 0x00000000UL;

    // DRAMTMG0 (1:2 HDR, tCK=2.5ns): wr2pre=8, t_faw=9 (45ns), t_ras_max=13 (70us), t_ras_min=9 (45ns)
    ctl->DRAMTMG0 = (8UL << 24) | (9UL << 16) | (13UL << 8) | 9UL;
    // DRAMTMG1: t_xp=2, rd2pre=3, t_rc=12 (60ns)
    ctl->DRAMTMG1 = (2UL << 16) | (3UL << 8) | 12UL;
    // DRAMTMG2: rd2wr=5, wr2rd=7 (with bus turnaround margin)
    ctl->DRAMTMG2 = (5UL << 8) | 7UL;
    // DRAMTMG3: t_mrd=2 (DDR2 tMRD = 2 tCK -> ceil(2/2)=1, use 2 for margin)
    ctl->DRAMTMG3 = (2UL << 12);
    // DRAMTMG4: t_rcd=3 (15ns), t_ccd=2 (4 tCK), t_rrd=2 (10ns), t_rp=4 (15ns: floor(6/2)+1=4)
    ctl->DRAMTMG4 = (3UL << 24) | (2UL << 16) | (2UL << 8) | 4UL;
    // DRAMTMG5: t_cksrx=2, t_cksre=2, t_ckesr=3, t_cke=2
    ctl->DRAMTMG5 = (2UL << 24) | (2UL << 16) | (3UL << 8) | 2UL;
    // DRAMTMG8: t_xs_dll_x32=4 (200 tCK -> 100 DFI clks), t_xs_x32=2 (tXSNR ~137.5ns)
    ctl->DRAMTMG8 = (4UL << 8) | 2UL;

    // DFITMG0 (Synopsys DWC DDR3/2 PHY, 1:2 HDR mode, phy_clk flags = 0):
    //   dfi_t_ctrl_delay=2, dfi_t_rddata_en=3, dfi_tphy_wrdata=1, dfi_tphy_wrlat=2
    ctl->DFITMG0 = (2UL << 24) | (3UL << 16) | (1UL << 8) | 2UL;
    // DFITMG1: dfi_t_wrdata_delay=5, dfi_t_dram_clk_disable=2, dfi_t_dram_clk_enable=2
    ctl->DFITMG1 = (5UL << 16) | (2UL << 8) | 2UL;
    ctl->DFIUPD0 = 0x80400003UL; // Disable automatic ctrlupd during initial bring-up

    // Address Mapping for 128 MB (64M x 16-bit, 16-bit full bus -> HIF[25:0]):
    //   Col[9:0]  -> HIF[9:0]   (10 bits)
    //   Bank[2:0] -> HIF[12:10] (3 bits, 8 banks)
    //   Row[12:0] -> HIF[25:13] (13 bits, A0..A12)
    //   Rank      -> unused (single rank)
    ctl->ADDRMAP0 = 0x0000001FUL; // cs_bit0 unused (31)
    ctl->ADDRMAP1 = 0x00080808UL; // bank_b0..2 -> HIF[10..12] (base 2,3,4 + 8)
    ctl->ADDRMAP2 = 0x00000000UL; // col_b2..5  -> HIF[2..5]
    ctl->ADDRMAP3 = 0x00000000UL; // col_b6..9  -> HIF[6..9]
    ctl->ADDRMAP4 = 0x00001F1FUL; // col_b10, col_b11 unused (31)
    ctl->ADDRMAP5 = 0x07070707UL; // row_b0..11 -> HIF[13..24] (base 6..17 + 7)
    ctl->ADDRMAP6 = 0x0F0F0F07UL; // row_b12 -> HIF[25] (base 18 + 7), row_b13..15 unused (15)

    // ODT configuration for DDR2-800 (CWL=5, AL=0, BL8): wr_odt_delay=1, wr_odt_hold=6, rank0_wr_odt=1
    ctl->ODTCFG = (6UL << 24) | (1UL << 16) | (6UL << 8) | (1UL << 2);
    ctl->ODTMAP = 0x00000001UL;
}

/**
 * @details Configures Synopsys DWC DDR3/2 PHY (PUB), waits for PHY PLL/DDL/ZQ calibration,
 *          executes controller-driven SDRAM initialization handshake, runs Read DQS Gate Training,
 *          and enables uMCTL2 auto-refresh and AXI host ports.
 * @see TRM Table 6.9-1 (Steps 3-17) and Section 6.10.6
 * @todo Tune ZQ0CR1 / DXnGCR / ODT parameters against Nuvoton PAIS / NuWriter dump if stability issues arise.
 * @bug 없음.
 */
static error_t initializeDdrPhyAndBringUp(void)
{
    UMCTL2_T *ctl = UMCTL2_DEV;
    DDRPHY_T *phy = DDRPHY_DEV;

    // Wait for automatic post-reset PHY initialization (PLL lock, DDL cal, ZQ cal) to finish
    if (waitMaskSet(phy->PGSR0, DDRPHY_PGSR0_IDONE_Msk, DDRPHY_PGSR0_IDONE_Msk) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    // 16-bit data bus uses only Byte Lane 0 (DX0) and Byte Lane 1 (DX1); disable DX2..DX8
    phy->DX2GCR &= ~DDRPHY_DX0GCR_DXEN_Msk;
    phy->DX3GCR &= ~DDRPHY_DX0GCR_DXEN_Msk;
    phy->DX4GCR &= ~DDRPHY_DX0GCR_DXEN_Msk;
    phy->DX5GCR &= ~DDRPHY_DX0GCR_DXEN_Msk;
    phy->DX6GCR &= ~DDRPHY_DX0GCR_DXEN_Msk;
    phy->DX7GCR &= ~DDRPHY_DX0GCR_DXEN_Msk;
    phy->DX8GCR &= ~DDRPHY_DX0GCR_DXEN_Msk;

    // PLLCR: FRQSEL = 01 (ctl_clk 166 MHz ~ 300 MHz, covers both 200 MHz and 266 MHz)
    phy->PLLCR = (phy->PLLCR & ~(0x3UL << 18)) | (0x1UL << 18);

    // DCR: DDRMD = 010 (DDR2), DDR8BNK = 1 (8-bank), BYTEMASK = 0x03 (Byte 0 and 1 active)
    phy->DCR = (0x03UL << DDRPHY_DCR_BYTEMASK_Pos) |
               DDRPHY_DCR_DDR8BNK_Msk |
               (0x2UL << DDRPHY_DCR_DDRMD_Pos);

    // Mirror DDR2 Mode Registers in PUB (must match UMCTL2 INIT3/INIT4)
    phy->MR0 = 0x00000A63UL; // WR=6, CL=6, BL=8
    phy->MR1 = 0x00000004UL; // DLL=enable, Rtt=75 ohm, AL=0
    phy->MR2 = 0x00000000UL;
    phy->MR3 = 0x00000000UL;

    // DTPR0..2 (in SDRAM CK cycles @ 400 MHz, tCK = 2.5 ns):
    //   DTPR0: tRC=24, tRRD=4, tRAS=18, tRCD=6, tRP=6, tWTR=3, tRTP=3
    phy->DTPR0 = (24UL << 26) | (4UL << 22) | (18UL << 16) | (6UL << 12) | (6UL << 8) | (3UL << 4) | 3UL;
    //   DTPR1: tAONDtAOFD=0 (2/2.5), tRFC=51, tFAW=18, tMOD=0, tMRD=2
    phy->DTPR1 = (51UL << 11) | (18UL << 5) | 2UL;
    //   DTPR2: tDLLK=200, tCKE=3, tXP=2, tXS=200 (max(tXSNR, tXSRD))
    phy->DTPR2 = (200UL << 19) | (3UL << 15) | (2UL << 10) | 200UL;

    // Re-run PHY PLL lock, DDL calibration, ZQ calibration, and PHY reset with updated PLLCR/DCR
    phy->PIR = DDRPHY_PIR_INIT_Msk | DDRPHY_PIR_ZCAL_Msk |
               DDRPHY_PIR_PLLINIT_Msk | DDRPHY_PIR_DCAL_Msk | DDRPHY_PIR_PHYRST_Msk;
    if (waitMaskSet(phy->PGSR0, DDRPHY_PGSR0_IDONE_Msk, DDRPHY_PGSR0_IDONE_Msk) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    // TRM Table 6.9-1 Step 5: Tell PUB that uMCTL2 will perform SDRAM initialization
    phy->PIR = DDRPHY_PIR_INIT_Msk | DDRPHY_PIR_CTLDINIT_Msk;
    if (waitMaskSet(phy->PGSR0, DDRPHY_PGSR0_IDONE_Msk, DDRPHY_PGSR0_IDONE_Msk) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    // TRM Table 6.9-1 Steps 6-9: Enable dfi_init_complete_en via quasi-dynamic SWCTL handshake
    ctl->SWCTL = 0x00000000UL;
    ctl->DFIMISC |= UMCTL2_DFIMISC_dfi_init_complete_en_Msk;
    ctl->SWCTL = UMCTL2_SWCTL_sw_done_Msk;
    if (waitMaskSet(ctl->SWSTAT, UMCTL2_SWSTAT_sw_done_ack_Msk, UMCTL2_SWSTAT_sw_done_ack_Msk) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    // TRM Table 6.9-1 Step 10: Wait for uMCTL2 to finish SDRAM init and enter Normal mode (01)
    if (waitMaskSet(ctl->STAT, UMCTL2_STAT_operating_mode_Msk, 0x1UL) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    // TRM Table 6.9-1 Steps 11-16: Mask dfi_init_complete and execute PUB Read DQS Gate Training
    ctl->SWCTL = 0x00000000UL;
    ctl->DFIMISC &= ~UMCTL2_DFIMISC_dfi_init_complete_en_Msk;
    ctl->SWCTL = UMCTL2_SWCTL_sw_done_Msk;
    if (waitMaskSet(ctl->SWSTAT, UMCTL2_SWSTAT_sw_done_ack_Msk, UMCTL2_SWSTAT_sw_done_ack_Msk) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    // Run Read DQS Gate Training (Note: Write Leveling is DDR3-only; do NOT set PIR.WL for DDR2)
    phy->PIR = DDRPHY_PIR_INIT_Msk | DDRPHY_PIR_QSGATE_Msk;
    if (waitMaskSet(phy->PGSR0, DDRPHY_PGSR0_IDONE_Msk, DDRPHY_PGSR0_IDONE_Msk) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;
    if (phy->PGSR0 & DDRPHY_PGSR0_QSGERR_Msk)
        return error_t::FAIL;

    // TRM Table 6.9-1 Step 17: Re-enable dfi_init_complete_en and controller auto-refresh
    ctl->SWCTL = 0x00000000UL;
    ctl->DFIMISC |= UMCTL2_DFIMISC_dfi_init_complete_en_Msk;
    ctl->SWCTL = UMCTL2_SWCTL_sw_done_Msk;
    if (waitMaskSet(ctl->SWSTAT, UMCTL2_SWSTAT_sw_done_ack_Msk, UMCTL2_SWSTAT_sw_done_ack_Msk) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    ctl->RFSHCTL3 &= ~UMCTL2_RFSHCTL3_dis_auto_refresh_Msk;
    ctl->RFSHCTL3 ^= UMCTL2_RFSHCTL3_refresh_update_level_Msk;

    // Enable AXI host ports (Port 0 = CA35; Ports 1..7 = GFX, DCUltra, EMAC, PDMA/SDH/USB, Crypto)
    ctl->PCTRL_0 = UMCTL2_PCTRL_0_port_en_Msk;
    ctl->PCTRL_1 = UMCTL2_PCTRL_0_port_en_Msk;
    ctl->PCTRL_2 = UMCTL2_PCTRL_0_port_en_Msk;
    ctl->PCTRL_3 = UMCTL2_PCTRL_0_port_en_Msk;
    ctl->PCTRL_4 = UMCTL2_PCTRL_0_port_en_Msk;
    ctl->PCTRL_5 = UMCTL2_PCTRL_0_port_en_Msk;
    ctl->PCTRL_6 = UMCTL2_PCTRL_0_port_en_Msk;
    ctl->PCTRL_7 = UMCTL2_PCTRL_0_port_en_Msk;

    return error_t::ERROR_NONE;
}

/**
 * @details Opens SSMCC TZC-400 Gate Keepers and configures Region 0 to allow full Secure and Non-Secure
 *          read/write access to DDR space. Per TRM Section 6.6.4, channel clocks must be enabled and
 *          `MCTLCRST` must be 0 before writing TZC-400 registers.
 * @see TRM Section 6.6.4 (TZC400 Initialization Flow)
 * @todo Restrict Region 1..8 permissions if TrustZone Secure/Non-Secure isolation is required later.
 * @bug 없음.
 */
static error_t configureSsmccTzc400(void)
{
    unlockSecureReg();
    // Temporarily ensure clocks for all TZC0 filter channels (GFX, DCUltra, EMAC0) are enabled
    uint32_t savedSysClk0 = CLK->SYSCLK0;
    CLK->SYSCLK0 |= CLK_SYSCLK0_DDR0CKEN_Msk | CLK_SYSCLK0_DDR6CKEN_Msk |
                    CLK_SYSCLK0_GFXEN_Msk | CLK_SYSCLK0_VDECEN_Msk |
                    CLK_SYSCLK0_DCUEN_Msk | CLK_SYSCLK0_EMAC0EN_Msk;
    lockSecureReg();

    // TZC0 (Channels 0..3: CA35/AXI-AP, GFX/VC8000, DCUltra, EMAC0)
    TZC0_DEV->REGION[0].ATTRIBUTES = TZC_REGION_ATTRIBUTES_s_rd_en_Msk | TZC_REGION_ATTRIBUTES_s_wr_en_Msk;
    TZC0_DEV->REGION[0].ID_ACCESS  = 0xFFFFFFFFUL; // Permit Non-Secure masters as well
    TZC0_DEV->GATE_KEEPER          = 0x0000000FUL; // Open filter channels 0..3
    if (waitMaskSet(TZC0_DEV->GATE_KEEPER, 0x000F0000UL, 0x000F0000UL) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    // TZC2 (Channels 0..2: PDMA/SDH/USB/NAND, Crypto)
    TZC2_DEV->REGION[0].ATTRIBUTES = TZC_REGION_ATTRIBUTES_s_rd_en_Msk | TZC_REGION_ATTRIBUTES_s_wr_en_Msk;
    TZC2_DEV->REGION[0].ID_ACCESS  = 0xFFFFFFFFUL;
    TZC2_DEV->GATE_KEEPER          = 0x00000007UL; // Open filter channels 0..2
    if (waitMaskSet(TZC2_DEV->GATE_KEEPER, 0x00070000UL, 0x00070000UL) != error_t::ERROR_NONE)
        return error_t::TIMEOUT;

    // Restore unused peripheral clocks while keeping DDR0/DDR6 clocks enabled
    unlockSecureReg();
    CLK->SYSCLK0 = savedSysClk0 | CLK_SYSCLK0_DDR0CKEN_Msk | CLK_SYSCLK0_DDR6CKEN_Msk;
    lockSecureReg();

    return error_t::ERROR_NONE;
}

/**
 * @details Executes the complete MA35H04F764C DDR2 bring-up sequence:
 *          1. Configure DDR-PLL and enable DDR/PUB/SSMCC clocks.
 *          2. Assert resets (core, APB, PUB), release APB reset first, wait >= 128 cycles.
 *          3. Program uMCTL2 static/timing/addrmap registers while core reset is held.
 *          4. Release core and PUB resets, initialize DDR32PHY, run controller DRAM init and DQS gate training.
 *          5. Open SSMCC/TZC-400 gate keepers and region 0 access permissions.
 * @see configureDdrPllAndClocks()
 * @see configureUmctl2()
 * @see initializeDdrPhyAndBringUp()
 * @see configureSsmccTzc400()
 * @todo Replace manual EPLL, DDR-PLL, and `SYS->IPRST0` register sequences with `Clock` driver APIs.
 * @bug `waitMaskSet(CLK->STATUS, CLK_STATUS_EPLLSTB_Msk, ...)`의 반환값이 무시되어 EPLL 락 타임아웃이
 *      전달되지 않습니다. 또한 `bsp.cpp`에 이미 구현된 EPLL/DDR-PLL 설정과 중복됩니다.
 */
error_t initializeDdrram(void)
{
    error_t result;

	unlockSecureReg();
	CLK->PLL[4].CTL1 &= ~CLK_PLLnCTL1_PD_Msk; // Enable EPLL at default 500 MHz (SYSCLK0 = 250 MHz)
	waitMaskSet(CLK->STATUS, CLK_STATUS_EPLLSTB_Msk, CLK_STATUS_EPLLSTB_Msk);
	lockSecureReg();

    // Step 1: DDR-PLL & Clocks
    result = configureDdrPllAndClocks();
    if (result != error_t::ERROR_NONE)
        return result;

    // Step 2: Reset sequence (TRM p.418)
    unlockSecureReg();
    SYS->IPRST0 |= SYS_IPRST0_MCTLCRST_Msk | SYS_IPRST0_MCTLPRST_Msk | SYS_IPRST0_DDRPUBRST_Msk;
    shortDelay(200);

    // De-assert APB reset first while keeping core & PUB in reset, then poll MCTLPRST == 0
    SYS->IPRST0 &= ~SYS_IPRST0_MCTLPRST_Msk;
    if (waitMaskSet(SYS->IPRST0, SYS_IPRST0_MCTLPRST_Msk, 0UL) != error_t::ERROR_NONE)
    {
        lockSecureReg();
        return error_t::TIMEOUT;
    }
    lockSecureReg();

    // Allow >= 128 clock cycles for presetn synchronization into core_ddrc_core_clk domain
    shortDelay(500);

    // Step 3: Program uMCTL2 registers while core_ddrc_rstn is asserted
    configureUmctl2();

    // Step 4: Release uMCTL2 core reset and DDR PHY PUB reset
    unlockSecureReg();
    SYS->IPRST0 &= ~(SYS_IPRST0_MCTLCRST_Msk | SYS_IPRST0_DDRPUBRST_Msk);
    if (waitMaskSet(SYS->IPRST0, SYS_IPRST0_MCTLCRST_Msk | SYS_IPRST0_DDRPUBRST_Msk, 0UL) != error_t::ERROR_NONE)
    {
        lockSecureReg();
        return error_t::TIMEOUT;
    }
    lockSecureReg();

    result = initializeDdrPhyAndBringUp();
    if (result != error_t::ERROR_NONE)
        return result;

    // Step 5: Open SSMCC / TZC-400 channels so CA35 and DMA masters can access 0x80000000
    result = configureSsmccTzc400();
    if (result != error_t::ERROR_NONE)
        return result;

    // Re-enable automatic DDR core clock gating if desired (optional)
    // unlockSecureReg();
    // SYS->MISCFCR0 &= ~SYS_MISCFCR0_DDRCGDIS_Msk;
    // lockSecureReg();

    __DSB();
    __ISB();
    return error_t::ERROR_NONE;
}

/**
 * @details Writes and reads back distinct 32-bit patterns across the beginning, middle, and end
 *          of the 128 MB DDR2 address range (`0x80000000` ~ `0x87FFFFFF`) to verify address lines
 *          (row/bank/column mapping) and 16-bit data bus integrity.
 * @see initializeDdrram()
 * @todo None.
 * @bug 없음.
 */
error_t verifyMemory(void)
{
    static const uint32_t offsets[] = {
        0x00000000UL, // Base (0 MB)
        0x00000400UL, // Column / Bank boundary
        0x00100000UL, // 1 MB
        0x01000000UL, // 16 MB
        0x04000000UL, // 64 MB (MSB row bit check)
        0x07FFFFFCUL  // Top word (128 MB - 4)
    };
    constexpr uint32_t count = sizeof(offsets) / sizeof(offsets[0]);

    for (uint32_t i = 0; i < count; ++i)
    {
        volatile uint32_t *addr = (volatile uint32_t *)(DDR_BASE + offsets[i]);
        *addr = 0xA55A0000UL ^ (offsets[i] >> 2) ^ (i * 0x1111UL);
    }
    __DSB();

    for (uint32_t i = 0; i < count; ++i)
    {
        volatile uint32_t *addr = (volatile uint32_t *)(DDR_BASE + offsets[i]);
        uint32_t expected = 0xA55A0000UL ^ (offsets[i] >> 2) ^ (i * 0x1111UL);
        if (*addr != expected)
            return error_t::FAIL;
    }

    return error_t::ERROR_NONE;
}

extern "C"
{
	void main1()
	{
		GIC_CPUInterfaceInit();

		__disableInterrupt(NonSecPhysicalTimer_IRQn);
		__disableInterrupt(SecPhysicalTimer_IRQn);

		uint32_t clk = raw_read_cntfrq_el0();
 
		raw_write_cntps_tval_el1(clk / THREAD_GIVEN_CLOCK);
		__ISB();
	
		raw_write_cntps_ctl_el1(1);
		__ISB();

		__setInterruptPriority(SecPhysicalTimer_IRQn, 0x10); 
		__enableInterrupt(SecPhysicalTimer_IRQn);
	
	    GIC_SetPriority(SGI0_IRQn, 0x10);
	    GIC_EnableIRQ(SGI0_IRQn);
		GIC_SetGroup(SGI0_IRQn, 0);

		__enable_irq();

		while(1)
		{
			thread::yield();
		}
	}

	void SystemCoreClockUpdate(void)
	{

	}

	void TMR0_IRQHandler();
	void TMR1_IRQHandler();
	void TMR2_IRQHandler();
	void TMR3_IRQHandler();
	void PDMA0_IRQHandler();
	void PDMA1_IRQHandler();
	void PDMA2_IRQHandler();
	void PDMA3_IRQHandler();

	void irqExceptionHandler(IRQn_Type irqNum)
	{
		switch(irqNum)
		{
		case SecPhysicalTimer_IRQn :
			raw_write_cntps_tval_el1(raw_read_cntfrq_el0() / THREAD_GIVEN_CLOCK);
			GIC_SendSGI((IRQn_Type)0, 0, 2);
			break;
			
		case TMR0_IRQn :
			TMR0_IRQHandler();
			break;

		case TMR1_IRQn :
			TMR1_IRQHandler();
			break;

		case TMR2_IRQn :
			TMR2_IRQHandler();
			break;

		case TMR3_IRQn :
			TMR3_IRQHandler();
			break;

		case PDMA0_IRQn :
			PDMA0_IRQHandler();
			break;
		
		case PDMA1_IRQn :
			PDMA1_IRQHandler();
			break;

		case PDMA2_IRQn :
			PDMA2_IRQHandler();
			break;

		case PDMA3_IRQn :
			PDMA3_IRQHandler();
			break;

		default :
			break;
		}
	}

	volatile uint64_t gSyncFaultElr[2];
	volatile uint64_t gSyncFaultEsr[2];

	void synchronousExceptionHandler()
	{
		uint32_t cid = semaphore::getId();
		__asm__ volatile("mrs %0, elr_el1" : "=r"(gSyncFaultElr[cid]));
		__asm__ volatile("mrs %0, esr_el1" : "=r"(gSyncFaultEsr[cid]));
		while(1);
	}

	volatile uint64_t gSErrorFaultElr[2];
	volatile uint64_t gSErrorFaultEsr[2];

	void sErrorExceptionHandler()
	{
		uint32_t cid = semaphore::getId();
		__asm__ volatile("mrs %0, elr_el1" : "=r"(gSErrorFaultElr[cid]));
		__asm__ volatile("mrs %0, esr_el1" : "=r"(gSErrorFaultEsr[cid]));
		while(1);
	}

	void fiqExceptionHandler()
	{
		while(1);
	}

	void __WEAK TMR0_IRQHandler() {}
	void __WEAK TMR1_IRQHandler() {}
	void __WEAK TMR2_IRQHandler() {}
	void __WEAK TMR3_IRQHandler() {}
	void __WEAK PDMA0_IRQHandler() {}
	void __WEAK PDMA1_IRQHandler() {}
	void __WEAK PDMA2_IRQHandler() {}
	void __WEAK PDMA3_IRQHandler() {}
}

namespace semaphore
{
#define CORE_ID_UNLOCKED 0
#define CORE_ID_A35      1
#define CORE_ID_M4       2

uint32_t getId()
{
	uint64_t mpidr;

	__asm__ volatile ("mrs %0, mpidr_el1" : "=r" (mpidr));

	return mpidr & 3;
}

#define HWSEM_MAGIC_KEY  0xAA

uint32_t lockSchedule()
{
	uint64_t mpidr;
	uint32_t id, key, cid;

	__asm__ volatile ("mrs %0, mpidr_el1" : "=r" (mpidr));
	
	cid = mpidr &= 0x03;
	mpidr += HWSEM_MAGIC_KEY;

	do
	{
		HWSEM0->SEM[0] = (mpidr << HWSEM_SEM_KEY_Pos);
		key = (HWSEM0->SEM[0] & HWSEM_SEM_KEY_Msk) >> HWSEM_SEM_KEY_Pos;
		id = (HWSEM0->SEM[0] & HWSEM_SEM_ID_Msk) >> HWSEM_SEM_ID_Pos;
	}while(id != CORE_ID_A35 || key != mpidr);
    __DMB();

    return cid;
}

void unlockSchedule()
{
	uint64_t mpidr;

	__DMB();
	__asm__ volatile ("mrs %0, mpidr_el1" : "=r" (mpidr));
	
	mpidr &= 0x03;
	mpidr += HWSEM_MAGIC_KEY;
	
	HWSEM0->SEM[0] = (mpidr << HWSEM_SEM_KEY_Pos);
}

void lockMutex()
{
	uint64_t mpidr;
	uint32_t id, key;

	__asm__ volatile ("mrs %0, mpidr_el1" : "=r" (mpidr));
	
	mpidr &= 0x03;
	mpidr += HWSEM_MAGIC_KEY;

	do
	{
		HWSEM0->SEM[1] = (mpidr << HWSEM_SEM_KEY_Pos);
		key = (HWSEM0->SEM[1] & HWSEM_SEM_KEY_Msk) >> HWSEM_SEM_KEY_Pos;
		id = (HWSEM0->SEM[1] & HWSEM_SEM_ID_Msk) >> HWSEM_SEM_ID_Pos;
	}while(id != CORE_ID_A35 || key != mpidr);
    __DMB();
}

void unlockMutex()
{
	uint64_t mpidr;

	__DMB();
	__asm__ volatile ("mrs %0, mpidr_el1" : "=r" (mpidr));
	
	mpidr &= 0x03;
	mpidr += HWSEM_MAGIC_KEY;
	
	HWSEM0->SEM[1] = (mpidr << HWSEM_SEM_KEY_Pos);
}
}

#endif

