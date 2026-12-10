/* Minimal stand-in for CMSIS-Core core_cm33.h (real header is not present in refs/).
   Only what the NXP SDK drivers need to compile; behaviour of inline helpers is
   approximated, which can perturb a few instructions in functions that use them. */
#ifndef CORE_CM33_SHIM_H
#define CORE_CM33_SHIM_H
#include <stdint.h>
#define __CM33_CMSIS_VERSION 0x00050001
#define __CORTEX_M 33U
#define __I volatile const
#define __O volatile
#define __IO volatile
#define __IM volatile const
#define __OM volatile
#define __IOM volatile
#define __STATIC_INLINE static inline
#define __STATIC_FORCEINLINE __attribute__((always_inline)) static inline
#define __ASM __asm
#define __INLINE inline
#define __NO_RETURN __attribute__((noreturn))
#define __USED __attribute__((used))
#define __WEAK __attribute__((weak))
#define __PACKED __attribute__((packed))
#define __PACKED_STRUCT struct __attribute__((packed))
#define __PACKED_UNION union __attribute__((packed))
#define __ALIGNED(x) __attribute__((aligned(x)))
#define __RESTRICT __restrict
#define __COMPILER_BARRIER() __asm volatile("":::"memory")
#define __NOP() __asm volatile("nop")
#define __WFI() __asm volatile("wfi")
#define __WFE() __asm volatile("wfe")
#define __SEV() __asm volatile("sev")
#define __BKPT(x) __asm volatile("bkpt " #x)
#define __ISB() __asm volatile("isb 0xF":::"memory")
#define __DSB() __asm volatile("dsb 0xF":::"memory")
#define __DMB() __asm volatile("dmb 0xF":::"memory")
#define __CLZ __builtin_clz
#define __REV __builtin_bswap32
#define __FPU_PRESENT 1
#define __MPU_PRESENT 1
#define __SAUREGION_PRESENT 1
#define __DSP_PRESENT 1
#define __VTOR_PRESENT 1
#define __NVIC_PRIO_BITS 3
#define __Vendor_SysTickConfig 0
#define __FPU_USED 0
static inline void __enable_irq(void){ __asm volatile("cpsie i":::"memory"); }
static inline void __disable_irq(void){ __asm volatile("cpsid i":::"memory"); }
static inline uint32_t __get_PRIMASK(void){ uint32_t r; __asm volatile("mrs %0, primask":"=r"(r)); return r; }
static inline void __set_PRIMASK(uint32_t v){ __asm volatile("msr primask, %0"::"r"(v):"memory"); }
static inline uint32_t __get_BASEPRI(void){ uint32_t r; __asm volatile("mrs %0, basepri":"=r"(r)); return r; }
static inline void __set_BASEPRI(uint32_t v){ __asm volatile("msr basepri, %0"::"r"(v):"memory"); }
static inline uint32_t __get_IPSR(void){ uint32_t r; __asm volatile("mrs %0, ipsr":"=r"(r)); return r; }
static inline uint32_t __get_CONTROL(void){ uint32_t r; __asm volatile("mrs %0, control":"=r"(r)); return r; }
static inline uint32_t __get_MSP(void){ uint32_t r; __asm volatile("mrs %0, msp":"=r"(r)); return r; }
static inline void __set_MSP(uint32_t v){ __asm volatile("msr msp, %0"::"r"(v)); }
static inline void __set_PSP(uint32_t v){ __asm volatile("msr psp, %0"::"r"(v)); }
typedef struct { __IOM uint32_t ISER[16]; uint32_t R0[16]; __IOM uint32_t ICER[16]; uint32_t R1[16]; __IOM uint32_t ISPR[16]; uint32_t R2[16];
  __IOM uint32_t ICPR[16]; uint32_t R3[16]; __IOM uint32_t IABR[16]; uint32_t R4[16]; __IOM uint32_t ITNS[16]; uint32_t R5[16]; __IOM uint8_t IPR[496]; } NVIC_Type;
typedef struct { __IOM uint32_t CTRL, LOAD, VAL; __IM uint32_t CALIB; } SysTick_Type;
typedef struct { __IM uint32_t CPUID; __IOM uint32_t ICSR, VTOR, AIRCR, SCR, CCR; __IOM uint8_t SHPR[12]; __IOM uint32_t SHCSR, CFSR, HFSR, DFSR, MMFAR, BFAR, AFSR; uint32_t R[18]; __IOM uint32_t CPACR; uint32_t R2[106]; __IOM uint32_t NSACR; } SCB_Type;
#define SCS_BASE 0xE000E000UL
#define SysTick_BASE (SCS_BASE+0x10UL)
#define NVIC_BASE (SCS_BASE+0x100UL)
#define SCB_BASE (SCS_BASE+0xD00UL)
#define SysTick ((SysTick_Type*)SysTick_BASE)
#define NVIC ((NVIC_Type*)NVIC_BASE)
#define SCB ((SCB_Type*)SCB_BASE)
static inline void NVIC_EnableIRQ(IRQn_Type n){ NVIC->ISER[((uint32_t)n)>>5] = 1UL<<(((uint32_t)n)&0x1F); }
static inline void NVIC_DisableIRQ(IRQn_Type n){ NVIC->ICER[((uint32_t)n)>>5] = 1UL<<(((uint32_t)n)&0x1F); __DSB(); __ISB(); }
static inline uint32_t NVIC_GetEnableIRQ(IRQn_Type n){ return (NVIC->ISER[((uint32_t)n)>>5] >> (((uint32_t)n)&0x1F)) & 1UL; }
static inline void NVIC_ClearPendingIRQ(IRQn_Type n){ NVIC->ICPR[((uint32_t)n)>>5] = 1UL<<(((uint32_t)n)&0x1F); }
static inline void NVIC_SetPriority(IRQn_Type n, uint32_t p){ NVIC->IPR[(uint32_t)n] = (uint8_t)(p << (8U - __NVIC_PRIO_BITS)); }
static inline void NVIC_SetVector(IRQn_Type n, uint32_t v){ (void)n; (void)v; }
static inline void __NVIC_EnableIRQ(IRQn_Type n){ NVIC_EnableIRQ(n); }
static inline void __NVIC_DisableIRQ(IRQn_Type n){ NVIC_DisableIRQ(n); }
static inline void __NVIC_SetPriority(IRQn_Type n, uint32_t p){ NVIC_SetPriority(n,p); }
static inline void __NVIC_ClearPendingIRQ(IRQn_Type n){ NVIC_ClearPendingIRQ(n); }
#define SCB_SCR_SLEEPDEEP_Pos 2U
#define SCB_SCR_SLEEPDEEP_Msk (1UL << SCB_SCR_SLEEPDEEP_Pos)
#define SCB_SCR_SLEEPONEXIT_Msk (1UL << 1U)
#define SCB_SCR_SEVONPEND_Msk (1UL << 4U)
static inline uint32_t __LDREXW(volatile uint32_t *a){ uint32_t r; __asm volatile("ldrex %0, %1":"=r"(r):"Q"(*a)); return r; }
static inline uint32_t __STREXW(uint32_t v, volatile uint32_t *a){ uint32_t r; __asm volatile("strex %0, %2, %1":"=&r"(r),"=Q"(*a):"r"(v):"memory"); return r; }
static inline uint32_t __LDREXH(volatile uint16_t *a){ uint32_t r; __asm volatile("ldrexh %0, %1":"=r"(r):"Q"(*a)); return r; }
static inline uint32_t __STREXH(uint16_t v, volatile uint16_t *a){ uint32_t r; __asm volatile("strexh %0, %2, %1":"=&r"(r),"=Q"(*a):"r"(v):"memory"); return r; }
static inline uint32_t __LDREXB(volatile uint8_t *a){ uint32_t r; __asm volatile("ldrexb %0, %1":"=r"(r):"Q"(*a)); return r; }
static inline uint32_t __STREXB(uint8_t v, volatile uint8_t *a){ uint32_t r; __asm volatile("strexb %0, %2, %1":"=&r"(r),"=Q"(*a):"r"(v):"memory"); return r; }
#endif
