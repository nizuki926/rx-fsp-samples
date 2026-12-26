/* generated HAL source file - do not edit */
#include "hal_data.h"

cmt_instance_ctrl_t g_timer0_ctrl;
const timer_cfg_t g_timer0_cfg =
{ .mode = TIMER_MODE_PERIODIC,
  /* Actual period: 0.006990506666666667 seconds. */.period_counts = (uint32_t) 0x10000,
  .source_div = (timer_source_div_t) 3,
  .channel = 0,
  .p_callback = NULL,
  .p_context = NULL,
  .p_extend = NULL,
  .cycle_end_ipl = (0),
#if defined(VECTOR_NUMBER_CMT0_CMI)
    .cycle_end_irq       = VECTOR_NUMBER_CMT0_CMI,
#else
  .cycle_end_irq = FSP_INVALID_VECTOR,
#endif
        };
/* Instance structure to use this module. */
const timer_instance_t g_timer0 =
{ .p_ctrl = &g_timer0_ctrl, .p_cfg = &g_timer0_cfg, .p_api = &g_timer_on_cmt };
sci_b_uart_instance_ctrl_t g_uart0_ctrl;

sci_b_baud_setting_t g_uart0_baud_setting =
        {
        /* Baud rate calculated with 0.469% error. */.baudrate_bits_u.baudrate_bits_b.abcse = 0,
          .baudrate_bits_u.baudrate_bits_b.abcs = 0, .baudrate_bits_u.baudrate_bits_b.bgdm = 1, .baudrate_bits_u.baudrate_bits_b.cks =
                  0,
          .baudrate_bits_u.baudrate_bits_b.brr = 80, .baudrate_bits_u.baudrate_bits_b.mddr = (uint8_t) 256, .baudrate_bits_u.baudrate_bits_b.brme =
                  false,
          .clock_source = SCI_B_UART_CLOCK_SOURCE_PCLK };

/** UART extended configuration for UARTonSCI HAL driver */
const sci_b_uart_extended_cfg_t g_uart0_cfg_extend =
{ .clock = SCI_B_UART_CLOCK_INT, .rx_edge_start = SCI_B_UART_START_BIT_FALLING_EDGE, .noise_cancel =
          SCI_B_UART_NOISE_CANCELLATION_DISABLE,
  .rx_fifo_trigger = SCI_B_UART_RX_FIFO_TRIGGER_MAX, .p_baud_setting = &g_uart0_baud_setting, .flow_control =
          SCI_B_UART_FLOW_CONTROL_RTS,
#if 0xFF != 0xFF
                .flow_control_pin       = BSP_IO_PORT_FF_PIN_0xFF,
                #else
  .flow_control_pin = (bsp_io_port_pin_t) UINT16_MAX,
#endif
  .rs485_setting =
  { .enable = SCI_B_UART_RS485_DISABLE,
    .polarity = SCI_B_UART_RS485_DE_POLARITY_HIGH,
    .assertion_time = 1,
    .negation_time = 1, } };

/** UART interface configuration */
const uart_cfg_t g_uart0_cfg =
{ .channel = 12,
  .data_bits = UART_DATA_BITS_8,
  .parity = UART_PARITY_OFF,
  .stop_bits = UART_STOP_BITS_1,
  .p_callback = NULL,
  .p_context = NULL,
  .p_extend = &g_uart0_cfg_extend,
  .p_transfer_tx = NULL,
  .p_transfer_rx = NULL,
  .rxi_ipl = (2),
  .txi_ipl = (2),
  .tei_ipl = (2),
  .eri_ipl = (2),
#if defined(VECTOR_NUMBER_RSCI12_RXI)
                .rxi_irq             = VECTOR_NUMBER_RSCI12_RXI,
#else
  .rxi_irq = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_RSCI12_TXI)
                .txi_irq             = VECTOR_NUMBER_RSCI12_TXI,
#else
  .txi_irq = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_RSCI12_TEI)
                .tei_irq             = VECTOR_NUMBER_RSCI12_TEI,
#else
  .tei_irq = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_RSCI12_ERI)
                .eri_irq             = VECTOR_NUMBER_RSCI12_ERI,
#else
  .eri_irq = FSP_INVALID_VECTOR,
#endif
        };

/* Instance structure to use this module. */
const uart_instance_t g_uart0 =
{ .p_ctrl = &g_uart0_ctrl, .p_cfg = &g_uart0_cfg, .p_api = &g_uart_on_sci_b };
rmac_instance_ctrl_t g_ether1_ctrl;
static rmac_buffer_node_t g_ether1_buffer_node_list[24];

uint8_t g_ether1_mac_address[6] =
{ 0x00, 0x11, 0x22, 0x33, 0x44, 0x55 };

layer3_switch_ts_reception_process_descriptor_t g_ether1_ts_descriptor_array0[8];
rmac_queue_info_t g_ether1_ts_queue[1] =
{
{ .queue_cfg =
{ .array_length = 8, .p_descriptor_array = NULL, .p_ts_descriptor_array = g_ether1_ts_descriptor_array0, .ports = (1
        << 1),
  .type = LAYER3_SWITCH_QUEUE_TYPE_TX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
          LAYER3_SWITCH_DISCRIPTOR_FORMTAT_TX_TIMESTAMP,
  .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE, } }, };
layer3_switch_descriptor_t g_ether1_tx_descriptor_array0[3 + 1];
layer3_switch_descriptor_t g_ether1_tx_descriptor_array1[3 + 1];
rmac_queue_info_t g_ether1_tx_queue_list[2] =
{
{ .queue_cfg =
{ .array_length = 3 + 1, .p_descriptor_array = g_ether1_tx_descriptor_array0, .p_ts_descriptor_array = NULL, .ports = (1
        << 1),
  .type = LAYER3_SWITCH_QUEUE_TYPE_TX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
          LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
  .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE, } },
  { .queue_cfg =
  { .array_length = 3 + 1, .p_descriptor_array = g_ether1_tx_descriptor_array1, .p_ts_descriptor_array = NULL, .ports =
            (1 << 1),
    .type = LAYER3_SWITCH_QUEUE_TYPE_TX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
            LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
    .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE, } }, };
layer3_switch_descriptor_t g_ether1_rx_descriptor_array0[3 + 1];
layer3_switch_descriptor_t g_ether1_rx_descriptor_array1[3 + 1];
rmac_queue_info_t g_ether1_rx_queue_list[2] =
{
{ .queue_cfg =
{ .array_length = 3 + 1, .p_descriptor_array = g_ether1_rx_descriptor_array0, .p_ts_descriptor_array = NULL, .ports = (1
        << 1) | (0x0),
  .type = LAYER3_SWITCH_QUEUE_TYPE_RX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
          LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
#if LAYER3_SWITCH_CFG_GPTP_ENABLE
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_ENABLE,
#else
  .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
#endif
        } },
  { .queue_cfg =
  { .array_length = 3 + 1, .p_descriptor_array = g_ether1_rx_descriptor_array1, .p_ts_descriptor_array = NULL, .ports =
            (1 << 1) | (0x0),
    .type = LAYER3_SWITCH_QUEUE_TYPE_RX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
            LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
#if LAYER3_SWITCH_CFG_GPTP_ENABLE
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_ENABLE,
#else
    .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
#endif
          } }, };

const rmac_extended_cfg_t g_ether1_extended_cfg_t =
{ .p_ether_switch = &g_layer3_switch0, .tx_queue_num = 2, .rx_queue_num = 2,

.p_ts_queue = g_ether1_ts_queue,
  .p_tx_queue_list = g_ether1_tx_queue_list, .p_rx_queue_list = g_ether1_rx_queue_list,
#if defined(VECTOR_NUMBER_ETHER_RMPI1)
                .rmpi_irq                = VECTOR_NUMBER_ETHER_RMPI1,
#else
  .rmpi_irq = FSP_INVALID_VECTOR,
#endif
  .rmpi_ipl = (0),
  .p_buffer_node_list = g_ether1_buffer_node_list, .buffer_node_num = 24, .transmission_descriptor_format =
          RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_DIRECT, };
uint8_t g_ether1_ether_buffer0[1536];
uint8_t g_ether1_ether_buffer1[1536];
uint8_t g_ether1_ether_buffer2[1536];
uint8_t g_ether1_ether_buffer3[1536];
uint8_t g_ether1_ether_buffer4[1536];
uint8_t g_ether1_ether_buffer5[1536];
uint8_t g_ether1_ether_buffer6[1536];
uint8_t g_ether1_ether_buffer7[1536];
uint8_t g_ether1_ether_buffer8[1536];
uint8_t g_ether1_ether_buffer9[1536];
uint8_t g_ether1_ether_buffer10[1536];
uint8_t g_ether1_ether_buffer11[1536];
uint8_t g_ether1_ether_buffer12[1536];
uint8_t g_ether1_ether_buffer13[1536];
uint8_t g_ether1_ether_buffer14[1536];
uint8_t g_ether1_ether_buffer15[1536];
uint8_t g_ether1_ether_buffer16[1536];
uint8_t g_ether1_ether_buffer17[1536];
uint8_t g_ether1_ether_buffer18[1536];
uint8_t g_ether1_ether_buffer19[1536];
uint8_t g_ether1_ether_buffer20[1536];
uint8_t g_ether1_ether_buffer21[1536];
uint8_t g_ether1_ether_buffer22[1536];
uint8_t g_ether1_ether_buffer23[1536];

uint8_t *pp_g_ether1_ether_buffers[24] =
{ (uint8_t*) &g_ether1_ether_buffer0[0],
  (uint8_t*) &g_ether1_ether_buffer1[0],
  (uint8_t*) &g_ether1_ether_buffer2[0],
  (uint8_t*) &g_ether1_ether_buffer3[0],
  (uint8_t*) &g_ether1_ether_buffer4[0],
  (uint8_t*) &g_ether1_ether_buffer5[0],
  (uint8_t*) &g_ether1_ether_buffer6[0],
  (uint8_t*) &g_ether1_ether_buffer7[0],
  (uint8_t*) &g_ether1_ether_buffer8[0],
  (uint8_t*) &g_ether1_ether_buffer9[0],
  (uint8_t*) &g_ether1_ether_buffer10[0],
  (uint8_t*) &g_ether1_ether_buffer11[0],
  (uint8_t*) &g_ether1_ether_buffer12[0],
  (uint8_t*) &g_ether1_ether_buffer13[0],
  (uint8_t*) &g_ether1_ether_buffer14[0],
  (uint8_t*) &g_ether1_ether_buffer15[0],
  (uint8_t*) &g_ether1_ether_buffer16[0],
  (uint8_t*) &g_ether1_ether_buffer17[0],
  (uint8_t*) &g_ether1_ether_buffer18[0],
  (uint8_t*) &g_ether1_ether_buffer19[0],
  (uint8_t*) &g_ether1_ether_buffer20[0],
  (uint8_t*) &g_ether1_ether_buffer21[0],
  (uint8_t*) &g_ether1_ether_buffer22[0],
  (uint8_t*) &g_ether1_ether_buffer23[0], };
const ether_cfg_t g_ether1_cfg =
{ .channel = 1, .zerocopy = ETHER_ZEROCOPY_DISABLE, .multicast = ETHER_MULTICAST_ENABLE, .promiscuous =
          ETHER_PROMISCUOUS_DISABLE,
  .flow_control = ETHER_FLOW_CONTROL_DISABLE, .padding = ETHER_PADDING_DISABLE, .padding_offset = 0, .broadcast_filter =
          0,
  .p_mac_address = g_ether1_mac_address,

  .num_tx_descriptors = 12,
  .num_rx_descriptors = 12,

  .pp_ether_buffers = pp_g_ether1_ether_buffers,

  .ether_buffer_size = 1536,

  .irq = FSP_INVALID_VECTOR,

  .p_callback = NULL,
  .p_context = NULL, .p_extend = &g_ether1_extended_cfg_t, };

/* Instance structure to use this module. */
const ether_instance_t g_ether1 =
{ .p_ctrl = &g_ether1_ctrl, .p_cfg = &g_ether1_cfg, .p_api = &g_ether_on_rmac, };
rmac_instance_ctrl_t g_ether0_ctrl;
static rmac_buffer_node_t g_ether0_buffer_node_list[24];

uint8_t g_ether0_mac_address[6] =
{ 0x00, 0x11, 0x22, 0x33, 0x44, 0x55 };

layer3_switch_ts_reception_process_descriptor_t g_ether0_ts_descriptor_array0[8];
rmac_queue_info_t g_ether0_ts_queue[1] =
{
{ .queue_cfg =
{ .array_length = 8, .p_descriptor_array = NULL, .p_ts_descriptor_array = g_ether0_ts_descriptor_array0, .ports = (1
        << 0),
  .type = LAYER3_SWITCH_QUEUE_TYPE_TX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
          LAYER3_SWITCH_DISCRIPTOR_FORMTAT_TX_TIMESTAMP,
  .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE, } }, };
layer3_switch_descriptor_t g_ether0_tx_descriptor_array0[3 + 1];
layer3_switch_descriptor_t g_ether0_tx_descriptor_array1[3 + 1];
rmac_queue_info_t g_ether0_tx_queue_list[2] =
{
{ .queue_cfg =
{ .array_length = 3 + 1, .p_descriptor_array = g_ether0_tx_descriptor_array0, .p_ts_descriptor_array = NULL, .ports = (1
        << 0),
  .type = LAYER3_SWITCH_QUEUE_TYPE_TX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
          LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
  .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE, } },
  { .queue_cfg =
  { .array_length = 3 + 1, .p_descriptor_array = g_ether0_tx_descriptor_array1, .p_ts_descriptor_array = NULL, .ports =
            (1 << 0),
    .type = LAYER3_SWITCH_QUEUE_TYPE_TX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
            LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
    .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE, } }, };
layer3_switch_descriptor_t g_ether0_rx_descriptor_array0[3 + 1];
layer3_switch_descriptor_t g_ether0_rx_descriptor_array1[3 + 1];
rmac_queue_info_t g_ether0_rx_queue_list[2] =
{
{ .queue_cfg =
{ .array_length = 3 + 1, .p_descriptor_array = g_ether0_rx_descriptor_array0, .p_ts_descriptor_array = NULL, .ports = (1
        << 0) | (0x0),
  .type = LAYER3_SWITCH_QUEUE_TYPE_RX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
          LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
#if LAYER3_SWITCH_CFG_GPTP_ENABLE
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_ENABLE,
#else
  .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
#endif
        } },
  { .queue_cfg =
  { .array_length = 3 + 1, .p_descriptor_array = g_ether0_rx_descriptor_array1, .p_ts_descriptor_array = NULL, .ports =
            (1 << 0) | (0x0),
    .type = LAYER3_SWITCH_QUEUE_TYPE_RX, .write_back_mode = LAYER3_SWITCH_WRITE_BACK_MODE_FULL, .descriptor_format =
            LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
#if LAYER3_SWITCH_CFG_GPTP_ENABLE
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_ENABLE,
#else
    .rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
#endif
          } }, };

const rmac_extended_cfg_t g_ether0_extended_cfg_t =
{ .p_ether_switch = &g_layer3_switch0, .tx_queue_num = 2, .rx_queue_num = 2,

.p_ts_queue = g_ether0_ts_queue,
  .p_tx_queue_list = g_ether0_tx_queue_list, .p_rx_queue_list = g_ether0_rx_queue_list,
#if defined(VECTOR_NUMBER_ETHER_RMPI0)
                .rmpi_irq                = VECTOR_NUMBER_ETHER_RMPI0,
#else
  .rmpi_irq = FSP_INVALID_VECTOR,
#endif
  .rmpi_ipl = (0),
  .p_buffer_node_list = g_ether0_buffer_node_list, .buffer_node_num = 24, .transmission_descriptor_format =
          RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_DIRECT, };
uint8_t g_ether0_ether_buffer0[1536];
uint8_t g_ether0_ether_buffer1[1536];
uint8_t g_ether0_ether_buffer2[1536];
uint8_t g_ether0_ether_buffer3[1536];
uint8_t g_ether0_ether_buffer4[1536];
uint8_t g_ether0_ether_buffer5[1536];
uint8_t g_ether0_ether_buffer6[1536];
uint8_t g_ether0_ether_buffer7[1536];
uint8_t g_ether0_ether_buffer8[1536];
uint8_t g_ether0_ether_buffer9[1536];
uint8_t g_ether0_ether_buffer10[1536];
uint8_t g_ether0_ether_buffer11[1536];
uint8_t g_ether0_ether_buffer12[1536];
uint8_t g_ether0_ether_buffer13[1536];
uint8_t g_ether0_ether_buffer14[1536];
uint8_t g_ether0_ether_buffer15[1536];
uint8_t g_ether0_ether_buffer16[1536];
uint8_t g_ether0_ether_buffer17[1536];
uint8_t g_ether0_ether_buffer18[1536];
uint8_t g_ether0_ether_buffer19[1536];
uint8_t g_ether0_ether_buffer20[1536];
uint8_t g_ether0_ether_buffer21[1536];
uint8_t g_ether0_ether_buffer22[1536];
uint8_t g_ether0_ether_buffer23[1536];

uint8_t *pp_g_ether0_ether_buffers[24] =
{ (uint8_t*) &g_ether0_ether_buffer0[0],
  (uint8_t*) &g_ether0_ether_buffer1[0],
  (uint8_t*) &g_ether0_ether_buffer2[0],
  (uint8_t*) &g_ether0_ether_buffer3[0],
  (uint8_t*) &g_ether0_ether_buffer4[0],
  (uint8_t*) &g_ether0_ether_buffer5[0],
  (uint8_t*) &g_ether0_ether_buffer6[0],
  (uint8_t*) &g_ether0_ether_buffer7[0],
  (uint8_t*) &g_ether0_ether_buffer8[0],
  (uint8_t*) &g_ether0_ether_buffer9[0],
  (uint8_t*) &g_ether0_ether_buffer10[0],
  (uint8_t*) &g_ether0_ether_buffer11[0],
  (uint8_t*) &g_ether0_ether_buffer12[0],
  (uint8_t*) &g_ether0_ether_buffer13[0],
  (uint8_t*) &g_ether0_ether_buffer14[0],
  (uint8_t*) &g_ether0_ether_buffer15[0],
  (uint8_t*) &g_ether0_ether_buffer16[0],
  (uint8_t*) &g_ether0_ether_buffer17[0],
  (uint8_t*) &g_ether0_ether_buffer18[0],
  (uint8_t*) &g_ether0_ether_buffer19[0],
  (uint8_t*) &g_ether0_ether_buffer20[0],
  (uint8_t*) &g_ether0_ether_buffer21[0],
  (uint8_t*) &g_ether0_ether_buffer22[0],
  (uint8_t*) &g_ether0_ether_buffer23[0], };
const ether_cfg_t g_ether0_cfg =
{ .channel = 0, .zerocopy = ETHER_ZEROCOPY_DISABLE, .multicast = ETHER_MULTICAST_ENABLE, .promiscuous =
          ETHER_PROMISCUOUS_DISABLE,
  .flow_control = ETHER_FLOW_CONTROL_DISABLE, .padding = ETHER_PADDING_DISABLE, .padding_offset = 0, .broadcast_filter =
          0,
  .p_mac_address = g_ether0_mac_address,

  .num_tx_descriptors = 12,
  .num_rx_descriptors = 12,

  .pp_ether_buffers = pp_g_ether0_ether_buffers,

  .ether_buffer_size = 1536,

  .irq = FSP_INVALID_VECTOR,

  .p_callback = NULL,
  .p_context = NULL, .p_extend = &g_ether0_extended_cfg_t, };

/* Instance structure to use this module. */
const ether_instance_t g_ether0 =
{ .p_ctrl = &g_ether0_ctrl, .p_cfg = &g_ether0_cfg, .p_api = &g_ether_on_rmac, };
void g_hal_init(void)
{
    g_common_init ();
}
