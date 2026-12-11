# 09_ethernet_basic — Ethernet link and IP address

[中文](README_CN.md)

The board connects to the network through the RJ45 port and gets an IP address over DHCP. It uses the BSP `bsp_ues31s101h1024v600c_u`: `bsp_ethernet_init()` sets up the ESP32-S31 internal Ethernet MAC and the on-board IP101GRI PHY with this board's RMII pins, attaches the network interface, and starts Ethernet. The BSP prints the link and IP logs itself (tag `BSP_ETH`), and the app prints the BSP counters every 5 seconds (tag `eth_example`).

This example needs the **Ethernet variant** of the board and a network cable to a router (or switch) that runs a DHCP server.
## Install the tools (read this first)

**ESP32-S31 can only use the ESP-IDF master branch today.** Stable releases (5.4, 5.5, and so on) do not include this chip. If you install a release, `esp32s31` will not appear in the target list and none of these examples will build. Do not use a numbered release for this board.

Either order works:

1. Install Espressif **EIM** (ESP-IDF Installation Manager) first, install IDF **master** with it, then install VS Code and the ESP-IDF extension.
2. Install VS Code and the ESP-IDF extension first, then open EIM from the extension and install IDF **master**.

### Step 1 — install EIM, then IDF master

1. Open <https://dl.espressif.com/dl/eim/index.html>
2. In mainland China, use the **Download** button (Espressif download server). Do not download the installer from GitHub; that download often fails.
3. Run the installer. It should finish without a red error.
4. In EIM, install the **master** branch. Do not pick a numbered stable release.
5. Open **ESP-IDF PowerShell** from the Start menu. Its name should mention master.

This step succeeded when:

- The PowerShell window opens and the path or prompt contains `master`.
- Both commands below finish:

```powershell
idf.py --version
idf.py --preview --list-targets
```

- `idf.py --version` prints a version, and the path contains `master` (for example `...\master\esp-idf`).
- `idf.py --preview --list-targets` includes **`esp32s31`**.

If `esp32s31` is missing, this is not master. Go back to EIM and install **master**. Do not keep using a stable release.

### Step 2 — install VS Code and the ESP-IDF extension

1. Install VS Code: <https://code.visualstudio.com/>
2. In Extensions, search for **Espressif IDF** (publisher: Espressif Systems) and install it.
3. Press `Ctrl+Shift+P` and run **ESP-IDF: Open ESP-IDF Installation Manager**.
4. If master is already installed, point the extension at that directory. If not, install **master** here.

This step succeeded when:

- The status bar shows ESP-IDF and the path contains `master`.
- The chip target can be set to **esp32s31**.
- Opening this example folder and building ends with **Project build complete**.

PowerShell alone is enough. You do not have to use VS Code. Both paths flash the same firmware.

### Step 3 — flash and confirm the serial log

1. Plug in the board. In Device Manager, under Ports, find **USB-SERIAL CH340** and note the port, for example `COM72`. Replace `COMx` in the commands below.
2. Open ESP-IDF PowerShell **in this example folder**. Do not build from the parent `esp-idf` folder.
3. Run:

```powershell
idf.py --preview set-target esp32s31
idf.py --preview -p COMx flash monitor
```

The first build downloads components from `components.espressif.com` and can take a while. The monitor baud rate is 115200; `idf.py monitor` already uses it.

Every example shows the same three signs when flashing worked:

- Progress reaches **100%**, then **Hash of data verified**.
- Then **Hard resetting via RTS pin...** (the board resets into the new firmware).
- The monitor prints `Project name:` followed by this example's folder name.

After that, check the example-specific log and the board, in the next section. Press `Ctrl+]` to leave the monitor.

If a later section gives a command just for this example, use that command.

Common failures:

| What you see | Why | What to do |
| --- | --- | --- |
| `esp32s31` is not in the target list | Not master, or `--preview` was omitted | Reinstall master with EIM and add `--preview` |
| The port will not open | Wrong COM port, or a monitor is still open | Close the monitor and recheck Device Manager |
| The port disappears after you close the monitor | Normal for some CH340 cables | Unplug and replug USB |
| Component download fails | The PC cannot reach the component registry | Check the network and run the same command again |

## Wiring

- Plug a network cable into the board's RJ45 jack and the other end into a router or a switch on a network with a DHCP server.
- No other wiring is needed. The RMII pins, MDC/MDIO (GPIO55/GPIO56) and PHY reset (GPIO46) are fixed in the BSP.

## How to tell it worked

`Project name:` should be `09_ethernet_basic`. Then the BSP prints the pin setup and starts Ethernet:

```
I (...) BSP_ETH: RMII: TXEN=12 TXD0=8 TXD1=9 CLK=13(in) RXDV=15 RXD0=19 RXD1=18 MDC=55 MDIO=56 RST=46, PHY addr=-1
I (...) BSP_ETH: Started
I (...) BSP_ETH: Ethernet started, waiting for DHCP...
```

When the cable is connected and the link comes up:

```
I (...) BSP_ETH: Link up: 100 Mbps, full duplex, HW Addr xx:xx:xx:xx:xx:xx
```

When DHCP gives the board an address:

```
I (...) esp_netif_handlers: eth ip: 192.168.1.23, mask: 255.255.255.0, gw: 192.168.1.1
I (...) BSP_ETH: Got IP: 192.168.1.23, mask 255.255.255.0, gw 192.168.1.1
```

The speed can be 10 or 100 Mbps. Every 5 seconds the app prints the counters since start:

```
I (...) eth_example: link=up link_up=1 link_down=0 rx_frames=57 rx_bytes=6120
```

With the link up, `rx_frames` should keep growing, because even an idle network sends broadcast and ARP frames. From a PC on the same network, `ping 192.168.1.23` (use the address the board printed) should get replies. Unplugging the cable prints `BSP_ETH: Link down`; plugging it back in brings the link and the address back.

## What failure looks like

- `link=down` and no `Link up`: check the cable, the router port, and the RJ45 jack LEDs.
- `Link up` appears but there is no `Got IP`: the network has no DHCP server, or it did not answer. Try another router port.
- `link=up` but `rx_frames` stays `0`: the link is up, but the board receives nothing. This points to the receive path (RMII RX pins or PHY mode), not to DHCP.
- `bsp_ethernet_init failed`: read the error lines above it. `ESP_ERR_NOT_FOUND` or a PHY error usually means the PHY did not answer on MDIO.
- Component download fails: the PC cannot reach the component registry. Check the network and build again.
