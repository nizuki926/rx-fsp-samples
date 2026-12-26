# EK-RX74M IEEE 802.1AX Link Aggregation

## Overview

This Layer 2 implementation aggregates Ethernet Ch0 and Ch1 on the Renesas EK-RX74M into a single LAG. It uses LACP for synchronization and port selection, and distributes traffic by flow.

`src/lag/` contains the LAG, LACP, and RMAC integration code. `src/lag_demo.c` provides diagnostic UDP echo and UART logging. lwIP is not integrated. The FSP driver implementations are unchanged.

## Throughput

The following hardware measurements used a 1,400-byte UDP payload for 10 seconds. Throughput is the aggregate Ethernet frame rate in one direction across both ports. It includes the Ethernet header and excludes FCS, preamble, and IFG.

| Environment | Send rate | Effective throughput | Sent / received | Lost |
| --- | ---: | ---: | ---: | ---: |
| Windows / Npcap | 14,500 frames/s | 167.266 Mbps | 144,995 / 144,995 | 0 |
| WSL / bonding | 3,000 frames/s | 34.608 Mbps | 30,000 / 30,000 | 0 |

Both ports remained LACP-synchronized after testing in both environments. At 5,000 frames/s on WSL, one of three runs lost 23 frames. Results also depend on the host environment.

## Configuration

The main code-generation changes are stored in `configuration.xml`. The tables compare them with the RX FSP 1.1.0 defaults.

### r_layer3_switch Code Generation Settings

| Option | Default | Configured |
| --- | --- | --- |
| Available queue num | 4 | 8 |
| gPTP enable | Enable | Disable |

### r_rmac_phy Code Generation Settings

| Option | Default | Configured |
| --- | --- | --- |
| VSC8541 Target | Disable | Enable |
| Select MII type | GMII | MII |
| MDIO hold timing adjustment | 0 | 1 |
| MDIO capture timing adjustment | 0 | 1 |
| g_rmac_phy_lsi1 / PHY-LSI Address | 0 | 1 |

### Runtime Settings

RMAC instances are generated for Ch0 and Ch1. The generated configuration uses two RX and two TX queues per port, a queue length of 3, and disabled zero-copy mode. Debug builds use GCC's `-O3` option.

`src/lag/lag_rmac.c` copies the generated configuration at initialization and overrides it with the following values.

| Runtime setting | Value per port |
| --- | --- |
| RX / TX queues | 2 each |
| RX / TX descriptors per queue | 32 / 16, plus one terminator per queue |
| RX / TX buffers | 96 / 32 |
| Zero-copy Mode | Enable (`LAG_RMAC_ZERO_COPY=1`, default) |

Set `LAG_RMAC_ZERO_COPY=0` to use the copying path.

## Evaluation Environment

- EK-RX74M, two Ethernet ports at 100 Mbps / Full Duplex each
- e² studio, RX FSP 1.1.0, GCC for Renesas RX 14.2.0.202607, RFP / E2 Lite
- Windows, Python 3, Npcap 1.10.6, two ASIX USB Ethernet adapters
- WSL2 Ubuntu, usbipd-win, Linux bonding (802.3ad)

## Throughput Measurement

Build the project in e² studio and run the diagnostic firmware. `--rate` specifies the target frames/s across both ports. Check `frame_Mbps`, lost frames, send errors, and capture drops.

### Windows

Specify the GUIDs of the two NICs dedicated to the EK-RX74M.

```powershell
Get-NetAdapter | Format-Table Name, InterfaceGuid, Status, LinkSpeed
python tools\npcap_lag_bench.py '{Ch0-GUID}' '{Ch1-GUID}' --seconds 10 --rate 14500 --payload 1400
```

### WSL

Attach the dedicated NICs to WSL with usbipd-win and configure an 802.3ad `bond0`. Set `CH0_IF` and `CH1_IF` to the NIC names.

```bash
ip -br link
cat /proc/net/bonding/bond0
sudo python3 tools/bond_test.py "$CH0_IF" "$CH1_IF" --bond bond0 --seconds 10 --rate 3000 --payload 1400
```
