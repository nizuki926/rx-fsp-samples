#include "hal_data.h"
#include "lag_rmac.h"
#include <string.h>

/* Select the RMAC mode when opening each port. Set to 0 for the comparison build. */
#ifndef LAG_RMAC_ZERO_COPY
#define LAG_RMAC_ZERO_COPY 1
#endif

static ether_instance_t const * const ports[LAG_PORTS] = { &g_ether0, &g_ether1 };
static layer3_switch_extended_cfg_t switch_ext;
static ether_switch_cfg_t switch_cfg;
static ether_switch_instance_t switch_instance;
static rmac_extended_cfg_t port_ext[LAG_PORTS];
static ether_cfg_t port_cfg[LAG_PORTS];
/* Runtime queue sizes, independent of generated FSP files. Each ring has
 * one terminating descriptor. Buffers and descriptors remain DMA-accessible. */
enum { FAST_QUEUES=2, RX_PER_QUEUE=32, TX_PER_QUEUE=16,
       RX_BUFFERS=FAST_QUEUES*RX_PER_QUEUE+32, TX_BUFFERS=FAST_QUEUES*TX_PER_QUEUE,
       TOTAL_BUFFERS=RX_BUFFERS+TX_BUFFERS, FRAME_SIZE=1536 };
static rmac_buffer_node_t buffer_nodes[LAG_PORTS][TOTAL_BUFFERS+16];
static layer3_switch_descriptor_t rx_desc[LAG_PORTS][FAST_QUEUES][RX_PER_QUEUE+1];
static layer3_switch_descriptor_t tx_desc[LAG_PORTS][FAST_QUEUES][TX_PER_QUEUE+1];
static rmac_queue_info_t rx_queues[LAG_PORTS][FAST_QUEUES], tx_queues[LAG_PORTS][FAST_QUEUES];
static uint8_t system_mac[6], control_frame[LACP_FRAME_SIZE];
#if LAG_RMAC_ZERO_COPY
enum { POOL_BUFFERS=LAG_PORTS*TOTAL_BUFFERS, TX_LIMIT=TX_PER_QUEUE-1 };
static uint32_t frame_pool[POOL_BUFFERS][FRAME_SIZE/sizeof(uint32_t)];
static uint8_t *buffer_ptrs[LAG_PORTS][RX_BUFFERS];
/* A binding points into the RX list used both at runtime and on link-up. */
static uint8_t **rx_binding[POOL_BUFFERS];
static uint8_t *free_buffers[LAG_PORTS*TX_BUFFERS];
static unsigned int free_count;
static struct {
    uint8_t *frame[TX_PER_QUEUE];
    unsigned int head, count;
    volatile bool complete, reinitialized;
} tx[LAG_PORTS];
/* Only one frame is borrowed by a receive callback at a time. */
static struct {
    uint8_t *frame;
    size_t length;
    unsigned int port;
    bool replaced;
} loan;

static unsigned int buffer_index(const uint8_t *frame)
{
    uintptr_t base = (uintptr_t)&frame_pool[0][0];
    uintptr_t offset = (uintptr_t)frame - base;
    if (offset >= sizeof(frame_pool) || offset % FRAME_SIZE != 0U) return POOL_BUFFERS;
    return (unsigned int)(offset / FRAME_SIZE);
}

static void reclaim_tx(unsigned int n)
{
    const ether_instance_t *port = ports[n];
    uint8_t *last;
    unsigned int completed = 0;
    if (tx[n].reinitialized) {
        /* FSP discards its pending TX list at link-up. Wait for the GWCA
           queues to be idle before recycling any cancelled buffers. */
        uint32_t mask = 0;
        for (unsigned int q = 0; q < FAST_QUEUES; q++) mask |= 1UL << tx_queues[n][q].index;
        if (R_GWCA0->GWTRC0 & mask) return;
        (void)port->p_api->txStatusGet(port->p_ctrl, &last);
        completed = tx[n].count;
        tx[n].reinitialized = false;
        tx[n].complete = false;
    } else if (tx[n].complete) {
        tx[n].complete = false;
        if (port->p_api->txStatusGet(port->p_ctrl, &last) != FSP_SUCCESS) return;
        /* The driver alternates two queues. Keeping fewer outstanding
           frames than one queue can hold preserves submission order and
           leaves a terminator, even when several completions share an IRQ. */
        for (unsigned int i = 0; i < tx[n].count; i++) {
            if (tx[n].frame[(tx[n].head + i) % TX_PER_QUEUE] == last) {
                completed = i + 1U;
                break;
            }
        }
    }
    while (completed != 0U) {
        free_buffers[free_count++] = tx[n].frame[tx[n].head];
        tx[n].head = (tx[n].head + 1U) % TX_PER_QUEUE;
        tx[n].count--;
        completed--;
    }
}

static bool tx_available(unsigned int n)
{
    reclaim_tx(n);
    return !tx[n].reinitialized && tx[n].count < TX_LIMIT && free_count != 0U;
}

static bool submit_tx(unsigned int n, uint8_t *frame, size_t length)
{
    const ether_instance_t *port = ports[n];
    if (port->p_api->write(port->p_ctrl, frame, (uint32_t)length) != FSP_SUCCESS) return false;
    tx[n].frame[(tx[n].head + tx[n].count) % TX_PER_QUEUE] = frame;
    tx[n].count++;
    return true;
}
#else
static uint32_t frame_pool[LAG_PORTS][TOTAL_BUFFERS][FRAME_SIZE/sizeof(uint32_t)];
static uint8_t *buffer_ptrs[LAG_PORTS][TOTAL_BUFFERS];
static uint8_t rx_frame[FRAME_SIZE];
#endif

#ifndef LAG_PROFILE_DESCRIPTORS
#define LAG_PROFILE_DESCRIPTORS 0
#endif
#if LAG_PROFILE_DESCRIPTORS
/* Optional diagnostic sampling. */
static void sample_descriptors(lag_rmac_t *dev, unsigned int n)
{
    unsigned int rx = 0, tx = 0;
    for (unsigned int q = 0; q < port_ext[n].rx_queue_num; q++) {
        const layer3_switch_descriptor_queue_cfg_t *cfg = &port_ext[n].p_rx_queue_list[q].queue_cfg;
        volatile const layer3_switch_descriptor_t *d = cfg->p_descriptor_array;
        for (uint32_t k = 0; k + 1U < cfg->array_length; k++) {
            unsigned int t = d[k].basic.dt;
            if (t >= LAYER3_SWITCH_DESCRIPTOR_TYPE_FSINGLE && t <= LAYER3_SWITCH_DESCRIPTOR_TYPE_FEND) rx++;
        }
    }
    for (unsigned int q = 0; q < port_ext[n].tx_queue_num; q++) {
        const layer3_switch_descriptor_queue_cfg_t *cfg = &port_ext[n].p_tx_queue_list[q].queue_cfg;
        volatile const layer3_switch_descriptor_t *d = cfg->p_descriptor_array;
        for (uint32_t k = 0; k + 1U < cfg->array_length; k++)
            if (d[k].basic.dt == LAYER3_SWITCH_DESCRIPTOR_TYPE_FSINGLE) tx++;
    }
    if (rx > dev->rx_peak[n]) dev->rx_peak[n] = (uint8_t)rx;
    if (tx > dev->tx_peak[n]) dev->tx_peak[n] = (uint8_t)tx;
}
#endif
static void rmac_event(ether_callback_args_t *args)
{
    lag_rmac_t *dev = (lag_rmac_t *)args->p_context;
    unsigned int n = args->channel;
    if (!dev || n >= LAG_PORTS) return;
    if (args->event == ETHER_EVENT_RX_MESSAGE_LOST) dev->rx_lost[n]++;
#if LAG_RMAC_ZERO_COPY
    if (args->event == ETHER_EVENT_TX_COMPLETE) tx[n].complete = true;
    if (args->event == ETHER_EVENT_LINK_ON) tx[n].reinitialized = true;
#endif
#if LAG_PROFILE_DESCRIPTORS
    if (args->event == ETHER_EVENT_RX_COMPLETE || args->event == ETHER_EVENT_TX_COMPLETE ||
        args->event == ETHER_EVENT_RX_MESSAGE_LOST) sample_descriptors(dev, n);
#endif
}

static bool send_on(lag_rmac_t *dev, unsigned int n, const uint8_t *f, size_t len)
{
    if (n >= LAG_PORTS || len < 60U || len > 1514U || !dev->lag.port[n].link) return false;
#if LAG_RMAC_ZERO_COPY
    if (!tx_available(n)) { dev->tx_errors[n]++; return false; }
    /* The ordinary send API accepts caller-owned and short-lived buffers. */
    uint8_t *frame = free_buffers[--free_count];
    memcpy(frame, f, len);
    if (!submit_tx(n, frame, len)) {
        free_buffers[free_count++] = frame;
        dev->tx_errors[n]++;
        return false;
    }
#else
    fsp_err_t e = ports[n]->p_api->write(ports[n]->p_ctrl, (void *)f, (uint32_t)len);
    if (e != FSP_SUCCESS) { dev->tx_errors[n]++; return false; }
#endif
#if LAG_PROFILE_DESCRIPTORS
    sample_descriptors(dev, n);
#endif
    return true;
}
int lag_rmac_init(lag_rmac_t *dev, const uint8_t mac[6], lag_rx_fn receive, void *context)
{
    memset(dev, 0, sizeof(*dev));
    memcpy(system_mac, mac, 6);
    dev->receive = receive; dev->context = context;
    lag_init(&dev->lag, system_mac, 1U, true, true);
#if LAG_RMAC_ZERO_COPY
    free_count = 0;
    memset(tx, 0, sizeof(tx));
    memset(rx_binding, 0, sizeof(rx_binding));
#endif
    /* J44 pins 1-2 connect P413 to both PHY NRESET# inputs. */
    R_BSP_PinAccessEnable();
    R_BSP_PinWrite(BSP_IO_PORT_04_PIN_13, BSP_IO_LEVEL_HIGH);
    R_BSP_PinAccessDisable();
    R_BSP_SoftwareDelay(20U, BSP_DELAY_UNITS_MILLISECONDS);

    /* Share the PHY controller. Two RX and two TX queues per port
       allow the FSP driver to alternate descriptor queues. */
    switch_ext = *(layer3_switch_extended_cfg_t const *)g_layer3_switch0.p_cfg->p_extend;
    switch_ext.p_ether_phy_instances[1] = &g_rmac_phy0;
    switch_cfg = *g_layer3_switch0.p_cfg;
    switch_cfg.p_extend = &switch_ext;
    switch_instance = g_layer3_switch0;
    switch_instance.p_cfg = &switch_cfg;
    for (unsigned int n = 0; n < LAG_PORTS; n++) {
        port_ext[n] = *(rmac_extended_cfg_t const *)ports[n]->p_cfg->p_extend;
        port_ext[n].p_ether_switch = &switch_instance;
        port_ext[n].p_buffer_node_list = buffer_nodes[n];
        port_ext[n].buffer_node_num = TOTAL_BUFFERS+16;
        if (port_ext[n].rx_queue_num < FAST_QUEUES || port_ext[n].tx_queue_num < FAST_QUEUES)
            return -1;
        for (unsigned int q=0; q<FAST_QUEUES; q++) {
            rx_queues[n][q] = port_ext[n].p_rx_queue_list[q];
            tx_queues[n][q] = port_ext[n].p_tx_queue_list[q];
            rx_queues[n][q].queue_cfg.array_length = RX_PER_QUEUE+1;
            rx_queues[n][q].queue_cfg.p_descriptor_array = rx_desc[n][q];
            tx_queues[n][q].queue_cfg.array_length = TX_PER_QUEUE+1;
            tx_queues[n][q].queue_cfg.p_descriptor_array = tx_desc[n][q];
        }
        port_ext[n].rx_queue_num = FAST_QUEUES;
        port_ext[n].tx_queue_num = FAST_QUEUES;
        port_ext[n].p_rx_queue_list = rx_queues[n];
        port_ext[n].p_tx_queue_list = tx_queues[n];
#if LAG_RMAC_ZERO_COPY
        for (unsigned int b = 0; b < TOTAL_BUFFERS; b++) {
            unsigned int index = n * TOTAL_BUFFERS + b;
            uint8_t *frame = (uint8_t *)frame_pool[index];
            if (b < RX_BUFFERS) {
                buffer_ptrs[n][b] = frame;
                rx_binding[index] = &buffer_ptrs[n][b];
            } else free_buffers[free_count++] = frame;
        }
#else
        for (unsigned int b=0; b<TOTAL_BUFFERS; b++)
            buffer_ptrs[n][b] = (uint8_t *)frame_pool[n][b];
#endif
        port_cfg[n] = *ports[n]->p_cfg;
        port_cfg[n].p_extend = &port_ext[n];
        port_cfg[n].num_rx_descriptors = RX_BUFFERS;
        port_cfg[n].num_tx_descriptors = TX_BUFFERS;
        port_cfg[n].pp_ether_buffers = buffer_ptrs[n];
        port_cfg[n].p_mac_address = system_mac;
        port_cfg[n].multicast = ETHER_MULTICAST_ENABLE;
        port_cfg[n].zerocopy = LAG_RMAC_ZERO_COPY ? ETHER_ZEROCOPY_ENABLE : ETHER_ZEROCOPY_DISABLE;
        port_cfg[n].p_callback = rmac_event;
        port_cfg[n].p_context = dev;
    }
    for (unsigned int n = 0; n < LAG_PORTS; n++) {
        fsp_err_t e = ports[n]->p_api->open(ports[n]->p_ctrl, &port_cfg[n]);
        if (e != FSP_SUCCESS) return (int)e;
        dev->opened[n] = true;
    }
    return 0;
}
static bool handle_receive(lag_rmac_t *dev, unsigned int n, uint8_t *frame, uint32_t len, uint32_t now)
{
    dev->work_seq++;
    if (len < 14U || len > 1514U) {
        dev->rx_drops[n]++;
    } else if (lacp_is_slow(frame, len)) {
        if (len >= 15U && frame[14] == 1U) {
            (void)lacp_receive(&dev->lag.port[n], frame, len, now);
            return true;
        }
        size_t size = lacp_marker_response(frame, len, system_mac, control_frame, sizeof(control_frame));
        if (size) (void)send_on(dev, n, control_frame, size);
    } else if (lag_collecting(&dev->lag, n)) {
        dev->data_rx[n]++;
        if (dev->receive) dev->receive(dev->context, frame, len);
    } else dev->rx_drops[n]++;
    return false;
}

void lag_rmac_poll(lag_rmac_t *dev, uint32_t now)
{
    bool control_due = now != dev->lag.now_ms;
    if ((int32_t)(now - dev->next_link_check) >= 0) {
        control_due = true;
        dev->next_link_check = now + 100U;
        for (unsigned int n = 0; n < LAG_PORTS; n++) {
            if (dev->opened[n]) {
                bool up = ports[n]->p_api->linkProcess(ports[n]->p_ctrl) == FSP_SUCCESS;
                uint32_t speed = ETHER_PHY_LINK_SPEED_NO_LINK, local = 0, partner = 0;
                if (up) {
                    /* The two PHYs share the MDIO controller. Select and read
                       atomically relative to the RMAC link interrupt. */
                    FSP_CRITICAL_SECTION_DEFINE;
                    FSP_CRITICAL_SECTION_ENTER;
                    R_RMAC_PHY_ChipSelect(g_rmac_phy0.p_ctrl, (uint8_t)n);
                    up = g_rmac_phy0.p_api->linkPartnerAbilityGet(g_rmac_phy0.p_ctrl,
                            &speed, &local, &partner) == FSP_SUCCESS;
                    FSP_CRITICAL_SECTION_EXIT;
                }
                uint16_t key = speed == ETHER_PHY_LINK_SPEED_100F ? 1U :
                               speed == ETHER_PHY_LINK_SPEED_10F ? 2U :
                               speed == ETHER_PHY_LINK_SPEED_1000F ? 3U : 0U;
                up = up && key != 0U; /* Aggregation requires full duplex. */
                if (up && dev->lag.port[n].actor.key != key) {
                    lacp_link(&dev->lag.port[n], false, now);
                    lacp_set_key(&dev->lag.port[n], key);
                }
                lacp_link(&dev->lag.port[n], up, now);
            }
        }
    }
    for (unsigned int n = 0; n < LAG_PORTS; n++) {
#if LAG_RMAC_ZERO_COPY
        if (dev->opened[n]) reclaim_tx(n);
#endif
        if (!dev->lag.port[n].link) continue;
        const ether_instance_t *port = ports[n];
        /* Drain a complete RX ring before polling it again. */
        for (unsigned int budget = 0; budget < RX_BUFFERS; budget++) {
            uint32_t len = FRAME_SIZE;
#if LAG_RMAC_ZERO_COPY
            uint8_t *frame = NULL;
            if (port->p_api->read(port->p_ctrl, &frame, &len) != FSP_SUCCESS) break;
            loan.frame = frame;
            loan.length = len;
            loan.port = n;
            loan.replaced = false;
            control_due |= handle_receive(dev, n, frame, len, now);
            if (loan.frame) {
                if (loan.replaced) {
                    /* TX submission failed after RX received a replacement. */
                    free_buffers[free_count++] = frame;
                } else {
                    FSP_CRITICAL_SECTION_DEFINE;
                    FSP_CRITICAL_SECTION_ENTER;
                    fsp_err_t result = port->p_api->bufferRelease(port->p_ctrl);
                    FSP_CRITICAL_SECTION_EXIT;
                    if (result != FSP_SUCCESS) dev->rx_drops[n]++;
                }
            }
            loan.frame = NULL;
#else
            if (port->p_api->read(port->p_ctrl, rx_frame, &len) != FSP_SUCCESS) break;
            control_due |= handle_receive(dev, n, rx_frame, len, now);
#endif
        }
    }
    if (!control_due) return;
    lag_control_tick(&dev->lag, now);
    for (unsigned int n = 0; n < LAG_PORTS; n++) {
        lacp_port_t *p = &dev->lag.port[n];
        if (lacp_tx_due(p, now)) {
            dev->work_seq++;
            size_t len = lacp_build(p, control_frame);
            lacp_tx_result(p, now, send_on(dev, n, control_frame, len));
        }
    }
}
bool lag_rmac_send(lag_rmac_t *dev, const uint8_t *frame, size_t length)
{
    int n = lag_choose(&dev->lag, frame, length);
    if (n < 0 || !send_on(dev, (unsigned int)n, frame, length)) return false;
    dev->data_tx[n]++;
    return true;
}

bool lag_rmac_send_rx(lag_rmac_t *dev, uint8_t *frame, size_t length)
{
#if LAG_RMAC_ZERO_COPY
    if (frame != loan.frame || !frame || loan.replaced || length > loan.length ||
        length < 60U || length > 1514U) return false;
    int n = lag_choose(&dev->lag, frame, length);
    if (n < 0) return false;
    unsigned int index = buffer_index(frame);
    if (index == POOL_BUFFERS || !rx_binding[index] || !tx_available((unsigned int)n)) {
        dev->tx_errors[n]++;
        return false;
    }

    uint8_t *replacement = free_buffers[--free_count];
    unsigned int replacement_index = buffer_index(replacement);
    const ether_instance_t *rx = ports[loan.port];
    /* Update the RX ring and its link-up buffer list together. The latter
       must never point to a frame that may be owned by the other port's TX. */
    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;
    fsp_err_t result = rx->p_api->rxBufferUpdate(rx->p_ctrl, replacement);
    if (result == FSP_SUCCESS) {
        *rx_binding[index] = replacement;
        rx_binding[replacement_index] = rx_binding[index];
        rx_binding[index] = NULL;
        loan.replaced = true;
    }
    FSP_CRITICAL_SECTION_EXIT;
    if (result != FSP_SUCCESS) {
        free_buffers[free_count++] = replacement;
        dev->tx_errors[n]++;
        return false;
    }
    if (!submit_tx((unsigned int)n, frame, length)) {
        dev->tx_errors[n]++;
        return false;
    }
    loan.frame = NULL;
    dev->data_tx[n]++;
    return true;
#else
    return lag_rmac_send(dev, frame, length);
#endif
}
