#include <stdint.h>
#include "tm4c123gh6pm.h"

/* System Control Block (SCB) base and offsets (no CMSIS needed) */
#define SCB_BASE        (0xE000ED00UL)
#define SCB_SHCSR_O     (0x24UL)
#define SCB_CFSR_O      (0x28UL)
#define SCB_HFSR_O      (0x2CUL)
#define SCB_DFSR_O      (0x30UL)
#define SCB_MMFAR_O     (0x34UL)
#define SCB_BFAR_O      (0x38UL)
#define SCB_AFSR_O      (0x3CUL)

#define REG32(addr)     (*((volatile uint32_t *)(addr)))

/* Globals to inspect in debugger */
volatile uint32_t g_fault_cfsr  = 0;
volatile uint32_t g_fault_hfsr  = 0;
volatile uint32_t g_fault_bfar  = 0;
volatile uint32_t g_fault_mmfar = 0;
volatile uint32_t g_fault_afsr  = 0;
volatile uint32_t g_fault_dfsr  = 0;
volatile uint32_t g_fault_shcsr = 0;
volatile uint32_t g_fault_exc_return = 0;

volatile uint32_t g_stk_r0   = 0;
volatile uint32_t g_stk_r1   = 0;
volatile uint32_t g_stk_r2   = 0;
volatile uint32_t g_stk_r3   = 0;
volatile uint32_t g_stk_r12  = 0;
volatile uint32_t g_stk_lr   = 0;
volatile uint32_t g_stk_pc   = 0;
volatile uint32_t g_stk_xpsr = 0;

/* IMPORTANT: leave this non-static so the assembler branch resolves cleanly */
void fault_capture(uint32_t *stack, uint32_t exc_return);

/* TI armcl-friendly naked HardFault handler */
__attribute__((naked)) void HardFault_Handler(void)
{
    __asm(
        " TST   LR, #4        \n"
        " ITE   EQ            \n"
        " MRSEQ R0, MSP       \n"
        " MRSNE R0, PSP       \n"
        " MOV   R1, LR        \n"
        " B     fault_capture \n"
    );
}

void fault_capture(uint32_t *stack, uint32_t exc_return)
{
    g_fault_exc_return = exc_return;

    g_fault_shcsr = REG32(SCB_BASE + SCB_SHCSR_O);
    g_fault_cfsr  = REG32(SCB_BASE + SCB_CFSR_O);
    g_fault_hfsr  = REG32(SCB_BASE + SCB_HFSR_O);
    g_fault_dfsr  = REG32(SCB_BASE + SCB_DFSR_O);
    g_fault_mmfar = REG32(SCB_BASE + SCB_MMFAR_O);
    g_fault_bfar  = REG32(SCB_BASE + SCB_BFAR_O);
    g_fault_afsr  = REG32(SCB_BASE + SCB_AFSR_O);

    /* stacked regs */
    g_stk_r0   = stack[0];
    g_stk_r1   = stack[1];
    g_stk_r2   = stack[2];
    g_stk_r3   = stack[3];
    g_stk_r12  = stack[4];
    g_stk_lr   = stack[5];
    g_stk_pc   = stack[6];
    g_stk_xpsr = stack[7];

    /* LED PF1 ON to indicate fault latched */
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R5;
    (void)SYSCTL_RCGCGPIO_R;
    GPIO_PORTF_DIR_R |= 0x02;
    GPIO_PORTF_DEN_R |= 0x02;
    GPIO_PORTF_DATA_R |= 0x02;

    while (1) { }
}
