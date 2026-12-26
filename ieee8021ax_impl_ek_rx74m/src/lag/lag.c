#include "lag.h"

static uint32_t hash_bytes(uint32_t h, const uint8_t *p, size_t n)
{
    while (n--) { h ^= *p++; h *= 16777619U; }
    return h;
}
static uint32_t flow_hash(lag_hash_mode_t mode, const uint8_t *f, size_t n)
{
    uint32_t h = hash_bytes(2166136261U, f, 12);
    size_t off = 14;
    uint16_t type = (uint16_t)((uint16_t)f[12] << 8 | f[13]);
    for (unsigned int tags = 0; tags < 2 && (type == 0x8100U || type == 0x88a8U); tags++) {
        if (n < off + 4U) break;
        if (mode != LAG_HASH_MAC) {
            uint8_t vid[2] = { (uint8_t)(f[off] & 0x0fU), f[off + 1] };
            h = hash_bytes(h, vid, sizeof(vid));
        }
        type = (uint16_t)((uint16_t)f[off + 2] << 8 | f[off + 3]);
        off += 4;
    }
    if (mode == LAG_HASH_MAC_IP) {
        if (type == 0x0800U && n >= off + 20U && (f[off] >> 4) == 4U)
            h = hash_bytes(h, f + off + 12U, 8);
        else if (type == 0x86ddU && n >= off + 40U && (f[off] >> 4) == 6U)
            h = hash_bytes(h, f + off + 8U, 32);
    }
    h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15;
    h *= 0x846ca68bU; h ^= h >> 16;
    return h;
}
bool lag_collecting(const lag_t *lag, unsigned int port)
{
    return port < LAG_PORTS && lag->port[port].link &&
           (lag->port[port].actor.state & LACP_COLLECTING) != 0;
}
unsigned int lag_distributing_count(const lag_t *lag)
{
    unsigned int count = 0;
    for (unsigned int i = 0; i < LAG_PORTS; i++)
        if (lag->port[i].link && (lag->port[i].actor.state & LACP_DISTRIBUTING)) count++;
    return count;
}
int lag_choose(lag_t *lag, const uint8_t *f, size_t n)
{
    unsigned int available[LAG_PORTS], count = 0;
    if (n < 14U) return -1;
    for (unsigned int i = 0; i < LAG_PORTS; i++)
        if (lag->port[i].link && (lag->port[i].actor.state & LACP_DISTRIBUTING)) available[count++] = i;
    if (!count) return -1;
    uint32_t h = flow_hash(lag->hash_mode, f, n);
    unsigned int bucket = h % LAG_BUCKETS;
    uint8_t owner = lag->owner[bucket];
    uint8_t preferred = (uint8_t)available[(h >> 8) % count];
    bool valid = false;
    for (unsigned int i = 0; i < count; i++) if (owner == available[i]) valid = true;
    /* Move a conversation immediately off a failed port. On recovery, keep
       busy buckets pinned and rebalance only after an idle drain interval. */
    if (!valid || (owner != preferred && (uint32_t)(lag->now_ms - lag->last_used[bucket]) >= 2000U))
        owner = preferred;
    lag->owner[bucket] = owner;
    lag->last_used[bucket] = lag->now_ms;
    return owner;
}
