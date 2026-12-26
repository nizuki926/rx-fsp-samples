#ifndef LAG_H
#define LAG_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LAG_PORTS 2U
#define LAG_BUCKETS 256U
#define LACP_FRAME_SIZE 124U
#define LAG_MAC_SIZE 6U
#define LACP_ACTIVITY 0x01U
#define LACP_TIMEOUT 0x02U
#define LACP_AGGREGATION 0x04U
#define LACP_SYNC 0x08U
#define LACP_COLLECTING 0x10U
#define LACP_DISTRIBUTING 0x20U
#define LACP_DEFAULTED 0x40U
#define LACP_EXPIRED 0x80U

typedef struct {
    uint16_t system_priority;
    uint8_t system[6];
    uint16_t key, port_priority, port;
    uint8_t state;
} lacp_info_t;

typedef enum { LACP_RX_DISABLED, LACP_RX_EXPIRED, LACP_RX_DEFAULTED, LACP_RX_CURRENT } lacp_rx_state_t;
typedef enum { LACP_MUX_DETACHED, LACP_MUX_ATTACH, LACP_MUX_ATTACHED,
               LACP_MUX_COLLECTING, LACP_MUX_DISTRIBUTING, LACP_MUX_WTR } lacp_mux_state_t;
typedef enum { LACP_TX_NO_TX, LACP_TX_FAST, LACP_TX_SLOW } lacp_tx_state_t;
typedef enum { LAG_HASH_MAC, LAG_HASH_MAC_VLAN, LAG_HASH_MAC_IP } lag_hash_mode_t;

typedef struct {
    lacp_info_t actor, partner;
    lacp_rx_state_t rx;
    lacp_mux_state_t mux;
    lacp_tx_state_t tx;
    bool link, selected, ready, ntt, active, fast, sent;
    uint32_t rx_deadline, ready_deadline, last_tx, wait_restore_until;
    uint32_t rx_pdus, tx_pdus, invalid_pdus, expirations, actor_churn, partner_churn;
    uint32_t actor_sync_since, partner_sync_since;
    bool actor_churn_armed, partner_churn_armed;
} lacp_port_t;

typedef struct {
    lacp_port_t port[LAG_PORTS];
    uint8_t owner[LAG_BUCKETS];
    uint32_t last_used[LAG_BUCKETS], now_ms;
    lag_hash_mode_t hash_mode;
} lag_t;

void lag_init(lag_t *lag, const uint8_t mac[6], uint16_t key, bool active, bool fast);
void lacp_link(lacp_port_t *port, bool up, uint32_t now);
void lacp_set_key(lacp_port_t *port, uint16_t key);
bool lacp_receive(lacp_port_t *port, const uint8_t *frame, size_t len, uint32_t now);
void lag_control_tick(lag_t *lag, uint32_t now);
bool lacp_tx_due(lacp_port_t *port, uint32_t now);
size_t lacp_build(const lacp_port_t *port, uint8_t frame[LACP_FRAME_SIZE]);
void lacp_tx_result(lacp_port_t *port, uint32_t now, bool success);
bool lacp_is_slow(const uint8_t *frame, size_t len);
size_t lacp_marker_response(const uint8_t *frame, size_t len, const uint8_t mac[6],
                            uint8_t *out, size_t capacity);
int lag_choose(lag_t *lag, const uint8_t *frame, size_t len);
bool lag_collecting(const lag_t *lag, unsigned int port);
unsigned int lag_distributing_count(const lag_t *lag);
#endif
