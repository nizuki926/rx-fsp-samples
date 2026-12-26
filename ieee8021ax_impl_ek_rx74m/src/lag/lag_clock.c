#include "lag_clock.h"
#include "hal_data.h"

static timer_cfg_t clock_cfg;
static uint32_t clock_hz;
static uint32_t last_count;
static uint32_t fraction;
static uint32_t clock_ms;

bool lag_clock_start(void)
{
    if (clock_hz != 0U) return true;

    clock_cfg = *g_timer0.p_cfg;
    clock_cfg.mode = TIMER_MODE_PERIODIC;
    clock_cfg.period_counts = 65536U;
    clock_cfg.source_div = TIMER_SOURCE_DIV_512;
    clock_cfg.p_callback = NULL;
    if (g_timer0.p_api->open(g_timer0.p_ctrl, &clock_cfg) != FSP_SUCCESS) return false;

    timer_info_t info;
    if (g_timer0.p_api->infoGet(g_timer0.p_ctrl, &info) != FSP_SUCCESS ||
        info.clock_frequency == 0U ||
        g_timer0.p_api->start(g_timer0.p_ctrl) != FSP_SUCCESS) {
        (void)g_timer0.p_api->close(g_timer0.p_ctrl);
        return false;
    }
    clock_hz = info.clock_frequency;
    return true;
}

uint32_t lag_clock_now_ms(void)
{
    timer_status_t status;
    if (clock_hz == 0U || g_timer0.p_api->statusGet(g_timer0.p_ctrl, &status) != FSP_SUCCESS) {
        return clock_ms;
    }

    uint32_t delta = (status.counter - last_count) & 0xffffU;
    last_count = status.counter;
    fraction += delta * 1000U;
    clock_ms += fraction / clock_hz;
    fraction %= clock_hz;
    return clock_ms;
}

#if defined(LAG_PROFILE_TIMING) && LAG_PROFILE_TIMING
uint32_t lag_clock_counter(void)
{
    timer_status_t status;
    if (g_timer0.p_api->statusGet(g_timer0.p_ctrl, &status) != FSP_SUCCESS) return 0U;
    return status.counter & 0xffffU;
}

uint32_t lag_clock_frequency_hz(void)
{
    return clock_hz;
}
#endif
