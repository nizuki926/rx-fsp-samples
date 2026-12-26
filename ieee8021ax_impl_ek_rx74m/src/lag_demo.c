#include "hal_data.h"
#include "lag/lag_clock.h"
#include "lag_demo.h"
#include "lag/lag_rmac.h"
#include <stdio.h>
#include <string.h>

/* Optional foreground timing instrumentation. */
#ifndef LAG_PROFILE_TIMING
#define LAG_PROFILE_TIMING 0
#endif

/* Locally administered system MAC. Assign a unique value per deployed unit. */
static const uint8_t lag_mac[6] = {0x02,0x74,0x4d,0x00,0x00,0x01};
static lag_rmac_t device;
static volatile bool uart_done = true;
static uint8_t uart_buffer[256];

static void uart_callback(uart_callback_args_t *args)
{
    if (args->event == UART_EVENT_TX_COMPLETE) uart_done = true;
}
static bool log_line(const char *text)
{
    size_t len = strlen(text);
    if (!uart_done || len > sizeof(uart_buffer)) return false;
    memcpy(uart_buffer, text, len);
    uart_done = false;
    if (g_uart0.p_api->write(g_uart0.p_ctrl, uart_buffer, (uint32_t)len) != FSP_SUCCESS) {
        uart_done = true;
        return false;
    }
    return true;
}
static void swap_bytes(uint8_t *a, uint8_t *b, size_t n)
{
    while (n--) { uint8_t t = *a; *a++ = *b; *b++ = t; }
}
/* Diagnostic client only. Echo IPv4 UDP to port 49152. Swapping addresses
   and UDP ports leaves the IPv4 and UDP one's-complement sums unchanged. */
static void diagnostic_receive(void *context, uint8_t *f, size_t len)
{
    if (len < 42U || len > 1514U || f[12] != 0x08U || f[13] != 0x00U ||
        (f[14] >> 4) != 4U || f[23] != 17U || (f[20] & 0x3fU) || f[21]) return;
    size_t ihl = (size_t)(f[14] & 15U) * 4U;
    if (ihl < 20U || len < 14U + ihl + 8U) return;
    size_t udp = 14U + ihl;
    if (f[udp + 2] != 0xc0U || f[udp + 3] != 0x00U) return;
    size_t ip_len = ((size_t)f[16] << 8) | f[17];
    size_t udp_len = ((size_t)f[udp + 4] << 8) | f[udp + 5];
    if (ip_len < ihl + 8U || ip_len > len - 14U || udp_len != ip_len - ihl) return;
    swap_bytes(f, f + 6, 6);
    swap_bytes(f + 26, f + 30, 4);
    swap_bytes(f + udp, f + udp + 2, 2);
    (void)lag_rmac_send_rx((lag_rmac_t *)context, f, len);
}
void lag_demo_run(void)
{
    bool uart_ok = g_uart0.p_api->open(g_uart0.p_ctrl, g_uart0.p_cfg) == FSP_SUCCESS;
    if (uart_ok) uart_ok = g_uart0.p_api->callbackSet(g_uart0.p_ctrl, uart_callback, NULL, NULL) == FSP_SUCCESS;
    if (uart_ok) log_line("LAG boot\r\n");
    int err = lag_rmac_init(&device, lag_mac, diagnostic_receive, &device);
    if (err || !lag_clock_start()) {
        if (uart_ok) log_line("LAG initialization failed\r\n");
        for (;;) R_BSP_SoftwareDelay(100U, BSP_DELAY_UNITS_MILLISECONDS);
    }
    uint32_t next_report = 0;
#if LAG_PROFILE_TIMING
    uint32_t profile_start = 0, poll_ticks = 0, work_ticks = 0;
#endif
    uint8_t previous[LAG_PORTS] = {0xffU, 0xffU};
    for (;;) {
        uint32_t now = lag_clock_now_ms();
#if LAG_PROFILE_TIMING
        uint32_t begin = lag_clock_counter(), work_before = device.work_seq;
#endif
        lag_rmac_poll(&device, now);
#if LAG_PROFILE_TIMING
        uint32_t ticks = (lag_clock_counter() - begin) & 0xffffU;
        poll_ticks += ticks;
        if (device.work_seq != work_before) work_ticks += ticks;
#endif
        if (uart_ok) {
            for (unsigned int n = 0; n < LAG_PORTS; n++) {
                uint8_t state = device.lag.port[n].actor.state;
                if (state != previous[n]) {
                    char msg[64];
                    (void)snprintf(msg, sizeof(msg), "CH%u LACP state=%02X link=%u\r\n",
                                   n, (unsigned int)state, (unsigned int)device.lag.port[n].link);
                    if (log_line(msg)) previous[n] = state;
                }
            }
            if ((int32_t)(now - next_report) >= 0) {
                char msg[256];
#if LAG_PROFILE_TIMING
                uint32_t elapsed = now - profile_start;
                uint64_t budget = (uint64_t)lag_clock_frequency_hz() * elapsed / 1000U;
                unsigned int poll_pct = budget ? (unsigned int)((uint64_t)poll_ticks * 100U / budget) : 0U;
                unsigned int work_pct = budget ? (unsigned int)((uint64_t)work_ticks * 100U / budget) : 0U;
#endif
                (void)snprintf(msg, sizeof(msg),
                    "LACP rx=%lu/%lu tx=%lu/%lu data rx=%lu/%lu tx=%lu/%lu err=%lu/%lu lost=%lu/%lu\r\n",
                    (unsigned long)device.lag.port[0].rx_pdus, (unsigned long)device.lag.port[1].rx_pdus,
                    (unsigned long)device.lag.port[0].tx_pdus, (unsigned long)device.lag.port[1].tx_pdus,
                    (unsigned long)device.data_rx[0], (unsigned long)device.data_rx[1],
                    (unsigned long)device.data_tx[0], (unsigned long)device.data_tx[1],
                    (unsigned long)device.tx_errors[0], (unsigned long)device.tx_errors[1],
                    (unsigned long)device.rx_lost[0], (unsigned long)device.rx_lost[1]);
#if LAG_PROFILE_TIMING
                size_t used = strlen(msg);
                (void)snprintf(msg + used, sizeof(msg) - used, "poll=%u%% work=%u%%\r\n", poll_pct, work_pct);
#endif
                if (log_line(msg)) {
                    next_report = now + 5000U;
#if LAG_PROFILE_TIMING
                    profile_start = now; poll_ticks = work_ticks = 0U;
#endif
                }
            }
        }
    }
}
