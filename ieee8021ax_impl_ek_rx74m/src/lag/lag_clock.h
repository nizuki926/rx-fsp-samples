#ifndef LAG_CLOCK_H
#define LAG_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

/* Starts the board's g_timer0 CMT once. Call from the polling context. */
bool lag_clock_start(void);
/* Read at least once per CMT wrap (about 447 ms with the board settings). */
uint32_t lag_clock_now_ms(void);

#if defined(LAG_PROFILE_TIMING) && LAG_PROFILE_TIMING
uint32_t lag_clock_counter(void);
uint32_t lag_clock_frequency_hz(void);
#endif

#endif
