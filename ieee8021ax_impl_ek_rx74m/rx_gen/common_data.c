/* generated common source file - do not edit */
#include "common_data.h"

const ether_phy_lsi_cfg_t g_rmac_phy_lsi1 =
{ .address = 1,
  .type = ETHER_PHY_LSI_TYPE_KIT_COMPONENT,
  .tx_clk_delay = ETHER_PHY_LSI_TX_CLK_DELAY_DEFAULT,
  .rx_clk_delay = ETHER_PHY_LSI_RX_CLK_DELAY_DEFAULT, };
const ether_phy_lsi_cfg_t g_rmac_phy_lsi0 =
{ .address = 0,
  .type = ETHER_PHY_LSI_TYPE_KIT_COMPONENT,
  .tx_clk_delay = ETHER_PHY_LSI_TX_CLK_DELAY_DEFAULT,
  .rx_clk_delay = ETHER_PHY_LSI_RX_CLK_DELAY_DEFAULT, };
rmac_phy_instance_ctrl_t g_rmac_phy0_ctrl;
#define FSP_NOT_DEFINED (1)
const rmac_phy_extended_cfg_t g_rmac_phy0_extended_cfg =
{ .p_target_init = NULL,
  .p_target_link_partner_ability_get = NULL,
  .frame_format = RMAC_PHY_FRAME_FORMAT_MDIO,
  .mdc_clock_rate = 2500000,
  .mdio_hold_time = 1,
  .mdio_capture_time = 1,
  .p_phy_lsi_cfg_list =
  {
#if (FSP_NOT_DEFINED != g_rmac_phy_lsi0)
    &g_rmac_phy_lsi0,
#else
    	NULL,
#endif
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
#if (FSP_NOT_DEFINED != g_rmac_phy_lsi1)
    	&g_rmac_phy_lsi1,
#else
    	NULL,
#endif
#endif
          },
  .default_phy_lsi_cfg_index = 0,
#if BSP_FEATURE_ESWM_SUPPORT_FRAME_PREEMPTION
    .frame_preemption_enable = false,
    .frame_preemption_verification_interval = 10,
#endif
  .easi_irq =
  {
#if defined(VECTOR_NUMBER_ETHER_EASI0)
        VECTOR_NUMBER_ETHER_EASI0,
    #else
    FSP_INVALID_VECTOR,
#endif
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
    #if defined(VECTOR_NUMBER_ETHER_EASI1)
        VECTOR_NUMBER_ETHER_EASI1,
    #else
        FSP_INVALID_VECTOR,
    #endif
#endif
          },
  .easi_ipl =
  { (0),
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        (0),
#endif
          },
  .p_callback = NULL,
  .p_context = NULL, };
#undef FSP_NOT_DEFINED

const ether_phy_cfg_t g_rmac_phy0_cfg =
        {

        .channel = 0,
          .phy_reset_wait_time = 0x00020000, .mii_bit_access_wait_time = 0, .flow_control =
                  ETHER_PHY_FLOW_CONTROL_DISABLE,
          .mii_type = ETHER_PHY_MII_TYPE_MII, .p_context = NULL, .p_extend = &g_rmac_phy0_extended_cfg,

        };
/* Instance structure to use this module. */
const ether_phy_instance_t g_rmac_phy0 =
{ .p_ctrl = &g_rmac_phy0_ctrl, .p_cfg = &g_rmac_phy0_cfg, .p_api = &g_ether_phy_on_rmac_phy };
layer3_switch_instance_ctrl_t g_layer3_switch0_ctrl;

uint8_t g_layer3_switch0_mac_address_port0[6] =
{ 0x00, 0x11, 0x22, 0x33, 0x44, 0x55 };

#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
 uint8_t g_layer3_switch0_mac_address_port1[6] = { 0x00,0x11,0x22,0x33,0x44,0x55 };
#endif

#if BSP_FEATURE_ESWM_SUPPORT_L2_L3_FORWARDING
 layer3_switch_l3_filter_t g_layer3_switch0_l3_filter_list[10];
#endif

#define FSP_NOT_DEFINED (1)
#if BSP_FEATURE_ESWM_SUPPORT_CBS
layer3_switch_cbs_cfg_t p_cbs_cfg_list_port0 =
{
    .band_width_list =
    {
        0, 0,
        0, 0,
        0, 0,
        0, 0
    },
    .max_burst_num_list =
    {
        0, 0,
        0, 0,
        0, 0,
        0, 0
    },
};
layer3_switch_cbs_cfg_t p_cbs_cfg_list_port1 =
{
    .band_width_list =
    {
        0, 0,
        0, 0,
        0, 0,
        0, 0
    },
    .max_burst_num_list =
    {
        0, 0,
        0, 0,
        0, 0,
        0, 0
    },
};
#endif

layer3_switch_port_cfg_t g_layer3_switch0_port0_cfg =
        {
#if BSP_FEATURE_ESWM_SUPPORT_CBS
    .p_cbs_cfg = &p_cbs_cfg_list_port0,
#else
          .p_cbs_cfg = NULL,
#endif
          .forwarding_to_cpu_enable = true,
          .p_mac_address = g_layer3_switch0_mac_address_port0, .p_callback = NULL, .p_callback_memory = NULL, .p_context =
                  NULL, };

#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
layer3_switch_port_cfg_t g_layer3_switch0_port1_cfg =
{
    .p_cbs_cfg = &p_cbs_cfg_list_port1,
    .forwarding_to_cpu_enable = true,
    .p_mac_address = g_layer3_switch0_mac_address_port1,
    .p_callback = NULL,
    .p_callback_memory = NULL,
    .p_context = NULL,
};
#endif

const layer3_switch_extended_cfg_t g_layer3_switch0_extended_cfg =
{ .p_ether_phy_instances =
{
#if (FSP_NOT_DEFINED != g_rmac_phy0)
  &g_rmac_phy0,
#else
        NULL,
    #endif
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
    #if (FSP_NOT_DEFINED != FSP_NOT_DEFINED)
        &FSP_NOT_DEFINED,
    #else
        NULL,
    #endif
#endif
          },
  .fowarding_target_port_masks =
  { (LAYER3_SWITCH_PORT_BITMASK_PORT2 | 0U),
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        (LAYER3_SWITCH_PORT_BITMASK_PORT2 |  0U),
#endif
    (0U), },

#if BSP_FEATURE_ESWM_SUPPORT_FRAME_PREEMPTION
    .ipv_queue_preemptable_bitmask =
    {
        ( 0U),
        ( 0U),
    },
    .frame_preemption_fragment_size =
    {
    	LAYER3_SWITCH_PREEMPTABLE_FRAME_FRAGMENT_SIZE_64BYTE,
    	LAYER3_SWITCH_PREEMPTABLE_FRAME_FRAGMENT_SIZE_64BYTE,
    },
#endif
  .p_mac_addresses =
  { g_layer3_switch0_mac_address_port0,
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        g_layer3_switch0_mac_address_port1
#endif
          },
  .ipv_queue_depth_list =
  {
  { 64, 64, 64, 64, 64, 64, 64, 64 },
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        {
            64, 64,
            64, 64,
            64, 64,
            64, 64
        }
#endif
          },

  .p_port_cfg_list =
  { &g_layer3_switch0_port0_cfg,
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        &g_layer3_switch0_port1_cfg
#endif
          },

#if BSP_FEATURE_ESWM_SUPPORT_L2_L3_FORWARDING
    .l3_filter_list = g_layer3_switch0_l3_filter_list,
    .l3_filter_list_length = 10,
#endif

  .etha_error_irq_port_0 =
#if defined(VECTOR_NUMBER_ETHER_EAEI0)
    VECTOR_NUMBER_ETHER_EAEI0,
    #else
          FSP_INVALID_VECTOR,
#endif

  .etha_error_irq_port_1 =
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
    #if defined(VECTOR_NUMBER_ETHER_EAEI1)
    VECTOR_NUMBER_ETHER_EAEI1,
    #else
        FSP_INVALID_VECTOR,
    #endif
#else
          FSP_INVALID_VECTOR,
#endif

  .etha_error_ipl_port_0 = (2),

#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
    .etha_error_ipl_port_1 = (2),
#endif

  .p_gptp_instance =
#if (FSP_NOT_DEFINED != FSP_NOT_DEFINED)
    &FSP_NOT_DEFINED,
#else
          NULL,
#endif

  .gptp_timer_numbers =
  { 0,
#if BSP_FEATURE_ESWM_GPTP_TIMER_NUM > 1
        1
#endif
          }, };

#undef FSP_NOT_DEFINED

const ether_switch_cfg_t g_layer3_switch0_cfg =
{ .channel = 0,

#if defined(VECTOR_NUMBER_ETHER_GWDI0)
    .irq            = VECTOR_NUMBER_ETHER_GWDI0,
#else
  .irq = FSP_INVALID_VECTOR,
#endif

  .ipl = (2),

  .p_callback = NULL,
  .p_context = NULL, .p_extend = &g_layer3_switch0_extended_cfg, };

/* Instance structure to use this module. */
const ether_switch_instance_t g_layer3_switch0 =
{ .p_ctrl = &g_layer3_switch0_ctrl, .p_cfg = &g_layer3_switch0_cfg, .p_api = &g_ether_switch_on_layer3_switch };
ioport_instance_ctrl_t g_ioport_ctrl;
const ioport_instance_t g_ioport =
{ .p_api = &g_ioport_on_ioport, .p_ctrl = &g_ioport_ctrl, .p_cfg = &g_bsp_pin_cfg, };
void g_common_init(void)
{
}
