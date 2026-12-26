#include "lag.h"
#include <string.h>

static const uint8_t slow_da[6] = { 0x01, 0x80, 0xc2, 0x00, 0x00, 0x02 };
static uint16_t get16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] << 8 | p[1]); }
static void put16(uint8_t *p, uint16_t x) { p[0] = (uint8_t)(x >> 8); p[1] = (uint8_t)x; }
static bool due(uint32_t now, uint32_t deadline) { return (int32_t)(now - deadline) >= 0; }
static bool info_id_equal(const lacp_info_t *a, const lacp_info_t *b)
{
    return a->system_priority == b->system_priority && !memcmp(a->system, b->system, 6)
        && a->key == b->key && a->port_priority == b->port_priority && a->port == b->port;
}
static bool peer_group_equal(const lacp_info_t *a, const lacp_info_t *b)
{
    return a->system_priority == b->system_priority && !memcmp(a->system, b->system, 6)
        && a->key == b->key && ((a->state ^ b->state) & LACP_AGGREGATION) == 0U;
}
static bool actor_group_equal(const lacp_info_t *a, const lacp_info_t *b)
{
    return a->system_priority == b->system_priority && !memcmp(a->system, b->system, 6)
        && a->key == b->key && ((a->state ^ b->state) & LACP_AGGREGATION) == 0U;
}
static bool usable_peer(const lacp_port_t *p)
{
    static const uint8_t zero[6] = {0};
    return p->link && p->rx == LACP_RX_CURRENT && p->partner.port != 0U
        && memcmp(p->partner.system, zero, 6) != 0 && !(p->partner.system[0] & 1U)
        && memcmp(p->partner.system, p->actor.system, 6) != 0;
}
static void refresh_actor(lacp_port_t *p)
{
    uint8_t s = LACP_AGGREGATION;
    if (p->active) s |= LACP_ACTIVITY;
    if (p->fast) s |= LACP_TIMEOUT;
    if (p->rx == LACP_RX_DEFAULTED || p->rx == LACP_RX_DISABLED) s |= LACP_DEFAULTED;
    if (p->rx == LACP_RX_EXPIRED) s |= LACP_EXPIRED;
    if (p->mux == LACP_MUX_ATTACHED || p->mux == LACP_MUX_COLLECTING ||
        p->mux == LACP_MUX_DISTRIBUTING) s |= LACP_SYNC;
    if (p->mux == LACP_MUX_COLLECTING || p->mux == LACP_MUX_DISTRIBUTING) s |= LACP_COLLECTING;
    if (p->mux == LACP_MUX_DISTRIBUTING) s |= LACP_DISTRIBUTING;
    if (s != p->actor.state) { p->actor.state = s; p->ntt = true; }
}
static void deselect(lacp_port_t *p)
{
    p->selected = false;
    p->ready = false;
    p->mux = LACP_MUX_DETACHED;
    p->ntt = true;
    refresh_actor(p);
}
static void expired(lacp_port_t *p, uint32_t now)
{
    p->rx = LACP_RX_EXPIRED;
    p->partner.state &= (uint8_t)~LACP_SYNC;
    p->partner.state |= LACP_TIMEOUT;
    p->rx_deadline = now + 3000U;
    p->expirations++;
    refresh_actor(p);
}
static void defaulted(lacp_port_t *p)
{
    p->rx = LACP_RX_DEFAULTED;
    memset(&p->partner, 0, sizeof(p->partner));
    deselect(p);
    refresh_actor(p);
}
void lag_init(lag_t *lag, const uint8_t mac[6], uint16_t key, bool active, bool fast)
{
    memset(lag, 0, sizeof(*lag));
    memset(lag->owner, 0xff, sizeof(lag->owner));
    lag->hash_mode = LAG_HASH_MAC_IP;
    for (unsigned int i = 0; i < LAG_PORTS; i++) {
        lacp_port_t *p = &lag->port[i];
        p->actor.system_priority = 0x8000U;
        memcpy(p->actor.system, mac, 6);
        p->actor.key = key;
        p->actor.port_priority = 0x8000U;
        p->actor.port = (uint16_t)(i + 1U);
        p->active = active; p->fast = fast;
        p->rx = LACP_RX_DISABLED; p->mux = LACP_MUX_DETACHED; p->ntt = true;
        refresh_actor(p);
    }
}
void lacp_set_key(lacp_port_t *p, uint16_t key)
{
    if (p->actor.key == key) return;
    deselect(p);
    p->actor.key = key;
    p->ntt = true;
}
void lacp_link(lacp_port_t *p, bool up, uint32_t now)
{
    if (p->link == up) return;
    p->link = up;
    p->ntt = true;
    p->actor_churn_armed = p->partner_churn_armed = true;
    p->actor_sync_since = p->partner_sync_since = now;
    if (!up) {
        p->rx = LACP_RX_DISABLED;
        p->partner.state &= (uint8_t)~LACP_SYNC;
        p->mux = p->selected ? LACP_MUX_WTR : LACP_MUX_DETACHED;
        p->tx = LACP_TX_NO_TX;
        p->wait_restore_until = now; /* Wtr_Time = 0, revertive. */
    } else {
        /* PORT_DISABLED -> EXPIRED, as in Figure 6-14. */
        p->rx = LACP_RX_EXPIRED;
        p->partner.state &= (uint8_t)~LACP_SYNC;
        p->partner.state |= LACP_TIMEOUT;
        p->rx_deadline = now + 3000U;
    }
    refresh_actor(p);
}
bool lacp_is_slow(const uint8_t *f, size_t n)
{
    return n >= 14U && !memcmp(f, slow_da, 6) && f[12] == 0x88U && f[13] == 0x09U;
}
static void decode_info(lacp_info_t *v, const uint8_t *p)
{
    v->system_priority = get16(p + 2);
    memcpy(v->system, p + 4, 6);
    v->key = get16(p + 10); v->port_priority = get16(p + 12);
    v->port = get16(p + 14); v->state = p[16];
}
static void encode_info(uint8_t *p, const lacp_info_t *v, uint8_t type)
{
    p[0] = type; p[1] = 20U;
    put16(p + 2, v->system_priority); memcpy(p + 4, v->system, 6);
    put16(p + 10, v->key); put16(p + 12, v->port_priority);
    put16(p + 14, v->port); p[16] = v->state;
}
bool lacp_receive(lacp_port_t *p, const uint8_t *f, size_t len, uint32_t now)
{
    lacp_info_t peer, reflected;
    const uint8_t relevant = LACP_ACTIVITY | LACP_TIMEOUT | LACP_AGGREGATION | LACP_SYNC;
    if (!p->link || !lacp_is_slow(f, len) || len < 74U || f[14] != 1U || f[15] == 0U) {
        p->invalid_pdus++; return false;
    }
    /* 6.4.8: fixed offsets for the first three TLVs. Their type, length,
       and reserved fields are not validated. Optional CSCD TLVs are ignored. */
    decode_info(&peer, f + 16); decode_info(&reflected, f + 36);
    if (!info_id_equal(&peer, &p->partner) ||
        ((peer.state ^ p->partner.state) & LACP_AGGREGATION)) deselect(p);
    bool active = (peer.state & LACP_ACTIVITY) ||
                  (p->active && (reflected.state & LACP_ACTIVITY));
    bool match = info_id_equal(&reflected, &p->actor) &&
                 !((reflected.state ^ p->actor.state) & LACP_AGGREGATION);
    if (!(active && (peer.state & LACP_SYNC) && (match || !(peer.state & LACP_AGGREGATION))))
        peer.state &= (uint8_t)~LACP_SYNC;
    if (!info_id_equal(&reflected, &p->actor) ||
        ((reflected.state ^ p->actor.state) & relevant)) p->ntt = true;
    p->partner = peer;
    p->rx = LACP_RX_CURRENT;
    p->rx_deadline = now + (p->fast ? 3000U : 90000U);
    p->rx_pdus++;
    refresh_actor(p);
    return true;
}
static void mux_step(lacp_port_t *p, uint32_t now)
{
    lacp_mux_state_t before = p->mux;
    if (!p->selected || !p->ready) p->mux = LACP_MUX_DETACHED;
    else if (!p->link) p->mux = LACP_MUX_WTR;
    else {
        if (p->mux == LACP_MUX_DETACHED) p->mux = LACP_MUX_ATTACH;
        if (p->mux == LACP_MUX_ATTACH || p->mux == LACP_MUX_WTR) {
            if (due(now, p->wait_restore_until)) p->mux = LACP_MUX_ATTACHED;
        }
        if (p->mux == LACP_MUX_ATTACHED || p->mux == LACP_MUX_COLLECTING ||
            p->mux == LACP_MUX_DISTRIBUTING) {
            if (!(p->partner.state & LACP_SYNC)) p->mux = LACP_MUX_ATTACHED;
            else if (p->partner.state & LACP_COLLECTING) p->mux = LACP_MUX_DISTRIBUTING;
            else p->mux = LACP_MUX_COLLECTING;
        }
    }
    if (before != p->mux) p->ntt = true;
    refresh_actor(p);
}
static void churn_step(lacp_port_t *p, uint32_t now)
{
    if (!p->link || (p->actor.state & LACP_SYNC)) {
        p->actor_churn_armed = false; p->actor_sync_since = now;
    } else {
        if (!p->actor_churn_armed) { p->actor_churn_armed = true; p->actor_sync_since = now; }
        if ((uint32_t)(now - p->actor_sync_since) >= 60000U) {
            p->actor_churn++; p->actor_churn_armed = false; p->actor_sync_since = now;
        }
    }
    if (!p->link || (p->partner.state & LACP_SYNC)) {
        p->partner_churn_armed = false; p->partner_sync_since = now;
    } else {
        if (!p->partner_churn_armed) { p->partner_churn_armed = true; p->partner_sync_since = now; }
        if ((uint32_t)(now - p->partner_sync_since) >= 60000U) {
            p->partner_churn++; p->partner_sync_since = now;
        }
    }
}
void lag_control_tick(lag_t *lag, uint32_t now)
{
    lag->now_ms = now;
    int group = -1;
    for (unsigned int i = 0; i < LAG_PORTS; i++) {
        lacp_port_t *p = &lag->port[i];
        if (p->link && due(now, p->rx_deadline)) {
            if (p->rx == LACP_RX_CURRENT) expired(p, now);
            else if (p->rx == LACP_RX_EXPIRED) defaulted(p);
        }
        if (p->selected && usable_peer(p) && group < 0) group = (int)i;
    }
    if (group < 0) {
        for (unsigned int i = 0; i < LAG_PORTS; i++)
            if (usable_peer(&lag->port[i])) { group = (int)i; break; }
    }
    for (unsigned int i = 0; i < LAG_PORTS; i++) {
        lacp_port_t *p = &lag->port[i];
        if (group >= 0 && p->selected && p->link && p->rx == LACP_RX_CURRENT && i != (unsigned)group) {
            const lacp_info_t *g = &lag->port[group].partner;
            if (!actor_group_equal(&p->actor, &lag->port[group].actor) ||
                !peer_group_equal(&p->partner, g) || !(g->state & LACP_AGGREGATION) ||
                p->partner.port == g->port) deselect(p);
        }
        if (group >= 0 && usable_peer(p) && !p->selected) {
            const lacp_info_t *g = &lag->port[group].partner;
            bool compatible = i == (unsigned)group ||
                (actor_group_equal(&p->actor, &lag->port[group].actor) &&
                 peer_group_equal(&p->partner, g) && (g->state & LACP_AGGREGATION) &&
                 p->partner.port != g->port);
            if (compatible) {
                p->selected = true; p->ready = false;
                p->ready_deadline = now + 2000U;
                p->wait_restore_until = now; p->ntt = true;
            }
        }
        if (p->selected && !p->ready && due(now, p->ready_deadline)) p->ready = true;
        mux_step(p, now);
        churn_step(p, now);
    }
}
bool lacp_tx_due(lacp_port_t *p, uint32_t now)
{
    if (!p->link || (!p->active && !(p->partner.state & LACP_ACTIVITY))) {
        p->tx = LACP_TX_NO_TX; return false;
    }
    p->tx = (p->partner.state & LACP_TIMEOUT) ? LACP_TX_FAST : LACP_TX_SLOW;
    if (p->sent && (uint32_t)(now - p->last_tx) < 100U) return false;
    return p->ntt || !p->sent || (uint32_t)(now - p->last_tx) >=
           (p->tx == LACP_TX_FAST ? 1000U : 30000U);
}
size_t lacp_build(const lacp_port_t *p, uint8_t f[LACP_FRAME_SIZE])
{
    memset(f, 0, LACP_FRAME_SIZE);
    memcpy(f, slow_da, 6); memcpy(f + 6, p->actor.system, 6);
    f[12] = 0x88U; f[13] = 0x09U; f[14] = 1U; f[15] = 2U;
    encode_info(f + 16, &p->actor, 1U); encode_info(f + 36, &p->partner, 2U);
    f[56] = 3U; f[57] = 16U; /* CollectorMaxDelay = 0. */
    return LACP_FRAME_SIZE; /* Terminator and padding are zero. */
}
void lacp_tx_result(lacp_port_t *p, uint32_t now, bool success)
{
    if (success) { p->sent = true; p->last_tx = now; p->ntt = false; p->tx_pdus++; }
}
size_t lacp_marker_response(const uint8_t *f, size_t len, const uint8_t mac[6],
                            uint8_t *out, size_t cap)
{
    if (!lacp_is_slow(f, len) || len < 34U || cap < LACP_FRAME_SIZE ||
        f[14] != 2U || f[16] != 1U) return 0;
    memset(out, 0, LACP_FRAME_SIZE);
    memcpy(out, slow_da, 6); memcpy(out + 6, mac, 6);
    out[12] = 0x88U; out[13] = 0x09U; out[14] = 2U; out[15] = 1U;
    memcpy(out + 16, f + 16, 16U); out[16] = 2U;
    return LACP_FRAME_SIZE;
}
