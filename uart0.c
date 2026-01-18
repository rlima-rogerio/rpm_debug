#include "uart0.h"
#include "tm4c123gh6pm.h"

/* UART0 on PA0 (RX) / PA1 (TX) */

void uart0_init_115200(uint32_t sysclk_hz)
{
    /* Enable clocks */
    SYSCTL_RCGCUART_R |= (1U << 0); /* UART0 */
    SYSCTL_RCGCGPIO_R |= (1U << 0); /* GPIOA */
    (void)SYSCTL_RCGCGPIO_R;

    /* Disable UART0 during config */
    UART0_CTL_R &= ~UART_CTL_UARTEN;

    /* Baud divisor = sysclk / (16 * baud)
       IBRD = floor(divisor)
       FBRD = round(frac(divisor) * 64)
    */
    const uint32_t baud = 115200U;
    const uint32_t denom = 16U * baud;
    uint32_t ibrd = sysclk_hz / denom;
    uint32_t rem  = sysclk_hz % denom;
    uint32_t fbrd = (rem * 64U + (denom / 2U)) / denom; /* rounded */

    if (fbrd > 63U)
    {
        /* carry into integer part */
        fbrd = 0U;
        ibrd++;
    }

    UART0_IBRD_R = ibrd;
    UART0_FBRD_R = fbrd;

    /* 8N1, FIFO enabled */
    UART0_LCRH_R = UART_LCRH_WLEN_8 | UART_LCRH_FEN;

    /* Use system clock */
    UART0_CC_R = UART_CC_CS_SYSCLK;

    /* Configure GPIOA pins for UART */
    GPIO_PORTA_AFSEL_R |= (1U << 0) | (1U << 1);
    GPIO_PORTA_DEN_R   |= (1U << 0) | (1U << 1);
    GPIO_PORTA_PCTL_R = (GPIO_PORTA_PCTL_R & ~0x000000FFU) | 0x00000011U; /* PA0,PA1 = U0RX,U0TX */

    /* Enable UART0 */
    UART0_CTL_R |= UART_CTL_RXE | UART_CTL_TXE | UART_CTL_UARTEN;
}

void uart0_putc(uint8_t c)
{
    while (UART0_FR_R & UART_FR_TXFF) {
        /* wait */
    }
    UART0_DR_R = c;
}

void uart0_puts(const char *s)
{
    while (*s) {
        uart0_putc((uint8_t)*s++);
    }
}
