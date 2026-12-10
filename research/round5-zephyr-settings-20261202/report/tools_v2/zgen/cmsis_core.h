#ifndef ZSHIM_CMSIS_CORE_H
#define ZSHIM_CMSIS_CORE_H
/* Zephyr's cmsis_core.h stand-in: v1 core_cm33.h shim plus the exception numbers / masks Zephyr's arch headers use. */
#include <stdint.h>
typedef enum { Reset_IRQn = -15, NonMaskableInt_IRQn = -14, HardFault_IRQn = -13, MemoryManagement_IRQn = -12,
  BusFault_IRQn = -11, UsageFault_IRQn = -10, SecureFault_IRQn = -9, SVCall_IRQn = -5, DebugMonitor_IRQn = -4,
  PendSV_IRQn = -2, SysTick_IRQn = -1 } IRQn_Type;
#include "core_cm33.h"
#define IPSR_ISR_Msk 0x1FFUL
#define CONTROL_nPRIV_Msk 1UL
#define CONTROL_SPSEL_Msk 2UL
static inline void __set_BASEPRI_MAX(uint32_t v){ __asm volatile("msr basepri_max, %0"::"r"(v):"memory"); }
#define SCB_CFSR_USGFAULTSR_Msk 0xFFFF0000UL
#define SCB_CFSR_BUSFAULTSR_Msk 0x0000FF00UL
#define SCB_CFSR_MEMFAULTSR_Msk 0x000000FFUL
#define SCB_ICSR_PENDSVSET_Msk (1UL << 28)
#define SCB_ICSR_PENDSVCLR_Msk (1UL << 27)
static inline void __enable_fault_irq(void){ __asm volatile("cpsie f":::"memory"); }
static inline void __disable_fault_irq(void){ __asm volatile("cpsid f":::"memory"); }
#define CONTROL_FPCA_Msk (1UL << 2)
#define SCB_CCR_UNALIGN_TRP_Msk (1UL << 3)
#define SCB_CCR_DIV_0_TRP_Msk (1UL << 4)
#define SCB_CCR_STKALIGN_Msk (1UL << 9)
#define SCB_AIRCR_VECTKEY_Pos 16U
#define SCB_AIRCR_SYSRESETREQ_Msk (1UL << 2)
#define SCB_AIRCR_PRIGROUP_Pos 8U
#define SCB_AIRCR_PRIGROUP_Msk (7UL << 8)
static inline uint32_t __get_PSP(void){ uint32_t r; __asm volatile("mrs %0, psp":"=r"(r)); return r; }
static inline void __set_CONTROL(uint32_t v){ __asm volatile("msr control, %0"::"r"(v):"memory"); }
#endif
