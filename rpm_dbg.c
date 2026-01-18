#include <stdio.h>
#include "tm4c123gh6pm.h"
#include "rpm_dbg.h"
#include "hw_memmap.h"
#include "gpio.h"
#include "hw_gpio.h"
#include "hw_types.h"
#include "hw_sysctl.h"

static rpm_dbg_evt_t g_fifo[RPM_DBG_FIFO_LEN];
static volatile uint16_t g_head = 0;
static volatile uint16_t g_tail = 0;
static volatile uint32_t g_ovf = 0;

void rpm_dbg_init(void)
{
    g_head = 0;
    g_tail = 0;
    g_ovf  = 0;
}

uint32_t rpm_dbg_get_overflow(void)
{
    return g_ovf;
}

static inline void push_isr(const rpm_dbg_evt_t *e)
{
    uint16_t next = (uint16_t)((g_head + 1U) & RPM_DBG_FIFO_MASK);
    if (next == g_tail) {
        g_ovf++;
        return;
    }
    g_fifo[g_head] = *e;
    g_head = next;
}

void rpm_dbg_isr_log(uint32_t t_ticks, bool level_high)
{
    rpm_dbg_evt_t e;
    e.t_ticks = t_ticks;
    e.level   = level_high ? 1U : 0U;
    /* Inference used previously: level after capture == 1 => rising edge */
    e.edge    = e.level;
    e.flags   = 0U;
    push_isr(&e);
}

static inline bool pop(rpm_dbg_evt_t *out)
{
    if (g_tail == g_head) {
        return false;
    }
    *out = g_fifo[g_tail];
    g_tail = (uint16_t)((g_tail + 1U) & RPM_DBG_FIFO_MASK);
    return true;
}

void rpm_dbg_drain_csv(rpm_dbg_putc_fn putc_fn, uint32_t max_events)
{
    rpm_dbg_evt_t e;
    char line[80];
    uint32_t count = 0;

    while (count < max_events && pop(&e)) {
        int n = snprintf(line, sizeof(line), "%lu,%u,%u,%u,%lu\r\n",
                         (unsigned long)e.t_ticks,
                         (unsigned)e.edge,
                         (unsigned)e.level,
                         (unsigned)e.flags,
                         (unsigned long)g_ovf);
        if (n > 0) {
            int i;
            for (i = 0; i < n; i++) {
                putc_fn((uint8_t)line[i]);
            }
        }
        count++;
    }
}

/*******************************************************************************
 * FUNCTION: gpio_config
 *
 * DESCRIPTION:
 *     Configures GPIO Port F for user interface:
 *     - PF1, PF2, PF3: Outputs (LEDs)
 *     - PF0, PF4: Inputs with pull-up (buttons SW2 and SW1)
 *
 * PARAMETERS:
 *     None
 *
 * RETURNS:
 *     void
 *
 * PIN CONFIGURATION:
 *     - PF0: SW2 button (input with pull-up)
 *     - PF1: Red LED (output)
 *     - PF2: Blue LED (output)
 *     - PF3: Green LED (output)
 *     - PF4: SW1 button (input with pull-up)
 *
 * NOTES:
 *     - Uses direct register access for educational purposes
 *     - PF0 and PF4 require commit control unlock sequence
 *******************************************************************************/
void gpio_config()
{
    /*** Port F Configuration ***/

    /* Unlock commit control for PF0-PF4 */
//    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
//    HWREG(GPIO_PORTF_BASE + GPIO_O_CR) |= 0x1F;      /* Allow changes to PF4-0 */

    /* Enable GPIO Port F clock */
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGC2_GPIOF;

    /* Configure pin directions: PF1-PF3 as outputs, PF0/PF4 as inputs */
    HWREG(GPIO_PORTF_BASE + GPIO_O_DIR) |= 0x0E;     /* 0000 1110: PF1,PF2,PF3 out */

    /* No alternate function (pure GPIO) */
    HWREG(GPIO_PORTF_BASE + GPIO_O_AFSEL) = 0x00;

    /* Set drive strength to 2mA */
    HWREG(GPIO_PORTF_BASE + GPIO_O_DR2R) = GPIO_STRENGTH_2MA;

    /* Enable pull-up resistors for PF0 and PF4 (buttons) */
    HWREG(GPIO_PORTF_BASE + GPIO_O_PUR) |= 0x11;     /* 0001 0001: PF0 and PF4 */

    /* Enable digital function for all 5 pins */
    HWREG(GPIO_PORTF_BASE + GPIO_O_DEN) |= 0x1F;

    /* Disable analog function */
    HWREG(GPIO_PORTF_BASE + GPIO_O_AMSEL) = 0x00;

    /* Clear port control (GPIO function) */
    HWREG(GPIO_PORTF_BASE + GPIO_O_PCTL) = 0x00000000;

    /* Lock registers for safety */
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = 0;
}
