#ifndef LAG_RMAC_H
#define LAG_RMAC_H
#include "lag.h"

/* Mutable frame is valid until the callback returns or lag_rmac_send_rx succeeds. */
typedef void (*lag_rx_fn)(void *context, uint8_t *frame, size_t length);
typedef struct {
    lag_t lag;
    lag_rx_fn receive;
    void *context;
    uint32_t next_link_check;
    uint32_t data_rx[LAG_PORTS], data_tx[LAG_PORTS], tx_errors[LAG_PORTS], rx_drops[LAG_PORTS];
    volatile uint32_t rx_lost[LAG_PORTS];
    volatile uint8_t rx_peak[LAG_PORTS], tx_peak[LAG_PORTS];
    uint32_t work_seq;
    bool opened[LAG_PORTS];
} lag_rmac_t;

/* One instance per ESWM. Call poll frequently from a single execution context. */
int lag_rmac_init(lag_rmac_t *dev, const uint8_t mac[6], lag_rx_fn receive, void *context);
void lag_rmac_poll(lag_rmac_t *dev, uint32_t now_ms);
bool lag_rmac_send(lag_rmac_t *dev, const uint8_t *frame, size_t length);
/* Transfer the current RX frame from inside the callback. On success the
 * caller must stop accessing it. On failure it remains valid until return. */
bool lag_rmac_send_rx(lag_rmac_t *dev, uint8_t *frame, size_t length);
#endif
