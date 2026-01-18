#ifndef UART0_H_
#define UART0_H_

#include <stdint.h>
#include <stdbool.h>

/* Initialize UART0 at 115200 baud.
 * Pass the current system clock frequency (Hz), e.g., SysCtlClockGet().
 */
void uart0_init_115200(uint32_t sysclk_hz);
void uart0_putc(uint8_t c);
void uart0_puts(const char *s);

#endif
