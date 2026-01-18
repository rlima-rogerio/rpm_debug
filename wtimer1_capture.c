#include <stdint.h>
#include "wtimer1_capture.h"
#include "tm4c123gh6pm.h"
#include "gpio.h"
#include "rpm_dbg.h"

/* PC6 = WT1CCP0 */

void wtimer1a_capture_pc6_init_both_edges(void)
{
    /**************************************************************************
     * PART 1: Configure Wide Timer 1A
     *************************************************************************/

    /* Enable Wide Timer1 clock */
    SYSCTL_RCGCWTIMER_R |= SYSCTL_RCGCWTIMER_R1;
    while(!(SYSCTL_PRWTIMER_R & SYSCTL_PRWTIMER_R1)) {} /* Wait until ready */

    /* Disable timer before configuration */
    WTIMER1_CTL_R &= ~TIMER_CTL_TAEN;

    /* Configure as 32-bit wide timer */
    WTIMER1_CFG_R = 0x00000004;                     /* 32-bit wide timer */

    /* Configure timer mode: capture, edge-time, count up */
    WTIMER1_TAMR_R = TIMER_TAMR_TAMR_CAP |         /* Capture mode */
                     TIMER_TAMR_TACMR |            /* Edge-time mode */
                     TIMER_TAMR_TACDIR;            /* Count up */

    /* Capture on both edges */
    WTIMER1_CTL_R &= ~TIMER_CTL_TAEVENT_M;         /* Clear event bits */
    WTIMER1_CTL_R |= TIMER_CTL_TAEVENT_BOTH;       /* Both edges */

    /* Set maximum count value */
    WTIMER1_TAILR_R = 0xFFFFFFFF;                  /* Count to max */

    /* No prescaler - maximum resolution */
    WTIMER1_TAPR_R = 0;

    /* Clear any pending capture interrupt */
    WTIMER1_ICR_R = TIMER_ICR_CAECINT;

    /* Enable capture event interrupt */
    WTIMER1_IMR_R |= TIMER_IMR_CAEIM;

    /* Enable Wide Timer1A */
    WTIMER1_CTL_R |= TIMER_CTL_TAEN;

    /**************************************************************************
     * PART 2: Configure GPIO PC6 for WT1CCP0 input
     *************************************************************************/

    /* Enable Port C clock */
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R2;
    while(!(SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R2)) {} /* CRÍTICO: Aguardar clock */

    /* Configure PC6 as input with alternate function */
    GPIO_PORTC_DIR_R &= ~GPIO_PIN_6;                /* PC6 as input */
    GPIO_PORTC_AFSEL_R |= GPIO_PIN_6;               /* Enable alternate function */
    GPIO_PORTC_PCTL_R = (GPIO_PORTC_PCTL_R & ~GPIO_PCTL_PC6_M) |
                        GPIO_PCTL_PC6_WT1CCP0;      /* WT1CCP0 function */
    GPIO_PORTC_DEN_R |= GPIO_PIN_6;                 /* Enable digital */
    GPIO_PORTC_PUR_R |= GPIO_PIN_6;                 /* Enable pull-up resistor */
    GPIO_PORTC_AMSEL_R &= ~GPIO_PIN_6;              /* Disable analog */

    /**************************************************************************
     * PART 3: Configure GPIO PD6 for debug LED (opcional)
     *************************************************************************/

    /* Enable Port D clock */
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R3;
    while(!(SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R3)) {} /* Aguardar clock */

    /* PD6 para indicar Timer1 interrupções */
    GPIO_PORTD_DIR_R |= GPIO_PIN_6;
    GPIO_PORTD_DEN_R |= GPIO_PIN_6;
    GPIO_PORTD_DATA_R &= ~GPIO_PIN_6;               /* LED off inicialmente */

    /**************************************************************************
     * PART 4: Habilitar interrupção no NVIC (ÚLTIMO PASSO!)
     *************************************************************************/

    /* WTimer1A interrupt number is 96, which is in NVIC_EN3_R, bit 0 */
    NVIC_EN3_R |= (1 << 0);                         /* Enable IRQ 96 */

    /* Opcional: Configurar prioridade (se necessário) */
    /* NVIC_PRI24_R = (NVIC_PRI24_R & 0x00FFFFFF) | (2 << 29); */
}
