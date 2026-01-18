#include <stdint.h>
#include <stdbool.h>

#include "tm4c123gh6pm.h"

/* TivaWare (recommended for clock + SysTick setup) */
#include "hw_memmap.h"
#include "sysctl.h"
#include "systick.h"
#include "interrupt.h"

#include "uart0.h"
#include "rpm_dbg.h"
#include "wtimer1_capture.h"
#include "gpio.h"

/* 500 Hz main loop tick */
static volatile uint32_t g_tick_500hz = 0;

void SysTick_Handler(void)
{
    g_tick_500hz++;
}

static void systick_init_500hz(void)
{
    /* Configure SysTick for 500 Hz interrupts using current system clock */
    SysTickPeriodSet(SysCtlClockGet() / 500U);
    SysTickIntRegister(SysTick_Handler);
    SysTickEnable();
    SysTickIntEnable();
}

/* ISR symbol must match vector table entry for Wide Timer 1A */
void WTimer1AIntHandler(void)
{
    /* Clear capture event interrupt */
    WTIMER1_ICR_R = TIMER_ICR_CAECINT;

    /* Read capture timestamp */
    uint32_t t_now = WTIMER1_TAR_R;

    /* Infer edge from pin level after capture */
    bool level_high = ((GPIO_PORTC_DATA_R & GPIO_PIN_6) != 0U);

    GPIO_PORTF_DATA_R ^= 0x02;  // Toggle PF1 (LED vermelho)

    /* Log event to FIFO (ISR-safe) */
    rpm_dbg_isr_log(t_now, level_high);
}

static void uart0_putc_cb(uint8_t c)
{
    uart0_putc(c);
}

int main(void)
{
    /* Configure system clock: 16MHz -> PLL -> 400MHz -> /10 = 40MHz */
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL |
                   SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    /* Pequeno delay para clocks estabilizarem */
    volatile int i;
    for(i = 0; i < 100000; i++);

    gpio_config();

    /* HABILITE INTERRUPÇÕES APENAS DEPOIS DE TUDO CONFIGURADO */
    IntMasterDisable();  // Garantir que começamos com interrupções desabilitadas

    uart0_init_115200(SysCtlClockGet());
    uart0_puts("Sistema iniciado...\r\n");

    rpm_dbg_init();

    /* CONFIGURAR timer ANTES de habilitar interrupções globais */
    wtimer1a_capture_pc6_init_both_edges();

    systick_init_500hz();

    /* AGORA SIM, habilitar interrupções globais */
    IntMasterEnable();
    uart0_puts("Interrupcoes habilitadas.\r\n");

    uint32_t last_tick = g_tick_500hz;

    while (1)
    {
        if (g_tick_500hz != last_tick)
        {
            last_tick = g_tick_500hz;
            rpm_dbg_drain_csv(uart0_putc_cb, 64U);
        }
    }
}
