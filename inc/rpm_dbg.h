#ifndef RPM_DBG_H_
#define RPM_DBG_H_

#include <stdint.h>
#include <stdbool.h>

#ifndef RPM_DBG_FIFO_LEN
#define RPM_DBG_FIFO_LEN 256U
#endif

#if (RPM_DBG_FIFO_LEN & (RPM_DBG_FIFO_LEN - 1U))
#error "RPM_DBG_FIFO_LEN must be power-of-2"
#endif

#define RPM_DBG_FIFO_MASK (RPM_DBG_FIFO_LEN - 1U)

typedef struct {
    uint32_t t_ticks;
    uint16_t flags;
    uint8_t  edge;  /* 1=RISE, 0=FALL */
    uint8_t  level; /* 1=HIGH, 0=LOW */
} rpm_dbg_evt_t;

void rpm_dbg_init(void);
void rpm_dbg_isr_log(uint32_t t_ticks, bool level_high);
uint32_t rpm_dbg_get_overflow(void);
void gpio_config(voids);

/* Drain up to max_events. Formats CSV into provided callback */
typedef void (*rpm_dbg_putc_fn)(uint8_t c);
void rpm_dbg_drain_csv(rpm_dbg_putc_fn putc_fn, uint32_t max_events);

#endif
